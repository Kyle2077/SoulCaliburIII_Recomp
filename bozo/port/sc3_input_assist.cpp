// Only the verified US build declares these two entry points (see cmake/bozo.cmake).
#ifdef SC3_INPUT_ASSIST
#include "sc3_port.h"
#include "sc3_input_assist.h"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace sc3::assist
{
    static_assert(player1 == addr::Fighters && frameNumber == addr::FrameNumber);

    namespace
    {
        bool g_log = false;

        unsigned side(const uint8_t *ram, uint32_t fighter) { return (read<uint8_t>(ram, fighter + 0x20c0) & 1u) + 1u; }

        void condition(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t fighter = getRegU32(ctx, 4), count = getRegU32(ctx, 5), args = getRegU32(ctx, 6);
            const int result = adjust(ram, fighter, count, args);
            const uint16_t move = result >= 0 ? read<uint16_t>(ram, fighter + 0x312) : 0;
            const float time = result >= 0 ? read<float>(ram, fighter + 0x318) : 0.0f;
            func_0x189920(ram, ctx, runtime);
            // Preserve the original's side effects and any transfer out of the function.
            if (result >= 0 && !ctx->leaving && ctx->pc == getRegU32(ctx, 31))
            {
                if (g_log && getRegU32(ctx, 2) != static_cast<uint32_t>(result))
                {
                    const std::string last = count == 3 ? ", " + std::to_string(read<uint16_t>(ram, args + 4)) : "";
                    std::fprintf(stderr, "[sc3:assist] frame %u: %uP move 0x%x at %.0f: test %u(%u%s) answered %d, the game's %u\n",
                                 read<uint32_t>(ram, frameNumber), side(ram, fighter), move, time, read<uint16_t>(ram, args),
                                 read<uint16_t>(ram, args + 2), last.c_str(), result, getRegU32(ctx, 2));
                }
                setReturnU64(ctx, result);
            }
        }

        void action(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
        {
            const uint32_t fighter = getRegU32(ctx, 4), layer = getRegU32(ctx, 5);
            const uint64_t asked = getRegU64(ctx, 6), chosen = backspin::select(ram, fighter, layer, asked);
            if (g_log && layer == 1 && (fighter == player1 || fighter == player2))
            {
                char replaced[40] = "";
                if (chosen != asked)
                    std::snprintf(replaced, sizeof(replaced), " in place of 0x%llx", static_cast<unsigned long long>(asked));
                std::fprintf(stderr, "[sc3:assist] frame %u: %uP action 0x%llx%s\n", read<uint32_t>(ram, frameNumber), side(ram, fighter),
                             static_cast<unsigned long long>(chosen), replaced);
            }
            setRegU64(ctx, 6, chosen);
            func_0x1b28c8(ram, ctx, runtime);
        }
    }

    void install(Registry &runtime)
    {
        const char *log = std::getenv("SC3_ASSIST_LOG");
        g_log = log && *log && *log != '0';
        runtime.registerFunction(0x189920u, &condition);
        runtime.registerFunction(0x1B28C8u, &action);
    }
}
#endif
