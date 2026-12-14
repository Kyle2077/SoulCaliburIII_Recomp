#pragma once

#include <algorithm>
#include <cstdint>

namespace sc3::movies
{
    // The full-screen film's black bands, each film's own, measured once in its pictures (the disc's films, and a
    // pack's at 1440 x 1080, alike: parts of the height): the rows lit in any of its pictures. Not found as it plays
    // (taken from the rows lit so far, a film lighting up from black, the opening film and the Chronicles of the
    // Sword's 8 seconds in, was cut to its lit part, then shown whole: a zoom in and out). The film is shown without
    // them in 16:9, enlarged in proportion about its centre, its sides cut (which also hides the shaking columns at the
    // left edge of the films' pictures); in 4:3 it keeps them.
    struct FilmBands
    {
        float top = 0.0f, bottom = 1.0f; // parts of the height: the lit rows

        void film(uint32_t file)
        {
            struct Bands { uint32_t file; float top, bottom; };
            // Rows of 270 (measured at 360 x 270): 00 the opening film (a dark strip at its foot), 01 and 04 a dark
            // row or three at the top and foot, 02 a black frame round it (15 rows, 16 columns); the others lit to
            // their edges.
            static constexpr Bands kBands[] = {{0u, 0.0f, 263.0f}, {1u, 3.0f, 267.0f}, {2u, 15.0f, 254.0f}, {4u, 3.0f, 267.0f}};
            top = 0.0f, bottom = 1.0f;
            for (const Bands &b : kBands)
                if (b.file == file)
                    top = b.top / 270.0f, bottom = b.bottom / 270.0f;
        }

        // u0 v0 u1 v1. A little more left out on every side, about the centre (kEdge of the height above and below,
        // the width in proportion): the films' darker first and last rows showed as thin black lines at the top and
        // bottom.
        void view(float out[4], bool wide) const
        {
            constexpr float kEdge = 0.012f;
            // In 4:3, the whole picture, its bands kept (as the PS2 shows it).
            out[0] = 0.0f, out[1] = 0.0f, out[2] = 1.0f, out[3] = 1.0f;
            if (!wide)
                return;
            out[1] = top, out[3] = bottom;
            const float middle = 0.5f * (out[1] + out[3]), half = 0.5f * (out[3] - out[1]) * (1.0f - 2.0f * kEdge);
            out[1] = middle - half;
            out[3] = middle + half;
            out[0] = 0.5f - half;
            out[2] = 0.5f + half;
        }
    };
    struct FilmPlacement
    {
        float rect[4] = {1728.0f, 1824.0f, 2368.0f, 2272.0f};
        uint32_t firstScene = ~0u;
        unsigned gap = 0;
        bool placed = false, ended = false;

        bool show(uint32_t scene, const float *placement)
        {
            if (ended)
                return false;
            if (firstScene == ~0u)
                firstScene = scene;
            if (placement)
            {
                std::copy_n(placement, 4, rect);
                placed = true;
                gap = 0;
            }
            else if (placed)
                gap = std::min(gap + 1, 5u);
            else if (scene != firstScene)
                ended = true;
            return !ended && gap <= 4;
        }
    };
}
