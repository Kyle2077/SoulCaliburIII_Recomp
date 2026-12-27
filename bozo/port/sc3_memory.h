#pragma once

#include <cstdint>

namespace sc3::memory
{
    template <class Byte>
    inline Byte *at(Byte *ram, uint32_t offset)
    {
        return ram + offset;
    }
}
