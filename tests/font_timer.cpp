#include "sc3_fonts.cpp"

#include <cassert>

int main()
{
    using namespace sc3::fonts;
    TimerEffects effects;
    const auto compare = [&](Face face, const std::u32string &text, uint32_t colour)
    {
        const std::vector<Line> lines{{text}};
        const Word direct = make(face, lines, false, false, colour, colour, ~0u);
        const Word cached = make(face, lines, false, false, colour, colour, ~0u, &effects);
        assert(direct.texture && cached.texture);
        assert(direct.texture->width == cached.texture->width && direct.texture->height == cached.texture->height);
        assert(direct.texture->rgba == cached.texture->rgba);
    };
    const auto populated = [&]
    {
        return std::count_if(effects.samples.begin(), effects.samples.end(), [](const auto &sample) { return sample.scratch >= 0.0f; });
    };

    constexpr uint32_t base = 0xFFFFFFu | kTitleWorn | kTitleMarble;
    compare(Face::Timer, U"7", base & ~kTitleWorn);
    compare(Face::Timer, U"7", base & ~kTitleMarble);
    assert(populated() == 0);

    const auto renderTimers = [&](uint32_t palette)
    {
        compare(Face::TimerSign, U"\u221e", base | palette);
        for (int n = 99; n >= 0; --n)
        {
            const auto digits = std::to_string(n);
            compare(Face::Timer, std::u32string(digits.begin(), digits.end()), base | palette);
        }
    };
    renderTimers(kTitleGold);
    const auto gold = populated();
    assert(gold > 0);
    renderTimers(kTitleRed);
    assert(populated() == gold);

    assert(effects.at(TimerEffects::width, 0) == nullptr);
    assert(effects.at(0, TimerEffects::height) == nullptr);
    compare(Face::Timer, U"12345", base | kTitleGold);
}
