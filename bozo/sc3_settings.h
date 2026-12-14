// sc3's own settings (the window only): sc3.ini in the user folder, the environment over it, and the settings window's
// Game tab (F2). After setIdentity, before the game runs.
#pragma once

#include <string>

namespace sc3::settings
{
    void install();
    // The Cheats tab (sc3_cheats_tab.cpp): sc3::cheats' switches, never saved, and Input Assist, kept in sc3.ini.
    void installCheats();
    // Input Assist as the Cheats tab set it, written to sc3.ini with the Game tab's settings (the window's thread): what
    // to tell the player, "saved to <path>" or "could not write <path>".
    std::string saveInputAssist(bool on);
}
