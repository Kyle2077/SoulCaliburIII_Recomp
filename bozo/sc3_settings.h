// sc3's own settings (the window only): sc3.ini in the user folder, the environment over it, and the settings window's
// Game tab (F2). After setIdentity, before the game runs.
#pragma once

namespace sc3::settings
{
    void install();
    // The Cheats tab (sc3_cheats_tab.cpp): Input Assist is saved separately from the session-only battle cheats.
    void installCheats();
}
