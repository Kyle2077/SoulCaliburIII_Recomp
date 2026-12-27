#pragma once

#include "bozo/recomp.h"
#include "bozo/decomp/call.h"

namespace sc3::decomp
{
    struct Memory
    {
        uint8_t *ram;
        bool valid = true;
        uint8_t *destination = nullptr;
        uint8_t bytes[16]{};
        size_t size = 0;

        template <typename T>
        bool mapped(uint32_t address) const
        {
#ifdef SC3_NATIVE_MEMORY
            if (sc3::memory::enabled && address < bozo::kRamSize)
                return reinterpret_cast<const sc3::memory::Storage *>(ram)->span(address, sizeof(T)) != nullptr;
#endif
            return address <= bozo::kRamSize - sizeof(T) ||
                   address - bozo::kScratchpadAt <= bozo::kScratchpadSize - sizeof(T);
        }

        template <typename T>
        T read(uint32_t address)
        {
            if (mapped<T>(address))
                return bozo::decomp::load<T>(ram, address);
            valid = false;
            return {};
        }

        template <typename T>
        void write(uint32_t address, T value)
        {
            static_assert(sizeof(T) <= sizeof(bytes));
            if (!mapped<T>(address) || destination)
            {
                valid = false;
                return;
            }
            size = sizeof(T);
            destination = bozo::decomp::at(ram, address, size);
            std::memcpy(bytes, &value, size);
        }
    };

    using Original = void (*)(uint8_t *, R5900Context *, Runtime *, uint32_t);
    using Leaf = void (*)(Memory &, R5900Context &);
    void colourLerp(Memory &memory, R5900Context &cpu);
    void run(uint32_t address, uint8_t *ram, R5900Context *ctx, Runtime *rt, uint32_t entry, Original original, Leaf leaf);
}
