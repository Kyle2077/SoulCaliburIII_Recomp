#pragma once

#include "sc3_memory.h"

#include <vector>

namespace sc3::memory
{
    inline const uint8_t *buffer(const uint8_t *ram, uint32_t offset, uint32_t bytes, std::vector<uint8_t> &scratch)
    {
        if (const auto *p = view(ram, offset, bytes))
            return p;
        scratch.resize(bytes);
        read(ram, offset, scratch.data(), bytes);
        return scratch.data();
    }
}
