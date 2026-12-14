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

    Choice choice();
    void setChoice(Choice choice);
    bool filled();
    void setFilled(bool on);
    void setController(Kind kind);
}
