#include "sc3_scratchpad.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
    struct Transfer
    {
        uint32_t ram, scratch, words;
    };

    struct State
    {
        bozo::GuestMemory memory;
        std::array<uint8_t, 4096> page;
        std::vector<std::pair<uint32_t, uint32_t>> calls;

        void redirect(uint32_t start)
        {
            redirected = start;
            memory.setResolver([](void *user, uint32_t address, uint32_t size) -> uint8_t * {
                auto &state = *static_cast<State *>(user);
                state.calls.emplace_back(address, size);
                uint32_t offset = address - state.redirected;
                return uint64_t(offset) + size <= state.page.size() ? state.page.data() + offset : nullptr;
            }, this);
        }

        uint32_t redirected = 0;
    };

    bool reference(bozo::GuestMemory &memory, Transfer t, bool to)
    {
        for (uint32_t i = 0; i < t.words; ++i)
        {
            auto *ram = memory.hostPointer(t.ram + i * 16u, 16);
            auto *spr = memory.hostPointer(0x70000000u | ((t.scratch + i * 16u) & 0x3FF0u), 16);
            if (!ram || !spr)
                return false;
            uint8_t word[16];
            std::memcpy(word, to ? ram : spr, 16);
            std::memcpy(to ? spr : ram, word, 16);
        }
        return true;
    }
}

int main()
{
    State expected, actual;
    const auto checkVisit = [&](unsigned expectedVisits) {
        unsigned visits = 0;
        actual.memory.visit(0, 0, [&](uint8_t *, uint32_t) { ++visits; });
        if (visits != expectedVisits || !actual.calls.empty())
            std::abort();
    };
    checkVisit(1);
    actual.redirect(0);
    checkVisit(0);
    actual.memory.setResolver(nullptr, nullptr);
    std::mt19937 random(17);
    for (uint32_t i = 0; i < bozo::kFlatBytes; ++i)
        expected.memory.flat()[i] = random();
    auto check = [&](Transfer t, bool to) {
        for (uint32_t i = 0; i < bozo::kScratchpadBytes; ++i)
            expected.memory.scratchpad()[i] = random();
        for (auto &byte : expected.page)
            byte = random();
        std::memcpy(actual.memory.flat(), expected.memory.flat(), bozo::kFlatBytes);
        actual.page = expected.page;
        expected.calls.clear();
        actual.calls.clear();
        const bool ok = reference(expected.memory, t, to);
        bool copied = true;
        try
        {
            sc3::packet::copyScratchpad(actual.memory, t.ram, t.scratch, t.words, to);
        }
        catch (const std::runtime_error &error)
        {
            if (std::string_view(error.what()) != "sc3: scratchpad copy outside memory")
                throw;
            copied = false;
        }
        if (ok != copied || actual.calls != expected.calls || actual.page != expected.page ||
            std::memcmp(actual.memory.flat(), expected.memory.flat(), bozo::kFlatBytes))
        {
            std::fprintf(stderr, "copy mismatch: ram=%08x scratch=%08x words=%u to=%d\n", t.ram, t.scratch, t.words, to);
            std::abort();
        }
    };

    for (bool to : {false, true})
    {
        constexpr Transfer cases[] = {
            {0xFFFFFFFF, 0, 0}, {0xFFFFFFFF, 0, 1}, {0, 0, 1}, {0x2004, 0x70000017, 12},
            {0x20000020, 0x2050, 507}, {0x30000000, 0xFFFFF000, 256}, {0x80000000, 0, 1024},
            {0xA0000000, 0xFFFFFFFF, 2050}, {bozo::kRamSize - 32, 0x3FF0, 3},
            {bozo::kRamSize - 35, 0x120, 4}, {bozo::kRamSize - 32, 0, 0x10000001},
            {bozo::kVu0DataBase, 0x10, 256}, {bozo::kVu0DataBase + 0xFE0, 0, 3},
            {0x70000000, 0, 8}, {0x70000010, 0, 64}, {0x70000000, 16, 64},
            {0x70000007, 0, 12}, {0x70003FE0, 0, 3},
        };
        for (auto t : cases)
            check(t, to);
        for (unsigned i = 0; i < 16; ++i)
            check({uint32_t(random() % bozo::kRamSize), uint32_t(random()), uint32_t(random() % 1536)}, to);
        for (uint32_t page : {0x1000u, bozo::kFlatScratchpadOffset + 0x1000u})
        {
            expected.redirect(page);
            actual.redirect(page);
            check({0, 0, 1}, to);
            check({0xFE0, 0xFE0, 262}, to);
            check({0x80001000, 0x1020, 125}, to);
        }
        expected.memory.setResolver(nullptr, nullptr);
        actual.memory.setResolver(nullptr, nullptr);
    }
}
