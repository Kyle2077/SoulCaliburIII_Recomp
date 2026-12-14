#include "../bozo/port/sc3_wipe.h"
#include <cassert>

struct Vertex
{
    float x, y;
    uint32_t z = 0xfeceb5u, rgba = 0x80000000u;
};

int main()
{
    sc3::WipeBand<Vertex> band;
    auto row = [&](int n, bool fill, unsigned z = 0xfeceb5u, unsigned alpha = 0x44) {
        const float y = 1823.5f + n;
        Vertex line[4] = {{1556, y, z}, {1730, y, z}};
        assert(band.append(line, alpha) == (fill ? 4u : 2u));
        if (fill)
            assert(line[2].y == y - 1 && line[3].y == y - 1 && line[2].x == 1556 && line[3].x == 1730);
    };
    for (int i = 0; i < 21; ++i)
        row(i, false);
    row(22, true);
    for (int i = 23; i < 44; ++i)
        row(i, false);
    row(45, true);
    row(47, false);
    for (int i = 0; i < 21; ++i)
        row(i, false);
    row(22, false, 1);
    for (int i = 0; i < 21; ++i)
        row(i, false);
    row(22, false, 0xfeceb5u, 0);
    for (int i = 0; i < 21; ++i)
        row(i, false);
    for (int i = 0; i <= 21; ++i)
    {
        const float y = i == 21 ? 22 : i;
        Vertex line[4] = {{1728, y}, {1554, y}};
        assert(band.append(line, 0x44) == (i == 21 ? 4u : 2u));
        if (i == 21)
            assert(line[2].x == 1728 && line[3].x == 1554);
    }
    band = {};
    row(22, false);
}
