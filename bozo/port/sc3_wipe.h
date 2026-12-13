#pragma once

#include <algorithm>
#include <cstdint>

namespace sc3
{
    // The wipe draws 20 bands across 448 rows. Each has 21 or 22 consecutive
    // shaded lines, then a one-row gap. Coordinates are exact multiples of 1/16.
    template <class Vertex>
    struct WipeBand
    {
        Vertex last[2]{};
        unsigned rows = 0;
        float previousRight[2]{};

        // Append a line only at a band boundary. Preserve the gradient and avoid
        // extending a jagged edge to match a single unusually long neighbour.
        unsigned append(Vertex (&line)[4], uint64_t alpha)
        {
            const auto &a = line[0], &b = line[1];
            if (alpha != 0x44 || a.rgba != 0x80000000u || (b.rgba & 0x00ffffffu) ||
                a.y != b.y || a.z != b.z)
            {
                rows = 0;
                return 2;
            }
            const bool same = rows && a.z == last[0].z && b.rgba == last[1].rgba;
            const float step = a.y - last[0].y;
            const bool fill = same && (rows == 21 || rows == 22) && step == 2;
            if (fill)
            {
                line[2] = last[0];
                line[3] = last[1];
                const int left = last[0].x <= last[1].x ? 0 : 1;
                const float right = last[1 - left].x;
                line[2 + left].x = std::min({a.x, b.x, last[left].x});
                float ends[] = {previousRight[0], previousRight[1], right, std::max(a.x, b.x)};
                std::sort(ends, ends + 4);
                line[3 - left].x = std::max(right, ends[1]);
                line[2].y = line[3].y = a.y - 1;
            }
            rows = same && step == 1 ? rows + 1 : 1;
            previousRight[1] = previousRight[0];
            previousRight[0] = std::max(last[0].x, last[1].x);
            last[0] = a;
            last[1] = b;
            return fill ? 4 : 2;
        }
    };
}
