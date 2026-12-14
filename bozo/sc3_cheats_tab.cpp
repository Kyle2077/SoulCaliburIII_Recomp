#include "sc3_settings.h"

#include "sc3_port.h"

#include "bozo/app/settings_tabs.h"

#include <imgui.h>

#include <cstdio>
#include <cstdlib>
#include <string>

namespace sc3::settings
{
    namespace
    {
        namespace ui = bozo::app::ui;

#ifdef SC3_INPUT_ASSIST
        std::string g_assistStatus;
#endif

        std::string atLaunch(std::string text, const char *variable)
        {
            const char *value = std::getenv(variable);
            if (value && *value)
                text += std::string(" (") + variable + "=" + value + " at launch)";
            return text;
        }

        void bySide(const char *label, const char *variable, const char *text, uint32_t (*get)(), void (*set)(uint32_t))
        {
            uint32_t sides = get();
            ui::beginRow(label, atLaunch(text, variable).c_str());
            for (uint32_t side = 0; side < cheats::kSides; ++side)
            {
                if (side)
                    ImGui::SameLine(0.0f, 24.0f * ImGui::GetStyle().FontScaleDpi);
                bool on = sides >> side & 1u;
                char name[8];
                std::snprintf(name, sizeof(name), "%uP", side + 1);
                if (ui::checkbox(name, &on))
                    sides = on ? sides | 1u << side : sides & ~(1u << side);
            }
            ui::endRow();
            set(sides);
        }

        void draw()
        {
#ifdef SC3_INPUT_ASSIST
            bool assist = options::inputAssist();
            if (ui::toggleRow("Input Assist",
                              atLaunch("Wider input windows for some of Mitsurugi's, Taki's and Siegfried's Just Frame moves and "
                                       "follow-ups, for the pads' fighters, not the computer's (applies at once, kept in sc3.ini).",
                                       "SC3_INPUT_ASSIST")
                                  .c_str(),
                              &assist))
            {
                options::setInputAssist(assist);
                g_assistStatus = saveInputAssist(assist);
            }
            if (!g_assistStatus.empty())
                ImGui::TextDisabled("%s", g_assistStatus.c_str());
            ui::heading("Battle cheats");
#endif
            const bool fight = cheats::health(0) >= 0.0f;
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextDisabled(fight ? "In a fight scene (the attract mode's too): changes apply at once." : "They act in a fight scene. Not saved: off at each launch "
                                                                               "unless an SC3_ variable turns one on.");
            ImGui::PopTextWrapPos();
            bool noAi = cheats::noAi();
            if (ui::toggleRow("The computer's fighters do nothing",
                              atLaunch("Its pad held released: it stands, never attacks or guards.", "SC3_NO_AI").c_str(), &noAi))
                cheats::setNoAi(noAi);
            ui::heading("By side");
            bySide("Infinite health", "SC3_INFINITE_HEALTH",
                   "The bar filled again after each hit (a blow that empties it at once still ends the round).", &cheats::infiniteHealth,
                   &cheats::setInfiniteHealth);
            bySide("One-hit KO", "SC3_ONE_HIT_KO", "The bar held at 1 of 240, the first hit ends the round.", &cheats::oneHitKo,
                   &cheats::setOneHitKo);
            bySide("Send back", "SC3_SEND_BACK",
                   "That side cannot lose a round, a ring out of its own is counted as the opponent's and a hit it takes knocks the "
                   "opponent out.",
                   &cheats::sendBack, &cheats::setSendBack);
            if (fight)
                for (uint32_t side = 0; side < cheats::kSides; ++side)
                    ImGui::Text("%uP (%s): health %.0f of 240", side + 1, cheats::computerSide(side) ? "computer" : "pad",
                                cheats::health(side));
        }
    }

    void installCheats() { bozo::app::ui::registerTab("Cheats", &draw); }
}
