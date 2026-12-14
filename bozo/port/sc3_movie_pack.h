#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace sc3::movies
{
    // movie_pack/<index>_<key>.mp4: <index> the movie's place in MOVIE.AFS, <key> the CRC-32 of its first 64 KB then of
    // its size (4 bytes, little-endian), as scripts/sc3_movies_extract.py names the disc's movies.
    inline std::string packName(uint32_t file, uint32_t key)
    {
        char name[32];
        std::snprintf(name, sizeof(name), "%02u_%08x.mp4", file, key);
        return name;
    }

    // A pack picture's size over the disc's, 0 when the port does not show it. A preview is a texture the game draws
    // in its own texels: a whole number of times the disc's size, the same both ways, 8 at most. A full-screen movie
    // is shown in the disc's picture's place whatever its size (1), up to 4 times the disc's each way: its decoded
    // pictures wait in a queue of up to 48.
    inline uint32_t packScale(bool fullScreen, uint32_t discWidth, uint32_t discHeight, uint32_t width, uint32_t height)
    {
        if (discWidth == 0u || discHeight == 0u || width == 0u || height == 0u)
            return 0u;
        if (fullScreen)
            return width <= discWidth * 4u && height <= discHeight * 4u ? 1u : 0u;
        const uint32_t scale = width / discWidth;
        return width % discWidth == 0u && height == discHeight * scale && scale <= 8u ? scale : 0u;
    }

    // One pack picture is shown for each of the disc's: the same frame rate, and the same length where both are known
    // (0: not known) to half a second (FFmpeg's length of a disc movie is a few pictures off).
    inline bool packTimed(double discRate, double discSeconds, double rate, double seconds)
    {
        if (!(discRate > 0.0) || !(rate > 0.0) || std::fabs(rate - discRate) > discRate * 0.01)
            return false;
        return !(discSeconds > 0.0) || !(seconds > 0.0) || std::fabs(seconds - discSeconds) <= 0.5;
    }
}
