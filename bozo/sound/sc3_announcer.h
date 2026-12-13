#pragma once

#include <algorithm>
#include <cstdint>

namespace sc3::audio::announcer
{
    // PS2 ADPCM: each 16-byte block's header, shift 0..12, filter 0..4, flags 0..7.
    inline bool isAdpcm(const uint8_t *data, uint32_t bytes)
    {
        for (uint32_t at = 0; at + 16u <= bytes; at += 16u)
            if ((data[at] & 0x0Fu) > 12u || (data[at] >> 4) > 4u || data[at + 1] > 7u)
                return false;
        return true;
    }

    // Text (the victory lines, Latin-1): its first 256 bytes nine in ten letters, accented letters, spaces, punctuation or
    // line breaks (a string's end, a zero, not counted: silence is zeros too).
    inline bool isText(const uint8_t *data, uint32_t bytes)
    {
        const uint32_t n = bytes < 256u ? bytes : 256u;
        uint32_t text = 0;
        for (uint32_t i = 0; i < n; ++i)
            text += data[i] == 0x0Au || (data[i] >= 0x20u && data[i] < 0x7Fu) || data[i] >= 0xC0u ? 1u : 0u;
        return n != 0u && text * 10u >= n * 9u;
    }

    // Exact RDRAM transfers seen recovering announcer clips from the victory
    // text overwrite. The music buffers also live in high RAM and change normally.
    constexpr bool clip(uint32_t address, uint32_t bytes)
    {
        switch (address)
        {
        case 0x01f7dc80: case 0x01f7fc80: return bytes == 2048;
        case 0x01f7de00: return bytes == 2432;
        case 0x01f7f080: case 0x01f81080: return bytes == 1024;
        case 0x01f80c80: return bytes == 1024 || bytes == 2048;
        default: return false;
        }
    }

    inline bool restore(uint32_t address, const uint8_t *live, const uint8_t *boot, uint32_t bytes)
    {
        if (!bytes || bytes % 16 || isAdpcm(live, bytes))
            return false;
        if (!clip(address, bytes) && !isText(live, bytes))
            return false;
        return isAdpcm(boot, bytes) && std::any_of(boot, boot + bytes, [](uint8_t b) { return b != 0; });
    }
}
