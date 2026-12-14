#include "sc3_settings.h"

#include "sc3_language.h"
#include "sc3_port.h"
#include "sc3_volume.h"
#include "sc3_fonts.h"

#include "bozo/app/app.h"
#include "bozo/app/settings_tabs.h"

#include <imgui.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace sc3::settings
{
    namespace
    {
        namespace ui = bozo::app::ui;

        struct Saved
        {
            bool deflicker = true;
            bool mipmaps = true;
            bool palDialog = false;
            bool wide2d = false;
            bool modernUi = false;
            bool ttfFonts = false;
            bool wideZoom = false;
            bool thxFilm = false;
            bool wideStart = true;
            bool modernStart = false;
            int movieVolume = 100;
            std::string language;
            bool quickSaves = false;
            bool moviePack = true;
            bool inputAssist = false;
            int buttons = 0; // buttons::Choice
            bool buttonsFilled = false;
        };
        Saved g_saved;
        std::string g_status;

        constexpr const char *kNoDeflicker = "SC3_NO_DEFLICKER";
        constexpr const char *kMipmaps = "SC3_MIPMAPS";
        constexpr const char *kPalDialog = "SC3_PAL_DIALOG";
        constexpr const char *kThxFilm = "SC3_THX_FILM";
        constexpr const char *kWide2d = "SC3_WIDE_2D";
        constexpr const char *kInterface = "SC3_INTERFACE";
        constexpr const char *kTtfFonts = "SC3_TTF_FONTS";
        // The Modern fonts are Latin ones, read from the Latin font pages' cells: never with the Korean disc.
        constexpr bool kLatinDisc = std::string_view(region::kBootElf) != "SCKA_200.59";
        constexpr const char *kWideZoom = "SC3_WIDE_ZOOM";
        constexpr const char *kWideStart = "SC3_WIDE_START";
        constexpr const char *kModernStart = "SC3_MODERN_START";
        constexpr const char *kMovieVolume = "SC3_MOVIE_VOLUME";
        constexpr const char *kLanguage = "SC3_LANGUAGE";
        constexpr const char *kLanguageNames[] = {"English", "Fran\xc3\xa7" "ais", "Deutsch", "Espa\xc3\xb1" "ol", "Italiano"};
        constexpr const char *kQuickSaves = "SC3_QUICK_SAVES";
        constexpr bool kRae = std::string_view(region::kSerial).find("RAE") != std::string_view::npos;
        constexpr const char *kMoviePack = "SC3_MOVIE_PACK";
        constexpr const char *kInputAssist = "SC3_INPUT_ASSIST";
        constexpr const char *kButtons = "SC3_BUTTONS";
        constexpr const char *kButtonNames[] = {"auto", "playstation", "xbox", "switch", "game"};

        std::filesystem::path configPath()
        {
            const std::filesystem::path folder = bozo::app::userDirectory();
            return folder.empty() ? std::filesystem::path() : folder / "sc3.ini";
        }

        const char *environment(const char *name)
        {
            const char *value = std::getenv(name);
            return value && *value ? value : nullptr;
        }

        const char *volumeAtLaunch()
        {
            int percent = 0;
            const char *value = environment(kMovieVolume);
            return value && options::parseVolume(value, percent) ? value : nullptr;
        }

        std::string trim(const std::string &text)
        {
            const size_t first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos)
                return {};
            return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
        }

        bool parseOnOff(const std::string &value, bool &on)
        {
            if (value == "on" || value == "1" || value == "true")
                on = true;
            else if (value == "off" || value == "0" || value == "false")
                on = false;
            else
                return false;
            return true;
        }

        void load()
        {
            const std::filesystem::path path = configPath();
            if (path.empty())
                return;
            std::ifstream file(path);
            std::string line;
            while (std::getline(file, line))
            {
                line = trim(line.substr(0, line.find('#')));
                const size_t equal = line.find('=');
                if (line.empty() || line.front() == '[' || equal == std::string::npos)
                    continue;
                const std::string name = trim(line.substr(0, equal)), value = trim(line.substr(equal + 1));
                if (name == "deflicker")
                    parseOnOff(value, g_saved.deflicker);
                else if (name == "mipmaps")
                    parseOnOff(value, g_saved.mipmaps);
                else if (name == "pal_dialog")
                    parseOnOff(value, g_saved.palDialog);
                else if (name == "wide_2d")
                    parseOnOff(value, g_saved.wide2d);
                else if (name == "interface")
                {
                    if (value == "modern" || value == "standard")
                        g_saved.modernUi = value == "modern";
                }
                else if (name == "ttf_fonts")
                    parseOnOff(value, g_saved.ttfFonts);
                else if (name == "wide_zoom")
                    parseOnOff(value, g_saved.wideZoom);
                else if (name == "thx_film")
                    parseOnOff(value, g_saved.thxFilm);
                else if (name == "wide_start")
                    parseOnOff(value, g_saved.wideStart);
                else if (name == "modern_start")
                    parseOnOff(value, g_saved.modernStart);
                else if (name == "movie_volume")
                    options::parseVolume(value.c_str(), g_saved.movieVolume);
                else if (name == "language" && options::languageCode(value))
                    g_saved.language = value;
                else if (name == "quick_saves")
                    parseOnOff(value, g_saved.quickSaves);
                else if (name == "movie_pack")
                    parseOnOff(value, g_saved.moviePack);
                else if (name == "input_assist")
                    parseOnOff(value, g_saved.inputAssist);
                else if (name == "buttons_filled")
                    parseOnOff(value, g_saved.buttonsFilled);
                else if (name == "buttons")
                {
                    for (int i = 0; i < 5; ++i)
                        if (value == kButtonNames[i])
                            g_saved.buttons = i;
                }
            }
        }

        bool save()
        {
            const std::filesystem::path path = configPath();
            if (path.empty())
                return false;
            std::ofstream file(path, std::ios::trunc);
            if (!file)
                return false;
            file << "# Soulcalibur III's own settings (the Game tab of the settings window, F2, writes this file; SC3_NO_DEFLICKER,\n"
                    "# SC3_MIPMAPS, SC3_PAL_DIALOG, SC3_THX_FILM, SC3_WIDE_START, SC3_WIDE_2D, SC3_WIDE_ZOOM, SC3_INTERFACE,\n"
                    "# SC3_TTF_FONTS, SC3_MODERN_START and SC3_MOVIE_PACK\n"
                    "# override it). deflicker: on (the PS2's anti-flicker filter, each line blurred over three as for a TV) or off (a\n"
                    "# sharper picture). mipmaps: on (stage textures sampled with the game's own mip levels) or off (level 0 only).\n"
                    "# pal_dialog, the European disc only: on (its PAL50 / PAL60 question at boot) or off (PAL60 without asking).\n"
                    "# thx_film: on (the THX film after the logos at start-up) or off (left out). wide_start: on (the game's 16:9\n"
                    "# setting until a save is loaded) or off (its 4:3). wide_2d: on (the 2D at its own proportions in 16:9) or off\n"
                    "# (stretched). wide_zoom: on (the fights' 3D zoomed 1.1 in 16:9) or off.\n"
                    "# interface: standard (the game as the options above have it) or modern (an alpha, still being tested: in 16:9\n"
                    "# the 2D at its own proportions whatever wide_2d says, placed for 16:9, and the port's retouches).\n"
                    "# ttf_fonts, with interface = modern only: on (the Modern fonts, an alpha) or off (the game's letters).\n"
                    "# modern_start: on (with a save, the memory card's screens hidden under a loading screen) or off (the game's own).\n"
                    "# movie_volume (SC3_MOVIE_VOLUME overrides it): the movies' sound, 0 to 100 (percent; 100 as the game has it).\n"
                    "# language, the European disc only: en, fr, de, es or it (at the next launch; none: English).\n"
                    "# quick_saves, R-AE only (SC3_QUICK_SAVES overrides it): on (the memory card's messages that only tell not shown,\n"
                    "# not waited on, silent) or off (the game's own).\n"
                    "# movie_pack: on (the HD movies of movie_pack/, when there are some) or off (the disc's).\n"
                    "# input_assist, the USA disc only (the Cheats tab writes it, SC3_INPUT_ASSIST overrides it): on (wider input\n"
                    "# windows for some of Mitsurugi's, Taki's and Siegfried's moves) or off (the game's own).\n"
                    "# buttons (SC3_BUTTONS overrides it): auto (the first controller's kind), playstation, xbox, switch or game (the\n"
                    "# game's own). buttons_filled: on (PlayStation's and Xbox's face buttons in colour, the symbol cut out) or off\n"
                    "# (dark, the symbol in colour).\n"
                    "\n[sc3]\n"
                 << "deflicker = " << (g_saved.deflicker ? "on" : "off") << "\n"
                 << "mipmaps = " << (g_saved.mipmaps ? "on" : "off") << "\n"
                 << "pal_dialog = " << (g_saved.palDialog ? "on" : "off") << "\n"
                 << "thx_film = " << (g_saved.thxFilm ? "on" : "off") << "\n"
                 << "wide_start = " << (g_saved.wideStart ? "on" : "off") << "\n"
                 << "wide_2d = " << (g_saved.wide2d ? "on" : "off") << "\n"
                 << "wide_zoom = " << (g_saved.wideZoom ? "on" : "off") << "\n"
                 << "interface = " << (g_saved.modernUi ? "modern" : "standard") << "\n"
                 << "ttf_fonts = " << (g_saved.ttfFonts ? "on" : "off") << "\n"
                 << "modern_start = " << (g_saved.modernStart ? "on" : "off") << "\n"
                 << "movie_volume = " << g_saved.movieVolume << "\n"
                 << "language = " << g_saved.language << "\n"
                 << "quick_saves = " << (g_saved.quickSaves ? "on" : "off") << "\n"
                 << "movie_pack = " << (g_saved.moviePack ? "on" : "off") << "\n"
                 << "input_assist = " << (g_saved.inputAssist ? "on" : "off") << "\n"
                 << "buttons = " << kButtonNames[g_saved.buttons] << "\n"
                 << "buttons_filled = " << (g_saved.buttonsFilled ? "on" : "off") << "\n";
            return static_cast<bool>(file);
        }

        std::string saveStatus()
        {
            const std::string path = configPath().string();
            return save() ? "saved to " + path : "could not write " + path;
        }

        void saved() { g_status = saveStatus(); }

        std::string atLaunch(std::string text, const char *variable, const char *value)
        {
            if (value)
                text += std::string(" (") + variable + "=" + value + " at launch)";
            return text;
        }

        std::string atLaunch(std::string text, const char *variable) { return atLaunch(std::move(text), variable, environment(variable)); }

        void option(const char *label, const char *variable, bool (*get)(), void (*set)(bool), bool Saved::*field, const char *text)
        {
            bool on = get();
            if (ui::toggleRow(label, atLaunch(text, variable).c_str(), &on))
            {
                set(on);
                g_saved.*field = on;
                saved();
            }
        }

        void draw()
        {
            ui::heading("Picture");
            option("Anti-flicker filter", kNoDeflicker, &options::deflicker, &options::setDeflicker, &Saved::deflicker,
                   "The PS2's blur of each line over three, made for a TV (applies at once). Off: a sharper picture.");
            option("Mip levels", kMipmaps, &options::mipmaps, &options::setMipmaps, &Saved::mipmaps,
                   "Stage textures sampled with the game's own smaller copies in the distance (applies at once). Off: level 0 only.");
            ui::heading("16:9");
            option("Start in 16:9", kWideStart, &options::wideStart, &options::setWideStart, &Saved::wideStart,
                   "The game's 16:9 setting from boot until a save is loaded, a save's own setting winning (applies at the next "
                   "boot). Off: the game starts in 4:3, as on a 4:3 console.");
            const bool modern = twoD::modernUi();
            {
                ImGui::BeginDisabled(modern);
                bool on = twoD::wide2d() > 0.0f;
                if (ui::toggleRow("2D at its own proportions",
                                  atLaunch("With the game's 16:9 setting, the menus, the HUD and the buttons drawn at their own shape "
                                           "instead of stretched (applies at once). The Modern interface always has it.",
                                           kWide2d)
                                      .c_str(),
                                  &on))
                {
                    twoD::setWide2d(on ? 1.0f : 0.0f);
                    g_saved.wide2d = on;
                    saved();
                }
                ImGui::EndDisabled();
                bool zoom = twoD::wideZoom() > 1.0f;
                if (ui::toggleRow("Fight zoom",
                                  atLaunch("With the game's 16:9 setting, the fights' 3D zoomed in a little (1.1), the fighters brought "
                                           "back towards the sides (applies at once).",
                                           kWideZoom)
                                      .c_str(),
                                  &zoom))
                {
                    twoD::setWideZoomOn(zoom);
                    g_saved.wideZoom = zoom;
                    saved();
                }
            }
            {
                const char *modes[] = {"Standard", "Modern (alpha)"};
                int mode = modern ? 1 : 0;
                if (ui::choiceRow("Interface",
                                  atLaunch("Standard: the game as before, with the options above. Modern: with the game's 16:9 setting, "
                                           "the menus, the HUD and the buttons at their own shape and placed for 16:9, and the port's "
                                           "other retouches (help bands, Chronicles, title screen) (applies at once). Modern is an "
                                           "alpha, still being tested: please do not report its bugs yet.",
                                           kInterface)
                                      .c_str(),
                                  &mode, modes, 2))
                {
                    twoD::setModernUi(mode == 1);
                    g_saved.modernUi = mode == 1;
                    saved();
                }
                ImGui::BeginDisabled(!modern || !kLatinDisc);
                option("Modern fonts (alpha)", kTtfFonts, &sc3::fonts::on, &sc3::fonts::setOn, &Saved::ttfFonts,
                       kLatinDisc ? "With the Modern interface: on the mode menu and its books, the menus' letters written with EB "
                                    "Garamond SemiBold and the help's (the help band, the descriptions) with BIZ UDPMincho Regular; "
                                    "on the title screen and in fights (names, PAUSE, the pause menu), EB Garamond SemiBold; a "
                                    "fight's timer and the big titles, Della Respira (applies at once). Off: the game's letters. An "
                                    "alpha, still being tested: please do not report its bugs yet."
                                  : "Latin fonts: not with the Korean disc.");
                ImGui::EndDisabled();
            }
            ui::heading("Controller");
            {
                const char *names[] = {"Auto (the controller plugged in)", "PlayStation", "Xbox", "Nintendo Switch", "The game's own"};
                int choice = static_cast<int>(buttons::choice());
                if (ui::choiceRow("Buttons on screen",
                                  atLaunch("The buttons the game shows, in HD (applies at once). Auto: the first controller's kind, "
                                           "PlayStation's when it is none of the three.",
                                           kButtons)
                                      .c_str(),
                                  &choice, names, 5))
                {
                    buttons::setChoice(static_cast<buttons::Choice>(choice));
                    g_saved.buttons = choice;
                    saved();
                }
                bool filledButtons = buttons::filled();
                if (ui::toggleRow("Coloured buttons",
                                  "PlayStation's and Xbox's face buttons filled with their colour, the symbol cut out of them. Off: dark "
                                  "buttons, the symbol in colour, as on the controllers.",
                                  &filledButtons))
                {
                    buttons::setFilled(filledButtons);
                    g_saved.buttonsFilled = filledButtons;
                    saved();
                }
            }
            ui::heading("Sound");
            {
                int volume = options::movieVolume();
                ui::beginRow("Movie volume",
                             atLaunch("The movies' sound (the intro, the endings, the Chronicles'), against the rest of the game's "
                                      "(applies at once). 100: as the game has it.",
                                      kMovieVolume, volumeAtLaunch())
                                 .c_str());
                ImGui::SetNextItemWidth(ui::rowWidth());
                if (ImGui::SliderInt("##slider", &volume, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp))
                {
                    options::setMovieVolume(volume);
                    g_saved.movieVolume = options::movieVolume();
                }
                if (ImGui::IsItemDeactivatedAfterEdit())
                    saved();
                ui::endRow(ImGui::IsItemFocused());
            }
            ui::heading("Boot");
            if (kEuropeanDisc)
            {
                const std::string chosen = options::language();
                const char *launch = environment(kLanguage);
                int current = 0;
                for (int i = 0; i < 5; ++i)
                    if (chosen == options::kLanguageCodes[i])
                        current = i;
                ImGui::BeginDisabled(launch != nullptr);
                if (ui::choiceRow("Language",
                                  atLaunch(launch ? "The game's language, set for this launch by SC3 Launcher's settings (Game language) "
                                                    "or the SC3_LANGUAGE variable."
                                                  : "The game's language, the disc's own (applies at the next launch).",
                                           kLanguage, launch)
                                      .c_str(),
                                  &current, kLanguageNames, 5))
                {
                    g_saved.language = options::kLanguageCodes[current];
                    options::setSavedLanguage(g_saved.language);
                    saved();
                }
                ImGui::EndDisabled();
            }
            if (kEuropeanDisc)
                option("PAL50 / PAL60 question", kPalDialog, &options::palDialog, &options::setPalDialog, &Saved::palDialog,
                       "The disc's question at boot, 50 or 60 Hz, made for a TV that could not show 60 (applies at the next "
                       "boot). Off: the game starts in PAL60 without asking.");
            option("THX film", kThxFilm, &options::thxFilm, &options::setThxFilm, &Saved::thxFilm,
                   "The THX Certified Game film after the logos at start-up (applies the next time it would play). Off: "
                   "the game goes on without it.");
            option("Modern start-up", kModernStart, &options::modernStart, &options::setModernStart, &Saved::modernStart,
                   "With a save on the card, its checks hidden under a loading screen, the logos skipped at a press (applies at "
                   "the next launch). Off: the game's own start-up.");
            if (kRae)
            {
                ui::heading("Memory card");
                option("Quick saves", kQuickSaves, &options::quickSaves, &options::setQuickSaves, &Saved::quickSaves,
                       "The memory card's messages that only tell (checking, loading, saving) not shown, their waits and sounds "
                       "left out, a \"Please wait\" box instead (applies at once). Its questions and errors as the game has them. "
                       "Off: the game's own.");
            }
            ui::heading("Movies");
            option("HD movies", kMoviePack, &options::moviePack, &options::setMoviePack, &Saved::moviePack,
                   "The upscaled movies of the movie_pack folder (next to the game or in the user folder), in place of the "
                   "disc's (from the next movie). Off: the disc's.");
            if (!g_status.empty())
                ImGui::TextDisabled("%s", g_status.c_str());
        }
    }

    void install()
    {
        load();
        if (!bozo::app::userDirectory().empty())
            sc3::fonts::setHistoryFile((bozo::app::userDirectory() / "fonts_seen.txt").string());
        if (!environment(kNoDeflicker))
            options::setDeflicker(g_saved.deflicker);
        if (!environment(kMipmaps))
            options::setMipmaps(g_saved.mipmaps);
        if (!environment(kPalDialog))
            options::setPalDialog(g_saved.palDialog);
        if (!environment(kWide2d))
            twoD::setWide2d(g_saved.wide2d ? 1.0f : 0.0f);
        if (!environment(kInterface))
            twoD::setModernUi(g_saved.modernUi);
        if (!kLatinDisc)
            sc3::fonts::setOn(false);
        else if (!environment(kTtfFonts))
            sc3::fonts::setOn(g_saved.ttfFonts);
        if (!environment(kWideZoom))
            twoD::setWideZoomOn(g_saved.wideZoom);
        if (!environment(kThxFilm))
            options::setThxFilm(g_saved.thxFilm);
        if (!environment(kWideStart))
            options::setWideStart(g_saved.wideStart);
        if (!environment(kModernStart))
            options::setModernStart(g_saved.modernStart);
        if (!volumeAtLaunch())
            options::setMovieVolume(g_saved.movieVolume);
        options::setSavedLanguage(g_saved.language);
        if (!environment(kQuickSaves))
            options::setQuickSaves(g_saved.quickSaves);
        if (!environment(kMoviePack))
            options::setMoviePack(g_saved.moviePack);
        if (!environment(kInputAssist))
            options::setInputAssist(g_saved.inputAssist);
        if (!environment(kButtons))
            buttons::setChoice(static_cast<buttons::Choice>(g_saved.buttons));
        buttons::setFilled(g_saved.buttonsFilled);
        bozo::app::ui::registerTab("Game", &draw);
    }

    std::string saveInputAssist(bool on)
    {
        g_saved.inputAssist = on;
        return saveStatus();
    }
}
