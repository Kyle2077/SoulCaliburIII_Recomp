// The options the player sets: the PS2's anti-flicker filter on the display copy and the stage materials' mip levels, both
// on as the console draws them, the European disc's PAL50 / PAL60 question at boot, off (PAL60), and the THX film at
// start-up, off, the game's 16:9 setting before a save is loaded, on, the start-up loading screen, off, and the movies'
// sound volume, 100 %. Read on the game's thread, set from the settings window's.
#include "sc3_port.h"
#include "sc3_input_assist.h"
#include "sc3_language.h"
#include "sc3_volume.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <mutex>
#include <string>

namespace sc3::options
{
    namespace
    {
        std::atomic<bool> g_deflicker = []
        {
            const char *setting = std::getenv("SC3_NO_DEFLICKER");
            return !(setting && *setting != '\0' && *setting != '0');
        }();
        std::atomic<bool> g_mipmaps = []
        {
            const char *setting = std::getenv("SC3_MIPMAPS");
            return !(setting && *setting == '0');
        }();
        std::atomic<bool> g_palDialog = []
        {
            const char *setting = std::getenv("SC3_PAL_DIALOG");
            return setting && *setting != '\0' && *setting != '0';
        }();
        std::atomic<bool> g_thxFilm = []
        {
            const char *setting = std::getenv("SC3_THX_FILM");
            return setting && *setting != '\0' && *setting != '0';
        }();
        std::atomic<bool> g_wideStart = []
        {
            const char *setting = std::getenv("SC3_WIDE_START");
            return !(setting && *setting == '0');
        }();
        std::atomic<bool> g_modernStart = []
        {
            const char *setting = std::getenv("SC3_MODERN_START");
            return setting && *setting != '\0' && *setting != '0';
        }();
        std::atomic<int> g_movieVolume = []
        {
            int percent = 100;
            parseVolume(std::getenv("SC3_MOVIE_VOLUME"), percent);
            return percent;
        }();
        std::atomic<bool> g_quickSaves = []
        {
            const char *setting = std::getenv("SC3_QUICK_SAVES");
            return setting && *setting != '\0' && *setting != '0';
        }();
    }

    namespace
    {
        std::atomic<bool> g_moviePack = []
        {
            const char *setting = std::getenv("SC3_MOVIE_PACK");
            return !(setting && *setting == '0');
        }();
    }

    bool moviePack() { return g_moviePack.load(std::memory_order_relaxed); }
    void setMoviePack(bool on) { g_moviePack.store(on, std::memory_order_relaxed); }
    bool deflicker() { return g_deflicker.load(std::memory_order_relaxed); }
    void setDeflicker(bool on) { g_deflicker.store(on, std::memory_order_relaxed); }
    bool mipmaps() { return g_mipmaps.load(std::memory_order_relaxed); }
    void setMipmaps(bool on) { g_mipmaps.store(on, std::memory_order_relaxed); }
    bool palDialog() { return g_palDialog.load(std::memory_order_relaxed); }
    void setPalDialog(bool on) { g_palDialog.store(on, std::memory_order_relaxed); }
    bool thxFilm() { return g_thxFilm.load(std::memory_order_relaxed); }
    void setThxFilm(bool on) { g_thxFilm.store(on, std::memory_order_relaxed); }
    bool wideStart() { return g_wideStart.load(std::memory_order_relaxed); }
    void setWideStart(bool on) { g_wideStart.store(on, std::memory_order_relaxed); }
    bool modernStart() { return g_modernStart.load(std::memory_order_relaxed); }
    void setModernStart(bool on) { g_modernStart.store(on, std::memory_order_relaxed); }
    int movieVolume() { return g_movieVolume.load(std::memory_order_relaxed); }
    void setMovieVolume(int percent) { g_movieVolume.store(std::clamp(percent, 0, 100), std::memory_order_relaxed); }

    namespace
    {
        std::mutex g_languageMutex;
        std::string chosen(const std::string &saved)
        {
            return chosenLanguage(std::getenv("SC3_LANGUAGE"), saved, std::getenv("SC3_LANGUAGE_DEFAULT"), kEuropeanDisc);
        }
        std::string g_language = chosen({});
    }

    std::string language()
    {
        std::lock_guard<std::mutex> lock(g_languageMutex);
        return g_language;
    }
    void setSavedLanguage(const std::string &code)
    {
        std::lock_guard<std::mutex> lock(g_languageMutex);
        g_language = chosen(code);
    }
    bool quickSaves() { return g_quickSaves.load(std::memory_order_relaxed); }
    void setQuickSaves(bool on) { g_quickSaves.store(on, std::memory_order_relaxed); }

    namespace
    {
        const bool g_inputAssistAtLaunch = []
        {
            const char *setting = std::getenv("SC3_INPUT_ASSIST");
            const bool on = setting && *setting != '\0' && *setting != '0';
            assist::enabled.store(on, std::memory_order_relaxed);
            return on;
        }();
    }

    bool inputAssist() { return assist::enabled.load(std::memory_order_relaxed); }
    void setInputAssist(bool on)
    {
        if (on == inputAssist())
            return;
        assist::generation.fetch_add(1, std::memory_order_relaxed);
        assist::enabled.store(on, std::memory_order_relaxed);
    }
}
