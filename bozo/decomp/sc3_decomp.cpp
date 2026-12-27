#include "sc3_decomp.h"

#include <cstdio>
#include <cstdlib>
#include <map>

namespace sc3::decomp
{
    namespace
    {
        enum class Mode { Original, Check, Native };

        Mode mode()
        {
            const char *s = std::getenv("SC3_DECOMP");
            if (!s || !std::strcmp(s, "off"))
                return Mode::Original;
            if (!std::strcmp(s, "on"))
                return Mode::Native;
            if (!std::strcmp(s, "check"))
                return Mode::Check;
            std::fprintf(stderr, "SC3_DECOMP must be off, check or on\n");
            std::abort();
        }

        struct Coverage
        {
            std::map<uint32_t, uint64_t> checked;
            uint64_t fallback = 0;

            ~Coverage()
            {
                uint64_t total = 0;
                for (auto [address, count] : checked)
                {
                    std::fprintf(stderr, "[sc3:decomp] 0x%08x %llu checks\n", address, static_cast<unsigned long long>(count));
                    total += count;
                }
                std::fprintf(stderr, "[sc3:decomp] %zu routines, %llu checks, %llu fallbacks\n",
                             checked.size(), static_cast<unsigned long long>(total), static_cast<unsigned long long>(fallback));
            }
        };
    }

    void colourLerp(Memory &memory, R5900Context &cpu)
    {
        const auto first = memory.read<Vu0Vector>(getRegU32(&cpu, 5) & ~15u);
        const auto second = memory.read<Vu0Vector>(getRegU32(&cpu, 6) & ~15u);
        const auto weight = bozo::vu0::broadcast(cpu.fu[12]);
        setReturnU64(&cpu, getRegU64(&cpu, 4));
        setRegU32(&cpu, 3, cpu.fu[12]);
        std::memcpy(&cpu.vu0_vf[3], &cpu.r[3], 16);
        cpu.vu0_vf[2] = second;
        bozo::vu0::mul(&cpu, cpu.vu0_acc, first, bozo::vu0::bc(cpu.vu0_vf[0], 3), 15);
        bozo::vu0::msub(&cpu, cpu.vu0_acc, cpu.vu0_acc, first, weight, 15);
        bozo::vu0::madd(&cpu, cpu.vu0_vf[1], cpu.vu0_acc, second, weight, 15);
        memory.write(getRegU32(&cpu, 4) & ~15u, cpu.vu0_vf[1]);
    }

    void run(uint32_t address, uint8_t *ram, R5900Context *ctx, Runtime *rt, uint32_t entry, Original original, Leaf leaf)
    {
        static const Mode selected = mode();
        if (selected == Mode::Original || entry)
            return original(ram, ctx, rt, entry);

        R5900Context result;
        std::memcpy(&result, ctx, sizeof(result));
        Memory memory{ram};
        leaf(memory, result);
        result.pc = getRegU32(ctx, 31);
        if (selected == Mode::Check)
        {
            static thread_local Coverage coverage;
            original(ram, ctx, rt, entry);
            if (!memory.valid)
            {
                ++coverage.fallback;
                return;
            }
            const bool mismatch = memory.destination && std::memcmp(memory.destination, memory.bytes, memory.size);
            if (mismatch || std::memcmp(&result, ctx, sizeof(result)))
            {
                std::fprintf(stderr, "[sc3:decomp] 0x%08x %s mismatch returning to 0x%08x\n",
                             address, mismatch ? "memory" : "context", ctx->pc);
                std::abort();
            }
            ++coverage.checked[address];
            return;
        }
        if (!memory.valid)
            return original(ram, ctx, rt, entry);
        if (memory.destination)
            std::memcpy(memory.destination, memory.bytes, memory.size);
        std::memcpy(ctx, &result, sizeof(result));
    }
}
