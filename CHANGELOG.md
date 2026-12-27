# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions follow
[Semantic Versioning](https://semver.org/). A release's section is the release notes' "What's new" and the launcher's.

## [Unreleased]

### Fixed
- Above the game's frame rate, fighters and scenery now move between game frames. Previously the window
  could show 100 frames per second while repeating the same 60 poses.

## [0.9.1] - 2026-12-25

### Fixed
- Night Terror's lasers and Soul Wave are drawn. The attacks hit, but their beams and bursts were missing. Seen with the
  *Arcade Edition* / *Definitive Edition* mod, where he can be played (#151).

## [0.9.0] - 2026-12-23

### Added
- Holding **Select + R3** on the controller for a second opens or closes the settings window, where **Quit game** is.
  It is meant for Steam, which keeps the controller's middle button for itself. It can be turned off in the
  Controls tab (#145).

### Changed
- BozoEngine 0.7.99 (was 0.7.88). After a long frame, the sound catches up over the next few frames instead of
  skipping. With frames drawn between the game's own, the scenery stays in step while the camera turns.

### Fixed
- Character Creation in 4:3: eyebrows, painted beards, scars, tattoos and blush are back on the face instead of drawn
  faintly behind the menu (#144).
- Standard Character Color Edit: Zasalamel's second costume now takes the colours you choose (#146).
- Character Creation: Nobleman Moustache, Baron's Beard and Warrior's Beard are drawn again, and so are a few other
  items made only of fine hair strands. Run **Prepare the game** after updating (#144).

## [0.8.0] - 2026-12-20

### Added
- **PCSX2 texture packs** (#142). Run **Prepare the game** after updating, then point `texture_pack` in
  `video.ini` at the extracted `replacements` folder for your disc region. No conversion is needed.
  Matching files load under their original names, including lower mip levels with their own PCSX2 hashes.
  When an exact match is missing, compatible HD images can guide upscaling for alternate costume palettes
  and partially uploaded textures while preserving the original colours.
  DDS support now includes BC1, BC2, BC3 and incomplete mip chains.

### Fixed
- The 91st Museum illustration now fills its frame. **Prepare the game** rebuilds the affected textures (#141).
- Keyboard navigation in the F2 settings window no longer controls the game behind it (#140).

## [0.7.0] - 2026-12-18

### Added
- **Plugins** (#135). A `.dll` or `.so` in `game/plugins/` is loaded when the game starts and can read the game's
  memory, take over game functions, receive the text the game draws, and follow the settings window, the engine's
  keys and the pads, through a plain C interface. This lets mods such as Soulcalibur III Access, which reads the game
  aloud for blind players, work without patching the source. See `docs/PLUGINS.md`.
- Source files a mod adds can be listed in `release_files.local.txt` so updates keep them (#135).

### Changed
- `input.ini` is now written with the default bindings the first time the game starts without one, so you can edit
  your controls by hand without opening the Controls window first (#131).
- BozoEngine updated from 0.7.72 to 0.7.88. It brings the `input.ini` and Save states fixes and the hooks that let
  plugins follow the settings window, the engine's notices and the pads.

### Fixed
- Museum art gallery: full-screen pictures no longer keep showing the previous picture (#134).
- Settings window, Save states: a slot's Save and Load buttons no longer cover its label in a small window (#133).

## [0.6.0] - 2026-12-18

### Added
- **HD recoloured textures** (#120, RogerBytes). With a texture pack, textures the game recolours as it plays
  (Character Creation items, costumes, the Chronicle's armies) now get HD copies made from the pack's texture,
  keeping its shading and detail. They are built in the background, with at most 768 MB kept in memory.
- **Chronicle map cheats** (#122, RogerBytes). On R-AE builds, F2 → Cheats → Chronicle's map sets each side on
  its own: your units take no damage and your fortresses stay at full durability, while the enemy's units fall at
  the first blow and their fortresses are held at 1. Your side is the one holding the fewest fortresses when the
  map starts.
- **Debug tab rows for Soulcalibur III** (#128, #129, RogerBytes). Under F2 → Debug, the texture dump and the 2D
  draw notes can be switched on while the game runs. The texture dump writes each texture under the name a texture
  pack uses, so it is a starting point for making one. If its folder cannot be opened, the dump stays off and the
  tab says so.
- **Determinism test** (#124, RogerBytes). `scripts/sc3_determinism.py` records a match and replays it to check
  that the port reproduces it frame for frame.

### Changed
- Updated BozoEngine from 0.7.64 to 0.7.72 (#130). Ordinary draws take less GPU time, the sound queue is steadier
  and adapts to the audio device's clock drift, the D-pad and the arrow keys now reach every switch, choice and
  key in the settings window (#132), the Video tab gains a Texture pack memory setting, and the engine's Debug tab is new.
- Texture upscaling is turned off and greyed out while a texture pack is on (#123). Your saved setting returns
  when the pack is turned off. With a partial pack, set `PS2X_TEXTURE_UPSCALE=2x` or `4x` to upscale the textures
  it leaves out.
- Modern fonts are now a sub-option of the Modern interface and only appear while it is selected (#125).
- `sc3.exe` started on its own, without arguments, finds the boot ELF and disc image next to it, so it can be
  added to Steam or started from a shortcut (#91).
- The log records game timing changes next to the frame statistics, and the README explains how to tell slow
  rendering from slow game timing in a frame rate report (#112).

### Fixed
- Title screen and menus no longer look too bright from the glow effect (#126, RogerBytes).
- Scrolling through the mode menu with the HD movie pack no longer slows the game or makes the sound crackle as its
  preview movies start and stop (#121, RogerBytes).
- On Arch and CachyOS, a missing CMake now gets a clear error naming the package to install (#127).
- Loading a save state in a freshly started game now reconnects model memory before the first draw.

## [0.5.0] - 2026-12-14

### Added
- **Memory cards** (#111, RogerBytes). Press F2 to import saves from an 8 MB PCSX2 card image or a dump of a
  physical PS2 card. Confirming an import closes the game and backs up any saves it replaces. Restart to play
  with the imported saves. You can also export either card to a new or existing `.ps2` image.
- **HD controller prompts** (#96, RogerBytes). Under F2 → Game → Buttons on screen, pick PlayStation, Xbox or
  Nintendo Switch, or let Auto follow player one's controller. Original icons remain the default. The Coloured
  buttons option fills the PlayStation and Xbox face buttons.
- **Modern interface and fonts (alpha)** (#110, RogerBytes). Choose Modern under F2 → Game → Interface for
  widescreen menu and HUD layouts. Modern fonts are optional and unavailable on the Korean disc. Standard
  remains the default and keeps your existing 2D settings.
- **Input Assist** (#114, Kyle2077). On the US disc, F2 → Cheats can extend the timing windows for some of
  Mitsurugi's, Taki's and Siegfried's moves. It is off by default and only affects human players.

### Changed
- Updated BozoEngine from 0.7.58 to 0.7.64. This adds an unlimited frame rate option, reduces stutter at high
  render scales and improves full-screen presentation on Windows HDR desktops.

### Known limits
- The US build includes two Input Assist hooks that can slightly shift frame timing even when the option
  is off. For comparisons that require the old timing, build with `sc3_build.py --no-input-assist`.
- Modern is still in testing. Use Standard if you see layout problems.

## [0.4.2] - 2026-12-13

### Added
- *Soulcalibur III: Resurrected Arcade Edition* (R-AE) v0.2 and v0.3a, Zephix's fan mod of the European disc, from an
  image of it you provide: built with the European disc's tables plus the code the mod adds. Both v0.2 releases are
  accepted (#113), as is the disc that boots `SCES_533.13`. Its memory cards are in `resurrected-arcade-edition/` in
  the user folder, and RecompLauncher keeps them with the other saves.
- **HD movies** (#55): a full-screen movie or a menu's preview with a file in a `movie_pack` folder (next to the game's
  executable or in the user folder) is played from that file, its sound still the disc's. A file is
  `movie_pack/<index>_<key>.mp4`, H.264, with the disc movie's frame rate and length;
  `scripts/sc3_movies_extract.py <disc> <folder>` writes the disc's movies under those names for an upscaler to start
  from. A file that does not fit is left out, with a line in the log saying why, and the disc's pictures are shown. The
  Game tab (F2) has **HD movies** to turn it off (`movie_pack` in `sc3.ini`; `SC3_MOVIE_PACK=0` overrides it).
- Game tab (F2), European disc: **Language** (English, French, German, Spanish, Italian), kept in `sc3.ini` and applied
  at the next launch. A language picked in SC3 Launcher still decides, and the row then says so; with none picked there,
  the system's language is only the default. `SC3_LANGUAGE` still overrides it.
- Game tab (F2): **Movie volume**, 0 to 100 %, applied at once (`movie_volume` in `sc3.ini`; `SC3_MOVIE_VOLUME`
  overrides it).
- R-AE, Game tab (F2): **Quick saves**, off by default (`quick_saves` in `sc3.ini`; `SC3_QUICK_SAVES=1` overrides it):
  the memory card's messages that only tell (checking, loading, saving) are not waited on and make no sound, a
  "Please wait" box shown instead. Its questions and errors stay as the game has them.
- Cheats tab (F2): **Send back**, by side (`SC3_SEND_BACK=1`, `2` or `12`): that side cannot lose a round, its ring out
  counted as the opponent's and a hit it takes knocking the opponent out. With both sides on, the first side whose
  round would end wins it.
- Video tab (F2): **VSync**, on by default except in a Wayland session (BozoEngine 0.7.58).

### Changed
- BozoEngine 0.7.58 instead of 0.7.52: the settings window (F2) is redrawn for a controller (its sections on the left,
  the Controls split between the controller and the keyboard and mouse), and a Switch Pro controller's or a Joy-Con
  pair's buttons are named as Nintendo prints them. The Game and Cheats tabs are drawn as its rows: each setting's
  name and what it does on the left, its switch on the right, each cheat's sides on its own row.
- A fight's frames stay on schedule: it ran at 59 frames a second where the game asks 59.94, a picture shown twice one
  to four times a second. The start-up screens hidden under the loading screen no longer wait for their real time
  (about 6 s).
- Modern start-up: the intro film starts 1.5 s in the first time it plays, its opening black left out.
- European disc and R-AE: the screen position page (a CRT's setting) holds its values at 0 and its help line says it is
  off on a PC, since moving the picture only pushed it off the window.

### Fixed
- Moving quickly through the stage select left the stage's ambient sound at the wrong level in the fight and until
  the game was restarted: far too loud on the USA disc, all but silent on the European one. Each preview's fade-in
  started over from the level the previous one had reached, so the level grew or shrank with every move (#115).
- Films: their subtitles are drawn over the picture and no longer flicker (#69).
- Films: no zoom in and out as a film lights up from black (the opening film, the Chronicles of the Sword's); in 4:3 the
  whole picture with its bands; the Chronicles of the Sword's film no longer blinks black.
- The knock-out's shock wave, the rings that pull the picture out of shape about the last blow, is drawn.
- The sun's flare no longer comes and goes over far scenery (the sea's glitter, clouds).
- Textures that were missing in Character Creation's items and in pieces of the character select and the fights are
  drawn. The texture pack is rebuilt by the next **Prepare the game**.
- The announcer's "Perfect" played as a beep in some fights.
- A screen wipe showed thin stripes of the screen under it across its black.
- R-AE: Astaroth's 8th costume no longer crashes the character select.

## [0.4.1] - 2026-12-10

### Fixed
- The heat haze over Burning Gallery's fire was not drawn: the stage's distortion now warps the picture as on a PS2.

## [0.4.0] - 2026-12-09

### Added
- RecompLauncher: when it starts SC3 Launcher and the game is ready, the game starts at once and the launcher's window
  never shows; that launcher never checks for or installs updates, since RecompLauncher installs them.
  `recomplauncher.json` has `exit_codes`, so RecompLauncher explains a game that stopped on an error, missing game
  files or no OpenGL 3.3 in plain words, and a normal quit is not reported as a crash.
- Started from RecompLauncher's Big Picture mode, the game opens borderless full screen when it is set to windowed
  (the setting itself stays windowed), and the log says RecompLauncher started it (BozoEngine 0.7.52).
- The settings window (F2) has Quit game, which asks first, so a player on a controller can leave without the keyboard.
  The Controls tab names gamepad buttons as each player's pad labels them (A or Cross, LB or L1).

### Changed
- BozoEngine 0.7.52 instead of 0.1.0.

## [0.3.1] - 2026-12-09

### Fixed
- Tales of Souls: Soul Calibur shows in the cutscenes before the fight with Abyss, stuck in the floor where Zasalamel
  throws it, in the ground of Abyss's stage and in the hero's hand. Other story cutscenes' props kept in the same files
  are drawn too. The mesh pack is rebuilt by the next **Prepare the game**.
- Tales of Souls: Night Terror's lightning is drawn.
- Practice, Tutorial: the training menu comes after the trainer's "Welcome!", the lessons can be played.
- Tales of Souls: the wipe into the fight with Abyss keeps the scene's colours instead of washing it out grey.

## [0.3.0] - 2026-12-06

### Added
- RecompLauncher support: releases carry a `recomplauncher.json`. [RecompLauncher](https://recomplauncher.com) checks the
  disc against the USA, European and Korean serials, prepares the game with the release's own build, starts it, shows the
  video settings (display mode, frame rate, render scale, texture upscaling and its filter) and the Game tab's
  anti-flicker filter and mip levels on the game's page, and backs up the memory cards. A game set up there keeps its
  saves, settings and logs in its `recompdata` folder. `sc3_build.py` has `--progress-lines` (RecompLauncher's
  "progress" lines), preparing again without `--disc` uses the disc image the earlier preparation kept in the game folder
  (so an update can be built after the original image was deleted), and the game folder has the boot ELF a second time
  as `sc3_boot.elf`, the same for every region, which `recomplauncher.json` starts the game with.
- The settings window (F2) has a Game tab: the PS2's anti-flicker filter and the stage textures' mip levels, both on
  as before, can be turned off there, at once, without environment variables. They are kept in `sc3.ini` in the user
  folder; `SC3_NO_DEFLICKER=1` and `SC3_MIPMAPS=0` still override it (#54).
- Any button during the start-up logos (Namco's, the square logos, the screens after them) cuts them short and goes
  on to the intro film, with a "Loading..." line so that the player does not press again (#78).
- **Modern start-up** in the Game tab (F2, off by default, kept in `sc3.ini`; `SC3_MODERN_START=1` overrides it): with
  this game's save on the card, the start screens and the memory card's check run hidden and fast under a loading
  screen (a spinner and "Loading"), the Namco logo shows the spinner while the game loads, and a press once it is done
  goes straight to the intro film (#83).
- **Cheats** in a new Cheats tab of the settings window (F2), all off by default and never saved: the computer's
  fighters do nothing, and by side (1P, 2P) infinite health and one-hit KO. `SC3_NO_AI=1`, `SC3_INFINITE_HEALTH` and
  `SC3_ONE_HIT_KO` (`1`, `2` or `12`) turn them on at launch, `sc3-headless` included; `reference/cheats/perfect.sh`
  wins a round by Perfect headless on any disc.
- The game's own 16:9 setting is played in 16:9: the window stretches the picture to 16:9 while it is on, the start-up
  screens take the setting last seen with this game's save on the card, and the character select, the versus screen,
  the Chronicles dialogue and the sun's flare are laid out for the wider screen (#51). The Game tab (F2, kept in `sc3.ini`) has **2D at
  its own proportions**, the menus, the fight's bars and the help lines drawn at their 4:3 shape instead of stretched,
  and **Fight zoom**, the fights' 3D framed a little closer (1.1); `SC3_WIDE_2D` and `SC3_WIDE_ZOOM` override them.
  Nothing changes in 4:3.
- `SC3_TEXTURE_DUMP=<folder>` writes the game's textures as PNGs named as the `texture_pack` folder wants them, to
  start a texture pack from your own disc; with `SC3_TEXTURE_EXPORT=1`, every texture of the packs at start (#50).
- `SC3_TEXTURE_CACHE_GB=<n>` keeps up to n GB of decoded texture replacements in memory instead of 512 MB, so a large HD
  texture pack is not read and decoded again over and over (#62).

### Changed
- The game starts in its own 16:9 setting, as on a console set to 16:9, until a save is loaded, whose setting wins
  (#80). The Game tab's **Start in 16:9** (F2, kept in `sc3.ini` as `wide_start`) or `SC3_WIDE_START=0` starts it in
  4:3 again.
- The European disc starts in PAL60 without asking for PAL50 or PAL60 at every boot (#53). The question comes back
  with the Game tab's **PAL50 / PAL60 question** (F2, kept in `sc3.ini`) or `SC3_PAL_DIALOG=1`, to play in PAL50.
- The THX Certified Game film after the logos at start-up is left out (#79). It comes back with the Game tab's
  **THX film** (F2, kept in `sc3.ini` as `thx_film`) or `SC3_THX_FILM=1`.

### Fixed
- Invisible characters: some fighters' bodies were missing from the mesh pack (#58), and some costumes (Talim, Amy,
  Lizardman, Inferno, Character Creation fighters) were drawn untextured (#59), at the character select, in fights and in
  Character Creation.
- The music and the sound effects no longer run too fast, jump or crackle while the game reads the disc: disc reads take
  no drive time in real time, and the audio queue drops nothing (#60). Moving the cursor in the mode menu no longer
  makes the sound crackle (#74).
- Scenes that wait on the frame clock run at their real speed (a Tales of Souls ending ran twice too fast) (#61).
- The fades between two scenes (the VS screen into the arena, a fighter's intro) show the scene before them whole,
  instead of a blurred quarter of it smeared over the screen (#63).
- The gallery is no longer black on entering it (#68), and its pictures show instead of blank pages (#70).
- The full-screen films (the intro and the logos) show one stable picture: no more jumping or blinking letterbox, and in
  16:9 the letterbox bands are cut away (#45, #67).
- Fighters' see-through parts (hair, feathers) stay with the fighter on the colours page instead of floating behind
  the panels (#71), and the weapon effects' panel at the character select sits top left again (#66).
- The Egyptian arena's horizon no longer flickers with stripes where the sky meets the sea (#72), and the underground
  temple at night lights its floor in pools of light as on the PS2 (#81).
- The Perfect no longer plays a strident beep instead of its announcer's clip (#82).
- An uncaught C++ exception or an abort writes a crash report to `crashes/` like any other crash (#64).
- After a BozoEngine version bump, the build no longer keeps objects compiled against the previous engine's headers
  (#48).
- After an update, the game could still be the previous version's: SC3 Launcher's Play started the game built before the
  update until you pressed Rebuild now, so the update's fixes were missing. Play now builds the game again first
  (only what changed), and the release's `recomplauncher.json` waits for a file named after the version, so
  RecompLauncher counts an updated game as not built yet.
- An update unzipped over a game prepared after its release no longer leaves the new code out of the next **Prepare
  the game** (#47). The zip dates its files at the release's commit, before that build, so the compiler took the
  changed files for older than the game's and skipped them. Preparing now gives the current time to every file of the code,
  `source\BozoEngine` and the kit's libraries that changed since the last preparation, and gives the others their
  time back (`source_times.json` in the work folder). The first preparation after an update from 0.2.0 or earlier
  builds everything again, once.

## [0.2.0] - 2026-11-30

### Changed
- BozoEngine is no longer a git submodule: `cmake/bozo_engine.json` pins one of its releases (0.1.0, the same code as
  before), and configuring fetches it into `BozoEngine/`. A clone needs no `--recurse-submodules`; a checkout that has
  the old submodule's `BozoEngine/` must move it away once. `source\BozoEngine` in the download is unchanged.

### Added
- The *Arcade Edition* fan mod v1.20 (also released as *Definitive Edition*), from an image of it you provide: built by
  `sc3_build.py`, the launcher and CMake (`SC3_REGION=AE` from its `SLUS_212.16`'s SHA-1) with the USA disc's recomp
  inputs, as the mod moves no code. Its memory cards are in `arcade-edition/` in the user folder and its save states
  tagged `SLUS-21216-AE`, apart from the USA disc's.
- The Korean disc, SCKA-20059 (v1.00): built from it as from the USA and European discs, by `sc3_build.py`, the
  launcher and CMake (`SC3_REGION=KOR` from the ELF's SHA-1). It runs at 60 frames a second with its Korean menus and
  text; its saves are its own (`BKSCKA-20059SC3`).
- `recomp/kor/`: the Korean executable's address map, symbol map and patches; `bozo/port/sc3_addresses.txt` has a column
  for it, and a row's `reviewed=<column>` names the releases read by hand.

### Fixed
- Kunpaetku Shrine Ruin: no more dark vertical lines every 64 pixels over the water when the game is drawn larger
  than the PS2's picture (#28).
- Custom Character Creation: dialogs and lists no longer show the menus under them through (the memory card dialog
  over the CHARACTERS list, the "All" list over the edit list), and the character stands in the arch instead of the
  middle of the screen (#26). The character select's weapon preview sits above its panel again (#27).
- Custom Character Creation: a male character's face list shows the male portraits (blue), not the female ones
  (red) for 03, 04 and 06 (#34). The 2D pack is rebuilt by the next **Prepare the game**.
- Custom characters' eyes have their iris and the colour picked in Custom Character Creation instead of a flat smear,
  in the editor, before fights and in battle (#33). The "All" list's Monk vest is one
  colour again instead of taking its sash's on the chest.
- **Prepare the game** no longer stops at "Preparing the recompiler" with `build.ninja still dirty after 100 tries` when
  the download was unzipped behind UTC soon after its release: the build sets files dated in the future to now.
- Full-screen movies (the Namco intro, the opening) were black: they are now drawn in the frame where the game draws
  them, in its 16:9 band on a 4:3 screen, and the display copy is drawn only on the frames the game builds it for.

## [0.1.1] - 2026-11-25

### Added
- A Linux download, `SoulCaliburIII_Recomp-<version>-linux.tar.gz`: the launcher for Linux (`sc3-launcher`), the code and
  the SDL3 and Dear ImGui sources. It builds the game with your system's compiler, Python and FFmpeg; **Prepare the
  game** names the packages to install for your distribution when one is missing, and the Update button installs the
  next Linux release.

## [0.1.0] - 2026-11-25

### Changed
- **BozoEngine is now the only recompiler and runtime.** The PS2Recomp submodule, its build, the runtime overrides,
  the VU1 tests and the scripts that built, ran or mapped it are removed; that build stays in main's history
  (`da8a761`). The game has no GS, VIF, VU, DMAC, IOP or SPU2 model and no interpreter.
- The user folder is the same (`SoulCaliburIII_Recomp`, `soulcalibur3_recomp` on Linux), with the same `mc0`/`mc1`
  card folders.

### Added
- Save states: F5 saves, F7 loads, F6 / Shift+F6 pick one of ten slots, also in the settings window (F2); kept in the
  user folder's `states/`. `--save-state` and `--load-state` for scripted runs. A save waits while a movie plays.
- The European disc, SCES-53312 (v2.00): built from it as from the USA disc, by `sc3_build.py`, the launcher and CMake
  (`SC3_REGION` from the ELF's SHA-1). Its PAL50 and PAL60 modes run at 50 and 60 frames a second, and its five
  languages are chosen in the launcher's settings or with `SC3_LANGUAGE`.
- `scripts/sc3_region_map.py`: where an address of the USA executable lives in the European one, and the PAL recomp
  inputs made with it (`recomp/pal/`).
- Texture upscaling, off by default: the game's textures drawn from 2x or 4x copies (edge-directed or smooth filter),
  in the launcher's settings, the Video tab (F2) and `video.ini`.
- The game on BozoEngine: the whole executable recompiled (16,656 functions), every library answered natively, the
  sound modules (CRI_ADXI, NUSOUND, SDRDRV) translated from the disc at build time, libsd and the mixer native.
- The frame in C++: the kick, the ordering table, the packet API and the frame clock. The game's code touches no device
  register on any checked route (`[sc3:acknowledged]` 0).
- Menus, 2D and fights drawn natively from the game's own variables: meshes and textures from packs converted from
  your disc, the stage materials' own mip levels, glow, shadow volumes, the sun flare's depth probe and the display
  copy. All nine modes run with no mesh part lost.
- Movies decoded with FFmpeg from your disc image, on the game's own clock: full-screen movies at 29.95-29.98 pictures
  a second with their soundtracks, and the menu preview loops.
- Windows: `SC3 Launcher.exe` and the build kit. The launcher checks your disc image (USA or European), builds the game
  from it on your PC with the kit (no MSYS2, Python or network needed) and starts it.
- `scripts/sc3_build.py`: the same build from the command line, on Windows or Linux.
- `scripts/make_release.py`, `scripts/apply_update.py` and the CI and release workflows.

### Fixed
- Hair is drawn with its fine see-through strands instead of the flat, opaque shell under them, on every character
  (#15): the strand parts the game skins on VU0 were never drawn. The `LOST` mesh counter now also counts the parts
  left to the game's routine table, which it missed before.
- Fights cost the game's thread less: a Tales of Souls fight (Valentine Mansion) about 5.2 ms a frame instead of
  10.4 on a Ryzen 7 7800X3D (VU0 arithmetic inlined, each mesh part's header decoded once, its buffers kept), which
  should let a slower CPU hold 60 frames a second there (#15).
- On Windows the frame pacer sleeps on a waitable timer: under some Wine builds (Proton Experimental with fsync) its
  sleeps overslept by up to 13 ms and the menus ran at 55 frames a second (#15).
- Saving to the memory card no longer hangs after the icon is written, and neither does formatting a card (#6).
- The draw counters printed every 250 frames are off by default (`SC3_STATS=1` turns them on); writing them to a slow
  console could hold up a frame.

### Known limits
- Not yet played by a human on this build; sound not checked on a real device; Windows not run on a real GPU or with
  a gamepad.
- Fight stills compare at 20.4-27.7 dB with the PS2Recomp build's (its own run-to-run floor 22.6-35.5 dB).
- Ten rarely used vertex program entries are not written (none was reached in any recorded run); a part needing one
  is not drawn.
- A fault at 0x117808 was seen in 4 of 15 runs early in the migration and not since.
- The European disc was played on Linux only, in English, French and German; Spanish, Italian and the Chronicles of
  the Sword mode are not checked yet.
- A save state loaded in a new process can differ slightly from the run that saved it (USA disc).
