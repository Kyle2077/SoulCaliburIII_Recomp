#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sc3
{
    // zlib's CRC-32 (the converters' zlib.crc32), slicing by 4.
    struct Crc32
    {
        uint32_t table[4][256];
        Crc32()
        {
            for (uint32_t i = 0; i < 256u; ++i)
            {
                uint32_t c = i;
                for (int k = 0; k < 8; ++k)
                    c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                table[0][i] = c;
            }
            for (uint32_t i = 0; i < 256u; ++i)
                for (int t = 1; t < 4; ++t)
                    table[t][i] = (table[t - 1][i] >> 8) ^ table[0][table[t - 1][i] & 0xFFu];
        }
        uint32_t operator()(uint32_t crc, const uint8_t *data, size_t size) const
        {
            crc = ~crc;
            for (; size >= 4u; size -= 4u, data += 4)
            {
                uint32_t word;
                std::memcpy(&word, data, 4);
                crc ^= word;
                crc = table[3][crc & 0xFFu] ^ table[2][(crc >> 8) & 0xFFu] ^ table[1][(crc >> 16) & 0xFFu] ^ table[0][crc >> 24];
            }
            for (; size; --size, ++data)
                crc = table[0][(crc ^ *data) & 0xFFu] ^ (crc >> 8);
            return ~crc;
        }
    };
    inline const Crc32 kCrc32;
}
