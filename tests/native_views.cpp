#include "sc3_scratchpad.h"
#include "bozo/decomp/call.h"

#include <cassert>

static void check(bool native)
{
    sc3::memory::enabled = native;
    Runtime runtime;
    auto &memory = runtime.memory;
    auto *ram = memory.ram();
    assert(ram == memory.flat());
    assert((memory.hostPointer(0, bozo::kRamSize) == nullptr) == native);
    if (!native)
        assert(memory.hostPointer(0, bozo::kRamSize) == ram);

    constexpr uint32_t counter = 0x46e608;
    bozo::store<uint32_t>(ram, nullptr, &runtime, counter, 42);
    for (uint32_t mirror : {0u, 0x20000000u, 0x30000000u, 0x80000000u, 0xa0000000u})
    {
        assert(bozo::decomp::load<uint32_t>(ram, mirror + counter) == 42);
        assert(memory.hostPointer(mirror + counter, 4) == memory.hostPointer(counter, 4));
    }
    bozo::decomp::store<uint32_t>(ram, counter, 91);
    assert(bozo::load<uint32_t>(ram, nullptr, &runtime, counter) == 91);
    assert(memory.hostPointer(bozo::kVu0DataBase, 16) == memory.vu0Data());
    assert(memory.hostPointer(bozo::kScratchpadBase, 16) == memory.scratchpad());

    constexpr uint32_t edge = sc3::memory::frameBase;
    constexpr uint64_t pattern = 0x123456789abcdef0ull;
    bozo::store<uint64_t>(ram, nullptr, &runtime, edge - 4, pattern);
    assert(bozo::load<uint64_t>(ram, nullptr, &runtime, 0x80000000u + edge - 4) == pattern);
    sc3::packet::copyScratchpad(memory, edge - 16, 0, 2, true);
    assert(bozo::decomp::load<uint64_t>(ram, bozo::kScratchpadBase + 12) == pattern);
    sc3::packet::copyScratchpad(memory, 0x10000, 0, 2, false);
    assert(bozo::load<uint64_t>(ram, nullptr, &runtime, 0x1000c) == pattern);

    unsigned visits = 0;
    auto empty = [&](uint8_t *, uint32_t n) { assert(!n); ++visits; };
    memory.visit(0, 0, empty);
    assert(visits == 1);
    uint8_t redirected[32] = {};
    memory.setResolver([](void *data, uint32_t offset, uint32_t n) -> uint8_t * {
        assert(n == 16);
        auto *page = static_cast<uint8_t *>(data);
        if (offset == 0x10010)
            return page;
        if (offset == bozo::kFlatScratchpadOffset + 16)
            return page + 16;
        return nullptr;
    }, redirected);
    memory.visit(0, 0, empty);
    assert(visits == 1);
    redirected[0] = 87;
    sc3::packet::copyScratchpad(memory, 0x10000, 0, 2, true);
    assert(redirected[16] == 87);
    redirected[16] = 56;
    sc3::packet::copyScratchpad(memory, 0x10000, 0, 2, false);
    assert(redirected[0] == 56);
}

int main()
{
    check(true);
    check(false);
}
