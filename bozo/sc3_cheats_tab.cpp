#include "sc3_settings.h"

#include "sc3_port.h"

#include "bozo/app/settings_tabs.h"

#include <imgui.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#ifdef SC3_INPUT_ASSIST
#include "sc3_input_assist.h"

#include "bozo/app/app.h"

#include <filesystem>
#include <fstream>
#include <string>
#endif

namespace sc3::settings
{
    namespace
    {
        namespace ui = bozo::app::ui;

#ifdef SC3_INPUT_ASSIST
        std::filesystem::path assistPath;
        bool saveFailed = false;

        void loadAssist()
        {
            const auto folder = bozo::app::userDirectory();
            if (folder.empty())
                return;
            assistPath = folder / "input_assist.ini";
            std::ifstream in(assistPath);
            std::string key, value;
            char equals = 0;
            if (in >> key >> equals >> value && key == "enabled" && equals == '=' &&
                (value == "on" || value == "off"))
                assist::enabled.store(value == "on", std::memory_order_relaxed);
        }

        bool saveAssist(bool on)
        {
            if (assistPath.empty())
                return false;
            auto temp = assistPath;
            temp += ".tmp";
            std::ofstream out(temp, std::ios::trunc);
            out << "enabled = " << (on ? "on" : "off") << '\n';
            out.close();
            std::error_code ec;
            if (out) {
                std::filesystem::rename(temp, assistPath, ec);
                if (!ec)
                    return true;
            }
            std::filesystem::remove(temp, ec);
            return false;
        }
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
            bool on = assist::enabled.load(std::memory_order_relaxed);
            if (ImGui::Checkbox("Input Assist", &on))
            {
                assist::generation.fetch_add(1, std::memory_order_relaxed);
                assist::enabled.store(on, std::memory_order_relaxed);
                saveFailed = !saveAssist(on);
            }
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextDisabled("Wider timing windows for selected Mitsurugi, Taki and Siegfried moves on both pads. Saved automatically.");
            if (saveFailed)
                ImGui::TextColored(ImVec4(1.0f, 0.72f, 0.3f, 1.0f), "Could not save input_assist.ini. Change applies until exit.");
            ImGui::PopTextWrapPos();
            ImGui::SeparatorText("Battle cheats");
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

    void installCheats()
    {
#ifdef SC3_INPUT_ASSIST
        loadAssist();
#endif
        bozo::app::ui::registerTab("Cheats", &draw);
    }
}
