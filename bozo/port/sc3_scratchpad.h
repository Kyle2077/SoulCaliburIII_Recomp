#pragma once

#include "bozo/runtime.h"

#include <cstring>
#include <stdexcept>

namespace sc3::packet
{
    inline void copyScratchpad(bozo::GuestMemory &memory, uint32_t ram, uint32_t scratchpad, uint32_t quadwords, bool toScratchpad)
    {
        for (uint32_t i = 0; i < quadwords; ++i, ram += 16u, scratchpad += 16u)
        {
            uint8_t *r = memory.hostPointer(ram, 16);
            uint8_t *s = memory.hostPointer(0x70000000u | (scratchpad & 0x3FF0u), 16);
            if (!r || !s)
                throw std::runtime_error("sc3: scratchpad copy outside memory");
            std::memcpy(toScratchpad ? s : r, toScratchpad ? r : s, 16);
        }
    }
}
