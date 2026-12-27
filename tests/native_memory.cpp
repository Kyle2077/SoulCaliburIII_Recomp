#include "sc3_buffer.h"
#include "sc3_input_assist.h"

#include <cassert>

using namespace sc3::memory;

static void split()
{
    enabled = true;
    Storage first, second;
    auto *ram = first.handle();
    constexpr uint32_t end = 0x2005000;
    assert(!first.span(0, 0x2000000));
    assert(!first.span(end, 1));
    assert(!first.span(1, UINT32_MAX));
    assert(!first.span(UINT32_MAX, 2));
    assert(first.span(end - 1, 1));
    assert(first.available(end) == 0);

    auto &frame = *reinterpret_cast<FrameState *>(at(ram, frameBase, sizeof(FrameState)));
    frame.number = 71;
    assert(load<uint32_t>(ram, 0x46e608) == 71);
    assert(load<uint32_t>(second.handle(), 0x46e608) == 0);
    uint8_t flag = 1;
    write(ram, 0x46e5dd, &flag, 1);
    assert(frame.skipped == 1);

    constexpr uint32_t cuts[] = {0x100000, 0x467100, 0x46e5c0, 0x46e610, 0x6556c0, 0x2000000};
    std::vector<uint8_t> scratch;
    assert(buffer(ram, 0x200, 32, scratch) == at(ram, 0x200, 32));
    assert(scratch.empty());
    for (uint32_t cut : cuts)
    {
        const auto *clear = buffer(second.handle(), cut - 8, 16, scratch);
        uint8_t zeros[16] = {};
        assert(clear == scratch.data() && !std::memcmp(clear, zeros, 16));
        assert(!first.span(cut - 1, 2));
        assert(first.available(cut - 1) == 1);
        uint64_t pattern = 0x123456789abcdef0ull + cut;
        write(ram, cut - 3, &pattern, sizeof(pattern));
        assert(load<uint64_t>(ram, cut - 3) == pattern);
        uint16_t half;
        std::memcpy(&half, reinterpret_cast<uint8_t *>(&pattern) + 2, 2);
        assert(sc3::assist::read<uint16_t>(ram, cut - 1) == half);
        uint8_t partial[6] = {};
        read(ram, cut - 3, partial, 5);
        assert(!std::memcmp(partial, &pattern, 5) && partial[5] == 0);
        assert(!view(ram, cut - 1, 2));
        assert(!std::memcmp(buffer(ram, cut - 3, 8, scratch), &pattern, 8));
        assert(std::memcmp(at(ram, cut - 3, 3), &pattern, 3) == 0);
        assert(std::memcmp(at(ram, cut, 5), reinterpret_cast<uint8_t *>(&pattern) + 3, 5) == 0);
    }
    uint32_t offset = 0;
    unsigned runs = 0;
    first.visit(0, end, [&](uint8_t *p, uint32_t n) {
        assert(p == first.span(offset, n));
        assert(n && n < 0x2000000);
        write(second.handle(), offset, p, n);
        offset += n;
        ++runs;
    });
    assert(offset == end && runs == 7);
    assert(load<uint32_t>(second.handle(), 0x46e608) == 71);
    for (uint32_t cut : cuts)
        assert(load<uint64_t>(second.handle(), cut - 3) == 0x123456789abcdef0ull + cut);
}

int main()
{
    split();
    enabled = false;
    Storage legacy;
    auto *ram = legacy.handle();
    assert(legacy.span(0, 0x2005000) == ram);
    uint32_t value = 42;
    write(ram, 0x46e608, &value, sizeof(value));
    assert(at(ram, 0x46e608) == ram + 0x46e608);
    assert(load<uint32_t>(ram, 0x46e608) == value);
}
