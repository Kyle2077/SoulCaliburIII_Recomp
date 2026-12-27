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
}

int main()
{
    check(true);
    check(false);
}
