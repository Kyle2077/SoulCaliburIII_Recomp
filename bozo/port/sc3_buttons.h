#pragma once

#include <cstdint>
#include <string_view>

namespace sc3::buttons
{
    enum class Kind : uint8_t { PlayStation, Xbox, Switch };
    enum class Choice : uint8_t { Game, Auto, PlayStation, Xbox, Switch };
    inline constexpr const char *names[] = {"game", "auto", "playstation", "xbox", "switch"};

    constexpr Choice parse(std::string_view text)
    {
        if (text == "ps")
            return Choice::PlayStation;
        if (text == "nintendo")
            return Choice::Switch;
        for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i)
            if (text == names[i])
                return static_cast<Choice>(i);
        return Choice::Game;
    }

    constexpr Kind resolve(Choice choice, Kind controller)
    {
        switch (choice)
        {
        case Choice::Auto: return controller;
        case Choice::Xbox: return Kind::Xbox;
        case Choice::Switch: return Kind::Switch;
        default: return Kind::PlayStation;
        }
    }

    enum class Page { Other, Buttons, Font };

    constexpr Page identify(uint64_t key, std::string_view name, uint32_t size)
    {
        if (!name.starts_with("elf/"))
            return Page::Other;
        const uint64_t paletteAndBlock = key & 0xFFFFFFFFFFull;
        if (paletteAndBlock == 0xD718000180ull && size == 0x12A0)
            return Page::Buttons;
        if (paletteAndBlock == 0xEFC0000900ull && size == 0x38DC0)
            return Page::Font;
        return Page::Other;
    }

    constexpr bool dpad(float left, float top, float right, float bottom)
    {
        const float x = (left + right) * 0.5f, y = (top + bottom) * 0.5f;
        return x >= 67.0f && x < 243.0f && y >= 668.0f && y <= 696.0f &&
               right > left && right - left <= 26.0f && bottom > top && bottom - top <= 30.0f;
    }

    Page pageFor(uint64_t key);
    Choice choice();
    void setChoice(Choice choice);
    bool filled();
    void setFilled(bool on);
    void setController(Kind kind);
}
