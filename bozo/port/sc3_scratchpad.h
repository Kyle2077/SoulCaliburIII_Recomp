#pragma once

#include "bozo/runtime.h"

#include <cstring>
#include <stdexcept>

namespace sc3::packet
{
    inline void copyScratchpad(bozo::GuestMemory &memory, uint32_t ram, uint32_t scratchpad, uint32_t quadwords, bool toScratchpad)
    {
        const uint32_t offset = scratchpad & 0x3FF0u;
        if (quadwords && quadwords <= (bozo::kScratchpadBytes - offset) / 16u)
        {
            const uint32_t bytes = quadwords * 16u;
            const int64_t flat = memory.flatOffset(ram, bytes);
            if (flat >= 0 && flat < bozo::kRamSize)
            {
                bool direct = false;
                memory.visit(0, 0, [&](uint8_t *, uint32_t) { direct = true; });
                if (direct)
                {
                    uint8_t *s = memory.scratchpad() + offset;
                    memory.visit(static_cast<uint32_t>(flat), bytes, [&](uint8_t *r, uint32_t n) {
                        std::memcpy(toScratchpad ? s : r, toScratchpad ? r : s, n);
                        s += n;
                    });
                    return;
                }
            }
        }

        for (uint32_t i = 0; i < quadwords; ++i, ram += 16u, scratchpad += 16u)
        {
            uint8_t *r = memory.hostPointer(ram, 16);
            uint8_t *s = memory.hostPointer(0x70000000u | (scratchpad & 0x3FF0u), 16);
            if (!r || !s)
                throw std::runtime_error("sc3: scratchpad copy outside memory");
            std::memmove(toScratchpad ? s : r, toScratchpad ? r : s, 16);
        }
    }
}
