#include "sc3_buttons.h"
#include "sc3_wide.h"

#include "bozo/render/png_read.h"
#include "bozo/render/texture.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>

extern const unsigned char sc3_buttons_playstation[], sc3_buttons_xbox[], sc3_buttons_switch[];
extern const unsigned long sc3_buttons_playstation_size, sc3_buttons_xbox_size, sc3_buttons_switch_size;
extern const unsigned char sc3_buttons_playstation_filled[], sc3_buttons_xbox_filled[];
extern const unsigned long sc3_buttons_playstation_filled_size, sc3_buttons_xbox_filled_size;
extern const unsigned char sc3_buttons_playstation_dpad[], sc3_buttons_xbox_dpad[], sc3_buttons_switch_dpad[];
extern const unsigned long sc3_buttons_playstation_dpad_size, sc3_buttons_xbox_dpad_size, sc3_buttons_switch_dpad_size;

namespace sc3::buttons
{
    namespace
    {
        using TexturePtr = std::shared_ptr<const bozo::render::Texture>;

        std::atomic<Kind> g_controller{Kind::PlayStation};
        std::atomic<bool> g_filled{false};

        Choice fromEnvironment()
        {
            std::string text;
            if (const char *env = std::getenv("SC3_BUTTONS"))
                for (const char *c = env; *c; ++c)
                    text += static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
            return parse(text);
        }
        std::atomic<Choice> g_choice{fromEnvironment()};

        // A picture's texels as the port holds them (alpha 0x80 opaque), under a key of its own.
        TexturePtr decode(const unsigned char *data, unsigned long size, uint64_t key)
        {
            auto page = std::make_shared<bozo::render::Texture>();
            std::string error;
            if (!bozo::render::decodePng(data, size, page->width, page->height, page->rgba, &error))
            {
                std::fprintf(stderr, "[sc3:buttons] a button page could not be read: %s\n", error.c_str());
                return nullptr;
            }
            for (uint32_t &c : page->rgba)
                c = (c & 0x00FFFFFFu) | ((((c >> 24) * 128u + 127u) / 255u) << 24);
            page->key = key;
            page->version = 1;
            return page;
        }

        template <const unsigned char *Data>
        TexturePtr cached(unsigned long size, uint64_t key)
        {
            static const TexturePtr page = decode(Data, size, key);
            return page;
        }

        TexturePtr sheet(Choice choice, bool dpad)
        {
            const Kind kind = resolve(choice, g_controller.load(std::memory_order_relaxed));
            if (dpad)
            {
                if (kind == Kind::Xbox)
                    return cached<sc3_buttons_xbox_dpad>(sc3_buttons_xbox_dpad_size, 0x5C3B077000000011ull);
                if (kind == Kind::Switch)
                    return cached<sc3_buttons_switch_dpad>(sc3_buttons_switch_dpad_size, 0x5C3B077000000012ull);
                return cached<sc3_buttons_playstation_dpad>(sc3_buttons_playstation_dpad_size, 0x5C3B077000000010ull);
            }
            if (kind == Kind::Switch)
                return cached<sc3_buttons_switch>(sc3_buttons_switch_size, 0x5C3B077000000002ull);
            if (kind == Kind::Xbox)
                return filled() ? cached<sc3_buttons_xbox_filled>(sc3_buttons_xbox_filled_size, 0x5C3B077000000021ull)
                                : cached<sc3_buttons_xbox>(sc3_buttons_xbox_size, 0x5C3B077000000001ull);
            return filled() ? cached<sc3_buttons_playstation_filled>(sc3_buttons_playstation_filled_size, 0x5C3B077000000020ull)
                            : cached<sc3_buttons_playstation>(sc3_buttons_playstation_size, 0x5C3B077000000000ull);
        }
    }

    void setController(Kind kind) { g_controller.store(kind, std::memory_order_relaxed); }

    Choice choice() { return g_choice.load(std::memory_order_relaxed); }
    bool filled() { return g_filled.load(std::memory_order_relaxed); }
    void setFilled(bool on) { g_filled.store(on, std::memory_order_relaxed); }
    void setChoice(Choice choice) { g_choice.store(choice, std::memory_order_relaxed); }
}

namespace sc3::draw
{
    void applyButtons(KeyedBatch &batch, bool modern)
    {
        if (!batch.texture || batch.vertices.empty())
            return;
        const auto choice = buttons::choice();
        const bool original = choice == buttons::Choice::Game;
        const uint64_t key = batch.texture->key;
        if (original && !(modern && key == 0x001340efc0000900ull))
            return;

        const auto page = buttons::pageFor(key);
        if (page == buttons::Page::Other)
            return;
        const bool font = page == buttons::Page::Font;
        if (font)
        {
            if (batch.vertices.size() != 6u)
                return;
            float u0 = 1.0f, u1 = 0.0f, v0 = 1.0f, v1 = 0.0f;
            for (const auto &v : batch.vertices)
                u0 = std::min(u0, v.u), u1 = std::max(u1, v.u), v0 = std::min(v0, v.v), v1 = std::max(v1, v.v);
            if (!buttons::dpad(u0 * 512, v0 * 896, u1 * 512, v1 * 896))
                return;
            if (modern)
            {
                float x0 = batch.vertices[0].x, x1 = x0, y0 = batch.vertices[0].y, y1 = y0;
                for (const auto &v : batch.vertices)
                    x0 = std::min(x0, v.x), x1 = std::max(x1, v.x), y0 = std::min(y0, v.y), y1 = std::max(y1, v.y);
                const float pixel = (twoD::screenWide() ? 16.0f / 9.0f : 4.0f / 3.0f) / (640.0f / 448.0f);
                const float shape = y1 > y0 ? (x1 - x0) / (y1 - y0) * pixel : 1.0f;
                if (shape > 0.0f)
                {
                    const float sx = (20.0f / 24.0f) / shape;
                    const float mx = (x0 + x1) * 0.5f;
                    for (auto &v : batch.vertices)
                        v.x = mx + (v.x - mx) * sx;
                }
            }
        }
        if (original)
            return;
        auto hd = buttons::sheet(choice, font);
        if (!hd)
            return;
        if (font)
        {
            for (auto &v : batch.vertices)
            {
                v.u = (v.u * 512 - 68) / (22 * 8);
                v.v = (v.v * 896 - 670) / 24;
            }
            batch.material.clampU = batch.material.clampV = true;
        }
        else if (!twoD::screenWide() || key != 0x001341d718000180ull)
        {
            for (auto &v : batch.vertices)
                v.u -= 0.5f / 128, v.v -= 0.5f / 64;
        }
        batch.texture = std::move(hd);
        batch.material.tex0 = batch.texture->key;
        batch.material.nearest = false;
        batch.material.mipmap = {};
    }
}
