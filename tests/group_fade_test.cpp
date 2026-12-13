#include "../bozo/port/sc3_group_fade.h"
#include <cassert>
#include <initializer_list>

struct Game
{
    bool ownLevel = false;
    float level = 0.9f, volume = 0.9f, target = 0.0f, step = 0.0f, own = 0.0f;
    int frames = 0, count = 0;
    bool running = false;

    void fade(int n, float from, float to)
    {
        to = sc3::audio::fadeTarget(running, target, level, to);
        volume = from;
        running = true;
        target = to;
        step = (to - from) / static_cast<float>(n);
        frames = n;
        count = 0;
        own = from;
        level = from;
    }
    void frame()
    {
        if (running)
        {
            if (count++ < frames)
                level = ownLevel ? own += step : volume + step;
            else
            {
                level = target;
                running = false;
            }
        }
        volume = level;
    }
};

int main()
{
    assert(sc3::audio::fadeTarget(false, 0.5f, 0.9f, 0.9f) == 0.9f);
    assert(sc3::audio::fadeTarget(true, 0.9f, 0.3f, 0.3f) == 0.9f);
    assert(sc3::audio::fadeTarget(true, 0.9f, 0.3f, 0.0f) == 0.0f);

    for (const bool ownLevel : {false, true})
    {
        Game game{ownLevel};
        for (int move = 0; move < 10; ++move)
        {
            game.fade(120, 0.0f, game.level);
            assert(game.volume == 0.0f && game.target == 0.9f);
            for (int i = 0; i < 39; ++i)
            {
                game.frame();
                assert(game.volume <= 0.9f);
            }
            assert(game.running && game.level > 0.29f && game.level < 0.3f);
        }
        for (int i = 0; i < 82; ++i)
        {
            game.frame();
            assert(game.volume <= 0.9001f);
        }
        assert(!game.running && game.level == 0.9f && game.volume == 0.9f);

        game.fade(120, 0.0f, game.level);
        for (int i = 0; i < 121; ++i)
            game.frame();
        assert(!game.running && game.level == 0.9f);
    }
    return 0;
}
