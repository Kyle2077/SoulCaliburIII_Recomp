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

    // The Perfect call in the USA disc's announcer bank, observed at the round-ending
    // transfer. Identify the boot sample by content, since other buffers reuse high RAM
    // and the bank can move. Only hash a candidate after rejecting valid live audio.
    inline bool perfect(const uint8_t *boot, uint32_t bytes)
    {
        if (bytes != 7120)
            return false;
        uint32_t hash = 2166136261u;
        for (uint32_t i = 0; i < bytes; ++i)
            hash = (hash ^ boot[i]) * 16777619u;
        return hash == 0xb8692a24u;
    }

    inline bool restore(const uint8_t *live, const uint8_t *boot, uint32_t bytes)
    {
        if (!bytes || bytes % 16 || isAdpcm(live, bytes))
            return false;
        if (!isText(live, bytes) && !perfect(boot, bytes))
            return false;
        return isAdpcm(boot, bytes) && std::any_of(boot, boot + bytes, [](uint8_t b) { return b != 0; });
    }
}
