// Synthetic fighter records only. No disc, generated functions or game process.
#include "../bozo/port/sc3_input_assist.h"

#include <cassert>
#include <vector>

using namespace sc3::assist;

namespace
{
    std::vector<uint8_t> ram(0x2000000);
    constexpr uint32_t p = player1, args = 0x1000;

    template<class T> void put(uint32_t at, T value)
    {
        std::memcpy(ram.data() + at, &value, sizeof value);
    }

    void fighter(uint16_t style, uint16_t move, float time, uint16_t held, uint16_t pressed)
    {
        put(p + 0x2120, style);
        put(p + 0x2122, style);
        put(p + 0x4014, p + 0x310);
        put(p + 0x312, move);
        put(p + 0x318, time);
        put(p + 0x20e8, held);
        put(p + 0x20ec, pressed);
    }

    int check(uint16_t op, uint16_t first, int last = -1)
    {
        put(args, op);
        put(args + 2, first);
        put(args + 4, uint16_t(last));
        return adjust(ram.data(), p, last < 0 ? 2 : 3, args);
    }

    // Start near the end of the circular history to exercise wraparound.
    void press(unsigned frame, uint16_t button)
    {
        const unsigned pos = (318 + frame) % 320;
        put(frameNumber, frame);
        put(p + 0x2880, pos);
        put(p + 0x2888 + 12 * pos, button);
        put(p + 0x288a + 12 * pos, button);
    }

    uint64_t aga(unsigned first, unsigned second, bool interrupt = false)
    {
        std::memset(ram.data() + p + 0x2888, 0, 320 * 12);
        press(0, 1);
        press(first, 8);
        fighter(7, 0xcf, float(first), 8, 8);
        const unsigned cancel = first <= 2 ? 0x135 : 0x136;
        assert(backspin::select(ram.data(), p, 1, cancel) == cancel);
        if (interrupt)
            press(first + 1, 2);
        press(first + second, 1);
        const bool idle = second > first;
        fighter(7, idle ? 0xffff : cancel, 50, 1, 1);
        return backspin::select(ram.data(), p, 1, idle ? 0xcf : 0x147);
    }
}

int main()
{
    fighter(1, 0xcf, 7, 3, 1);
    assert(check(8, 1, 2) == -1);
    assert(aga(1, 12) == 0xcf);
    enabled = true;
    fighter(1, 0xcf, 7, 3, 1);
    assert(check(5, 2) == 0 && check(8, 1, 2) == 1);
    put(p + 0x2118, 2u); // CPU
    assert(check(8, 1, 2) == -1);
    put(p + 0x2118, 0u);
    fighter(1, 0xcf, 8, 3, 1);
    assert(check(5, 2) == -1 && check(8, 1, 2) == -1);
    fighter(1, 0xd3, 8, 0x1000, 0x1000);
    assert(check(8, 0, 1) == 1);
    fighter(1, 0x120, 41, 0, 0);
    press(30, 2);
    press(41, 0);
    assert(check(6, 2) == 1);
    fighter(1, 0x120, 50, 2, 2);
    assert(check(8, 41, 46) == 1);

    // Early A taps in Half Moon Death survive a cleared input history.
    for (unsigned frame : {2u, 8u, 14u})
    {
        press(frame, 1);
        fighter(1, 0x1c7, float(frame), 1, 1);
        assert(check(6, 1) == -1);
    }
    std::memset(ram.data() + p + 0x2888, 0, 320 * 12);
    press(50, 0);
    fighter(1, 0x1cd, 5, 0, 0);
    assert(check(6, 1) == 1);
    press(73, 0);
    fighter(1, 0x1cf, 8, 0, 0);
    assert(check(6, 1) == 1);

    ++generation; // A state load invalidates the cached stance taps.
    assert(check(6, 1) == -1);

    for (int t = 1; t <= 20; ++t)
    {
        fighter(3, 0xdc, float(t), 1, 1);
        const bool precise = t >= 13 && t <= 17;
        const bool valid = t >= 3 && t <= 19;
        assert(check(8, 16) == (valid ? int(precise) : -1));
        assert(check(8, 17, 19) == (valid ? int(!precise) : -1));
        fighter(7, 0xcf, float(t), 1, 1);
        // 16 and 17 are already precise in the original script.
        assert(check(8, 1, 15) == (t >= 5 && t <= 15 ? 0 : -1));
        fighter(7, 0xd0, float(t), 0x400, 0x400);
        assert(check(8, 0, 1) == (t >= 2 && t <= 6 ? 1 : -1));
    }

    for (unsigned x = 1; x <= 16; ++x)
        for (unsigned y = 1; y <= 16; ++y)
            assert(aga(x, y) == (x <= 12 && y <= 12 ? 0x146u : 0x147u));
    assert(aga(1, 17) == 0xcf);
    assert(aga(17, 1) == 0x147); // Unchanged request when no valid cancel was recorded.
    assert(aga(2, 6, true) == 0xcf);
    assert(backspin::select(ram.data(), p, 1, 0xc2) == 0xc2);
}
