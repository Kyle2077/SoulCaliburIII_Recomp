<img src="docs/branding/sc3_banner.png" alt="Soulcalibur III, native PC port by The Bozos" width="100%">

<div align="center">

# SoulCaliburIII_Recomp

**A native Linux and Windows port of *Soulcalibur III* (NTSC-U `SLUS-21216`, PAL `SCES-53312`, Korea `SCKA-20059`, and the *Arcade Edition* fan mod v1.20), made by statically recompiling the game's PlayStation 2 code to C++ on BozoEngine.**<br>
The game's own MIPS R5900 code runs as a PC program. Its 2D, meshes, textures, effects, sound and movies go through
native PC services. There is no GS, VIF, VU, DMAC, IOP or SPU2 model in the build, and no interpreter.

![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-1b8cff)
![Compiler](https://img.shields.io/badge/compiler-GCC-1b8cff)
![Based on](https://img.shields.io/badge/based%20on-BozoEngine-17a35b)
![Status](https://img.shields.io/badge/status-in%20testing-e8a33c)

<img src="docs/screenshots/title_screen.jpg" width="70%" alt="Soulcalibur III's title screen">

<sub>Captured from the earlier PS2Recomp build of the port.</sub>

</div>

> [!IMPORTANT]
> No game files are included: no ELF, IRX modules, AFS archives, or code generated from them.
> You need **your own copy** of the North American release, PS2 ID **`SLUS-21216`**, of the European one, **`SCES-53312`**
> ("Europe, Australia", v2.00, English, French, German, Spanish, Italian), or of the Korean one, **`SCKA-20059`**
> (v1.00, Korean). The port is built against those discs' executables:
>
> | File | SHA-1 |
> |---|---|
> | `SLUS_212.16` | `9bbb67a70137052931bc245855eedeee6bbe5b49` |
> | `SCES_533.12` | `8c79c1db3395e72ada118860433de6638ccf9401` |
> | `SCKA_200.59` | `b9f3958b154d468105d3351e62057634645cec2a` |
> | `SLUS_212.16` (Arcade Edition v1.20) | `0c7e6998157f697f47a5d239869f21d80ee01663` |
> | `SCES_533.12` (Resurrected Arcade Edition v0.2) | `7a28609667a1b027cc5fb65416d3da12bde9fe4a` or `c3d6302bc2b6a4ebc641a03c02e51bfee9f5d29d` |
> | `SCES_533.12` (Resurrected Arcade Edition v0.3a) | `599c029b6951abb32f8e80396cd9a046c4e94613` |
>
> The fan mod *Soulcalibur III: Arcade Edition* (also released as *Definitive Edition*) v1.20, by TopazTK and maintained
> by Zephyx, builds too, from an image of it you provide: the port carries nothing of the mod. Its saves are kept apart
> from the USA disc's (`arcade-edition/` in the user folder).
>
> *Soulcalibur III: Resurrected Arcade Edition* (R-AE) v0.2 and v0.3a PAL, by Zephix, build too: their `SCES_533.12`
> keeps the European disc's layout (bytes changed in place, no function moved), so they are built with the European
> disc's tables; v0.3a adds code of its own at 0x654000, recompiled with the rest. Their saves are kept apart
> (`resurrected-arcade-edition/` in the user folder).

## Status

**In testing on BozoEngine, not released yet.** Every check below was made with scripted input; no human play session
has been run on the BozoEngine build yet. The earlier PS2Recomp build (main up to `da8a761`) was played by a human
and through every mode; its history is in [RECOMP_NOTES.md](RECOMP_NOTES.md#the-ps2recomp-build).

What has been run, on Linux unless said:

| | Result |
|---|---|
| Boot: logos, opening movie, title, attract | 7200 frames with movies in a window: no fault, exit 0 |
| The regression route: title, Mode Select, Single Player, Practice, Free Training, 60 s of attacks, pause | 11700 frames headless and in a window: no fault, 0 mesh parts lost |
| Every mode entered from Mode Select: Tales of Souls, Chronicles of the Sword, World Competition, Soul Arena, Museum, Character Creation, Versus, Shop, Options | 7000 frames each: no fault, 0 mesh parts lost, 0 2D pages dropped |
| Full-screen movies (CRI Sofdec) | The boot's MOVIE.AFS file 4: 1051 pictures in 35.10 s (29.95/s), then file 0 at 29.98/s; menu preview loops play |
| Music, voices and effects (CRI ADX through the game's own sound modules) | Route against the PS2Recomp build, per 10 s window: level median 0.64 dB, max 4.21 dB apart; spectrum cosine min 0.885, median 0.984 |
| Device registers touched by the game's code (`[sc3:acknowledged]`) | 0 on the route, the boot and the nine modes |
| Frame rate in a window, development PC (Ryzen 7 7800X3D) | 59.5 to 60.0 game frames a second, held by the frame pacer |
| Windows 11 (VM, 4 cores, Mesa llvmpipe, no GPU) | Built natively with the kit and cross-built from Linux; route, boot and stills agree with Linux (headless game state equal on every frame); 53-56 frames/s in menus, 28-51 in fights on the software renderer |
| The European disc (SCES-53312) | In a window: the PAL50 / PAL60 choice, 50 and 60 game frames a second; logos, the opening movie, title, Mode Select; a Tales of Souls fight to Game Over and its save (PAL60); Practice, Free Training and attacks, booted with that card in (PAL50; the load itself not watched); French and German menus. 0 device registers touched |
| The Korean disc (SCKA-20059) | In a window at 60 game frames a second: logos, the opening movie (1051 pictures at 30.00/s), title, Mode Select and the menus in Korean; a Tales of Souls story, its fight to Game Over and its save; booted again with that card, the save loaded and the route (Practice, Free Training, attacks, pause). 0 device registers touched |
| The Arcade Edition fan mod v1.20 | The route, 11700 frames headless: no fault, 0 mesh parts lost, 0 2D pages dropped (the USA disc's one lost icon draw), 0 device registers touched; in a window, its character select (an extra roster slot the USA disc does not have) and Free Training. Its own moves and characters have not been checked one by one |
| Memory cards | Imported a US save from a [PCSX2 card](#transfer-saves-with-pcsx2), exported it and imported it on the second card. Verified both backups and loaded the transferred save in a fresh process |

How each layer of the game is answered:

| Layer | |
|---|:---:|
| The whole EE executable recompiled by `bozo-recomp` (16,656 functions, 578 jump tables, 0 untranslated) | ✅ |
| Libraries (kernel, libpad, libmc, libcdvd, libgraph, SIF) answered natively by BozoEngine | ✅ |
| Sound modules CRI_ADXI, NUSOUND, SDRDRV translated from your disc at build time; libsd and the mixer native | ✅ |
| The frame's kick, ordering table and packet API in C++: no DMA chain, GIF or VIF packet is built for a device or read | ✅ |
| 2D (menus, text, the fight HUD) built in C++ from the game's variables, textured from a 2D pack of your disc | ✅ |
| Meshes and textures from packs converted from your disc, drawn at the game's own hooks; skinning in C++ | ✅ |
| Glow, heat haze, shadow volumes, the sun flare's depth probe, the display copy, mip levels: native passes | ✅ |
| Movies decoded with FFmpeg from your disc image, pictures on the renderer, soundtracks in the mixer | ✅ |
| Frame timing from the EE clock (no timer registers); frames paced by the PC's clock | ✅ |
| Windows and Linux builds, the build kit and the launcher | ✅ |
| A human play session, a real sound device, a real GPU on Windows | ⏳ |
| 16:9 widescreen (a loaded save can restore 4:3) | ✅ |

✅ works · ⏳ not checked or not done

### Known limits

- **Pictures against the PS2Recomp build.** Eleven fight stills at fixed frames compare at 20.42 to 27.71 dB PSNR
  against main's, where main against itself (animation timing) gives 22.63 to 35.54 dB. The remaining contributors
  found: animation phase, the water's scroll phase, sub-pixel edges, texture aliasing.
- **Frame-read sprites** (2D drawn from the frame so far or the glow's half picture) are drawn natively; none were
  found in three GS dumps. A CT24 read of the frame so far takes its alpha from the game's TEXA as PCSX2 savestates hold
  it (TA0 0), checked against a recording of the wipe before Abyss in Tales of Souls. The snapshot at 0x2C40 still
  takes the vertex's alpha, unchecked.
- **Mesh routines.** Two routines of the game's vertex programs (B:0xD8, A:0x1268) are written from their microcode
  but not yet run on a model part. Nine entries (A:0xDA8, A:0x2098, A:0x2140, A:0x2330, B:0x10F0, B:0x21E0, B:0x2290,
  B:0x24F8, B:0x2740) are not written: none was reached in 302 million program calls recorded over every
  mode. A part that needs one is counted in the log (`[sc3:mesh] ... routine`) and not drawn.
- **Sound device.** Every test run used SDL's dummy audio driver; sound was measured from the mixer's output (`--wav`).
  Playback on a real device has not been checked.
- **A fault at 0x117808** (`unhandled device read at 0xfffffffc`, frame 2680 of the route) was seen in 4 of 15 runs
  early in the migration and in none of the more than 100 runs logged since. Not explained; a run that meets it prints
  `[sc3:frame] 0x1177E0 file ... has no entries`.
- **Timing on the EE clock.** The pause menu can show a fading "HIGH" label that main has already hidden (the game
  pauses one step earlier); the silence between the boot's two movie files is 4.6 s here against 4.7-5.0 s on main.
- **`mwPlyPause`** does not freeze a movie's picture.
- **Windows**: not run on a real GPU or with a gamepad; on llvmpipe the fight is below 60 frames a second.

## For players

You build the game yourself, on your PC, from **your own disc**: nothing of the game is in the download. The
[releases](https://github.com/TheBozos/SoulCaliburIII_Recomp/releases/latest) have a Windows zip and a Linux archive.

**Windows.** `SoulCaliburIII_Recomp-<version>.zip` holds `SC3 Launcher.exe`, our code with BozoEngine's, and the
build kit (compiler, CMake, Ninja, a static FFmpeg, Python). Unzip it outside `Program Files` with about 15 GB free,
start the launcher, pick your USA, European or Korean disc image or the Arcade Edition mod's (`.iso`, or `.bin` with its `.cue`), click **Prepare the game**
(about 20 minutes on 4 cores, most of it the packs), then **Play**. With the European disc, the launcher's settings
choose the game's language (Windows' by default). Requires Windows 10 1903 or newer, a 64-bit CPU and
OpenGL 3.3.

**Linux.** `SoulCaliburIII_Recomp-<version>-linux.tar.gz` holds `sc3-launcher`, the same code and the SDL3 and Dear
ImGui sources; the compiler, Python and FFmpeg are your system's. The build needs GCC, CMake 3.21+, Ninja, pkg-config,
Python 3 and the development files of FFmpeg (`libavcodec`, `libavformat`, `libavutil`, `libswresample`, `libswscale`),
X11 (with its extensions) or Wayland, OpenGL and PipeWire, PulseAudio or ALSA; **Prepare the game** names the packages
to install for Debian, Ubuntu, Fedora, Arch and openSUSE when one is missing. Extract it anywhere with about 15 GB free
and run `SoulCaliburIII_Recomp/sc3-launcher`; the disc picker uses your desktop's file dialog (xdg-desktop-portal) or
zenity. From a clone instead:

```bash
git clone https://github.com/TheBozos/SoulCaliburIII_Recomp.git
cd SoulCaliburIII_Recomp
python3 scripts/sc3_build.py --disc "/path/to/Soulcalibur III (USA).iso" --out ~/sc3-build
~/sc3-build/SC3/play_sc3.sh
```

`sc3_build.py` checks the disc (the boot ELF's SHA-1: `SLUS_212.16`, `SCES_533.12` or `SCKA_200.59`; the Arcade Edition mod's `SLUS_212.16` has its own), extracts what the build reads (the
ELF, `ROOT.OLK`, three sound modules), builds BozoEngine's recompiler, generates the code, converts the packs, compiles
`sc3` and stages a game folder: `sc3`, the ELF, `sc3_symbols.txt`, `packs/`, `disc.iso` (a hard link to your image when it can) and
`play_sc3.sh` (`Play SC3.cmd` on Windows). Each step is skipped when its inputs did not change; `--check` only checks a
disc. On 8 threads (Ryzen 7 7800X3D) a build from nothing took 649 s, 550 of them the packs; the work folder takes
8.9 GB.

**Direct launch and Steam.** After the first build, open `sc3.exe` on Windows or `sc3` on Linux. You can also add
that executable to Steam as a non-Steam game. Keep the boot ELF, `disc.iso` and `packs/` beside it. The game finds
them even when Steam starts it from another working directory. An explicit `--elf` or `--iso` selects a different file.

**RecompLauncher.** Releases carry a [`recomplauncher.json`](recomplauncher.json), so
[RecompLauncher](https://recomplauncher.com) can install SoulCaliburIII_Recomp, check your disc, prepare the game with the
same build (its setup step), show the video settings (display mode, frame rate, render scale, texture upscaling) and the
anti-flicker filter and mip levels on the game's page, and back up the memory cards. A game set up there keeps its saves,
settings and logs in its own `recompdata` folder, not in `%APPDATA%\SoulCaliburIII_Recomp`: copy `mc0` and `mc1` (`arcade-edition/mc0` and
`mc1` for the Arcade Edition) across to bring saves from the launcher. The European disc's language is the Game tab's "Language" there (F2, kept in `sc3.ini`, English at first). Started from
RecompLauncher, SC3 Launcher starts a ready game straight away and leaves updates to RecompLauncher.

| Key | |
|---|---|
| F2 | Settings: controls, video, the game's picture options, cheats, save states, memory cards |
| F3 | Frame rate overlay |
| F5 | Save state in the current slot |
| F6, Shift+F6 | Next, previous slot (0-9) |
| F7 | Load state from the current slot |
| F11, Alt+Enter | Full screen |

A controller is used when one is connected, otherwise the keyboard; both are rebound in the settings window and kept
in `input.ini`.

**Settings and quitting with a controller.** The middle button (PS, Xbox, Home) opens the settings window, and **Quit
game** is at the bottom of its list. Steam keeps that button for its own menu, in Big Picture and on the Steam Deck
too. Holding **Select + R3** (Back / View and a press of the right stick) for a second opens and closes the window
as well. To turn that off, use **F2 → Controls → Hold Select + R3 for the settings**, or `hold_settings = false`
under `[window]` in `input.ini`.

**Controller prompts** use the game's original icons by default. Under **F2 → Game → Buttons on screen**,
choose PlayStation, Xbox or Nintendo Switch for HD icons. Auto follows player one's assigned controller and
falls back to PlayStation if its type is unknown. **Coloured buttons** fills the PlayStation and Xbox face
buttons with their colours. These settings only change the artwork. They are saved in `sc3.ini` as `buttons`
and `buttons_filled`.

Any button during the start-up logos cuts them short: the game goes on to the intro film, with a "Loading..." line
(in French with the console's French) while it finishes loading.

**Texture upscaling** (off by default, so the game looks as on the PS2): the game's textures drawn from copies made
2x or 4x as large, with an edge-directed filter (sharp outlines and text, smooth diagonals) or a smooth one. Set in
the launcher's settings or the Video tab (F2), kept in `video.ini` (`texture_upscale`, `texture_filter`). It is not the
render scale: that one sets the 3D's resolution, upscaling the detail of the textures drawn in it. Movie pictures and
frame effects are never upscaled. The copies are made in the background (a texture shows as it is for a moment the
first time it appears) and take GPU memory: on the route about 53 MB of textures off, 265 MB at 2x, 1.1 GB at 4x.
While a texture pack is active, the game disables upscaling to avoid extra work as you move through menus.
Your saved setting returns when you turn the pack off. For a partial pack, set `PS2X_TEXTURE_UPSCALE=2x` or
`PS2X_TEXTURE_UPSCALE=4x` to upscale textures the pack leaves out. Pack replacements still take priority.

**Use a PCSX2 texture pack.** Extract the archive and set `texture_pack` in the [user folder's](#saves-settings-and-logs)
`video.ini` to the full path of its `replacements` folder. For example, on Windows the US disc might use
`texture_pack = D:\PCSX2\textures\SLUS-21216\replacements`. You can also put the files and their subfolders
in the user folder's `texture_pack` directory. Keep the PCSX2 filenames. Turn the pack on or off in **F2 → Video**.

Choose a pack for your disc region. Matching uses the original texels, palette, texture format and dimensions.
The palette check keeps costumes with different colours distinct. A native replacement in the folder root takes priority.

Some menu images have several PCSX2 filenames because the hash includes unused rows left in graphics memory
by an earlier screen. Keep those files together. The game checks the original image first, then tries names
that include those unused rows. For a four-bit texture that the game only partly overwrites, the loader
can recover the remaining pixel indices from an earlier upload and check the resulting PCSX2 filename.

When no exact replacement matches, the game can use an HD image to guide upscaling. Another costume can
supply edge detail if its pixel indices match. The game keeps the original colours. For partial uploads,
the palette, format and dimensions must match. The game checks the images at their original resolution,
ignoring gaps in four-bit uploads. These fallbacks can leave out hand-painted details.

Rebuild the game's local packs after upgrading to pick up partial four-bit textures. Keep the extracted
PCSX2 files as they are. Some emulator dumps show a previous screen's pixels or a snapshot of a fade.
The native renderer uses live frames for fades, so a DDS of a particular frame may never appear.

With mip levels enabled, a lower-resolution texture with its own matching PCSX2 hash replaces just that level.
If only a lower level matches, the full-resolution image stays unchanged. The game skips files with a separate
`-mipN` suffix and archives that haven't been extracted.

**Make a pack.** Turn on **F2 → Debug → Texture dump**, then visit the scenes you want to edit. Copy the PNGs from
`texture_dump` into `texture_pack` in the [user folder](#saves-settings-and-logs). Keep each 16-digit hexadecimal
name and the original alpha scale (128 is opaque). Restart to pick up the edits. **Prepare the game** creates
`sc3_2d_textures.pack` and the other disc packs automatically. Leave those files alone.

Both naming schemes accept PNG and BC1, BC2, BC3 or BC7 DDS. Use the original dimensions or scale both axes
by 2, 4, 8 or 16, up to 8192 pixels per side. The game fills in missing DDS mip levels and prefers DDS over PNG.

**Recoloured textures with a texture pack:** the game draws some textures in other colours than the disc's
(Character Creation's items, costumes, the Chronicle's armies), each colour a texture with no file of its own in the
pack. Their HD copy is made from the pack's texture in its first colours (`<identity>.dds`, else `.png`): each HD
texel moved by its nearest colour's change, its shading and detail kept (`sc3_recolour.cpp`). The copies are made in
the background, at most 768 MB kept in memory.

**Anti-flicker filter and mip levels** (both on by default, as on the PS2): the Game tab (F2) turns them off, at once,
and keeps them in `sc3.ini` (`deflicker`, `mipmaps`). The anti-flicker filter is the PS2's blur of each line over
three, made for a TV; off, the picture is sharper. The mip levels are the stage textures' smaller copies the game
samples in the distance; off, every texture is sampled at its full size. When set, `SC3_NO_DEFLICKER` and
`SC3_MIPMAPS` win over `sc3.ini` whatever their value: `SC3_NO_DEFLICKER=0` keeps the filter on, and any
`SC3_MIPMAPS` other than `0` keeps the mip levels on. `sc3-headless` reads only these variables, never `sc3.ini`.

**PAL50 / PAL60 question** (the European disc, off by default): the disc asks at every boot for PAL50 or PAL60, a
choice made for TVs that could not show 60 Hz. The game starts in PAL60 without asking; to play in PAL50, turn the
question on in the Game tab (F2, applies at the next boot, kept in `sc3.ini` as `pal_dialog`) or set
`SC3_PAL_DIALOG=1`, which wins over `sc3.ini` as the two above do (`SC3_PAL_DIALOG=0` keeps it off). Picking PAL60
there starts the game without the disc's "can you see this?" check.

**Start in 16:9** (on by default): the game starts in its own 16:9 setting, as on a console set to 16:9, until a save
is loaded, whose setting wins; the game's options still switch it. Turn it off in the Game tab (F2, applies at the next
boot, kept in `sc3.ini` as `wide_start`) to start in 4:3, or set `SC3_WIDE_START=0`, which wins over `sc3.ini`
(`SC3_WIDE_START=1` keeps it on).

**THX film** (off by default): the THX Certified Game film the game plays after the logos at start-up is left out.
Turn it on in the Game tab (F2, kept in `sc3.ini` as `thx_film`) or set `SC3_THX_FILM=1`, which wins over `sc3.ini`
(`SC3_THX_FILM=0` keeps it off).

**HD movies** (on when there are some): a full-screen movie or a menu's preview with a file in a `movie_pack` folder
(next to the game's executable or in the user folder, the first of the two that has the file) is played from that
file, its sound still the disc's. A file is `movie_pack/<index>_<key>.mp4`: H.264, one picture for each of the disc's
(the same frame rate and length), a full-screen movie at most 4 times the disc's size each way, a preview a whole
multiple of its size (8 at most). Its colours follow the file's own tags (BT.601 when it has none). A file that does
not fit is left out, with a line in the log saying why, and the disc's pictures are shown. A menu's previews decode
on two threads at a low priority and a preview left behind by the cursor is stopped in the background, so holding the
cursor on the mode menu does not slow the game.
`scripts/sc3_movies_extract.py <disc> <folder>` writes the disc's movies under those names (as `.sfd`) for an upscaler
to start from, with `movies.txt` listing them. Nothing of the game is in the repository: a pack is the player's own.
Turn it off in the Game tab (F2, kept in `sc3.ini` as `movie_pack`, from the next movie) or set `SC3_MOVIE_PACK=0`,
which wins over `sc3.ini`.

**Modern start-up** (off by default): with this game's save on the card, the start screens and the memory card's check
run hidden and as fast as the PC goes, under a black screen with a spinner and "Loading" (in the game's language on the
European disc), muted. The Namco logo then shows with the spinner while the game loads its data under it, and a press
once the loads are done goes straight to the intro film. With no save on the card, the game's own screens (it asks to
make one); a card screen still up after 1200 frames (a damaged save waiting for the player) is shown. Turn it on in the
Game tab (F2, applies at the next launch, kept in `sc3.ini` as `modern_start`) or set `SC3_MODERN_START=1`, which wins
over `sc3.ini` (`SC3_MODERN_START=0` keeps it off).

### Input Assist for Just Frame moves

**Input Assist** widens the input windows for selected **Just Frame (JF)** moves and makes follow-ups
easier to time on a controller. Turn it on under **F2 → Cheats → Input Assist**. It's off by default,
takes effect immediately, and is kept in `sc3.ini` as `input_assist`; `SC3_INPUT_ASSIST=1` turns it on at launch and
wins over `sc3.ini` (`SC3_INPUT_ASSIST=0` keeps it off). It applies to both human players and leaves CPU inputs
unchanged. The row is there in a game built from the US 1.01 disc only (below the table).

Count the previous button press as frame 0. For example, to get Siegfried's Just Frame `A:A`, tap A,
release it, then press A again 5–17 frames after the first press. A colon (`:`) marks a Just Frame input.
A, B, K and G are the in-game attack and guard buttons. Directions use numpad notation
with the character facing right (`6` forward, `4` back, `2` down).

| Character | Move | With Input Assist |
| --- | --- | --- |
| Mitsurugi | `A+B:B` | Press B on frames 30–50 to get the third hit (Just Frame). An early B takes priority over the alternate second strike. |
| Mitsurugi | `b:A` | Just Frame on frames 1–7. You can press A while holding B. The usual hit and range requirements for the attack throw still apply. A pressed one frame after B now gives this move, not `A+B`: press both on the same frame for `A+B`. |
| Mitsurugi | `6B:2` | Tap down on frames 1–8 for the Just Frame version. |
| Mitsurugi | `214A, A A A` | Keep tapping A during Half Moon Death to get the follow-ups. Holding A won't repeat the input. |
| Taki | `66B:A` | Just Frame on frames 13–17. Normal follow-up on frames 3–12 or 18–19. |
| Siegfried | `B → 4` | Just Frame on frames 1–6. Normal on frames 7–8. Simultaneous `4B` is unchanged. |
| Siegfried | `A:A` | Just Frame on frames 5–17. Normal on frames 2–4. Release A between presses. |
| Siegfried | `agA` | Count A → G and G → A separately. Both gaps must be 1–16 frames. You get the Just Frame version if both are 1–12 frames and the normal version if either is 13–16. |

**Siegfried's `agA`** can still come out after you've recovered from cancelling A with G. If you want a
separate standing A, wait more than 16 frames after G. Pressing A and G together still gives you a throw.

Input Assist is in builds of the US 1.01 disc (`SLUS-21216`) only, `sc3-headless` included (`SC3_INPUT_ASSIST=1`).
The European and Korean discs, the Arcade Edition and R-AE have no Input Assist row and keep the game's own timings
whatever `sc3.ini` or `SC3_INPUT_ASSIST` say, as does a build generated with an externals list of your own
(`SC3_EXTERNALS`).

To have it, two of the game's functions go through the port on each call. With the row off the moves stay the game's
own, input for input, but a fight takes about 1 % more CPU time and its timing shifts by a few microseconds, so a
recorded run no longer matches one of a build without Input Assist sample for sample. For a USA build without it (no
row, the two functions left as generated code):

```sh
python3 scripts/sc3_build.py --disc "/path/to/Soulcalibur III (USA).iso" --out ~/sc3-build --no-input-assist
```

(`-DSC3_INPUT_ASSIST=OFF` when you run CMake yourself.)

### Battle cheats

These are off by default and reset at launch. Use the Cheats tab (F2) to switch them while playing, or set
the variables below to enable them at launch (also in `sc3-headless`).

**The computer's fighters do nothing** (`SC3_NO_AI=1`): a fighter the
computer plays has its pad held released, so it stands without attacking or guarding. **Infinite health** and **One-hit
KO** are by side of the fight, 1P and 2P (`SC3_INFINITE_HEALTH` and `SC3_ONE_HIT_KO`: `1`, `2` or `12`, any other
value but `0` both): infinite health fills the bar again after each hit (a blow that empties it at once still ends the
round); one-hit KO holds the bar at 1 of 240, so the first hit ends the round. **Send back** (`SC3_SEND_BACK`, by
side too): that side cannot lose a round, its ring out is counted as the opponent's and a hit it takes knocks the
opponent out. With both sides on (`12`), the first side whose round would end wins it. A round won by Perfect with them:
`reference/cheats/perfect.sh` (reference/README.md).

**The Chronicle's map** (R-AE builds only, under "Chronicle's map" in the Cheats tab, by side: the player's and the
enemy's): **Units** (`SC3_CHRONICLE_UNITS`): the player's lose no health from a blow, the enemy's fall at the first one.
**Fortresses** (`SC3_CHRONICLE_FORTS`): the player's kept at their most durability, the enemy's held at 1. Both take
`1` (the player's), `2` (the enemy's) or `12`. The player's side is the one holding the fewest fortresses when a map
starts. If two sides tie for the fewest fortresses, the game waits for a unique result before changing durability.

### Saves, settings and logs

| | Linux | Windows |
|---|---|---|
| User folder | `$XDG_DATA_HOME/soulcalibur3_recomp` (`~/.local/share/soulcalibur3_recomp`) | `%APPDATA%\SoulCaliburIII_Recomp` |

It holds the memory cards (`mc0/`, `mc1/`), the save states (`states/`), `input.ini`, `video.ini`, `sc3.ini` and the logs. It is the same folder, with the same
card layout, as the PS2Recomp build's.

### Transfer saves with PCSX2

Close PCSX2 before opening its card in SC3. Use an 8 MB `.ps2` card image, usually `Mcd001.ps2` in
PCSX2's `memcards` folder. You can also use an image dumped from a physical 8 MB PS2 card, with or without
error correction data. Use a save from the same disc region as your build.

Press **F2 → Memory cards** and choose the card you want to use.

- **Import...** opens a card image and lists its saves. Check the selection and any replacements before
  confirming. The game closes to import the saves. Restart it to load them. If you replace an existing save,
  the previous copy goes into a dated backup folder beside the card, such as `mc0.backup-<date>`.
- **Export...** writes the selected card's saves to a new or existing image. Wait until the game finishes
  saving before exporting. SC3 keeps unrelated saves in the destination, replaces saves with the same name
  and backs up the old image as `<filename>.bak`.

These transfers use in-game saves. Save states made with F5 are separate.

## Build (developers)

The engine is a [BozoEngine release](https://github.com/TheBozos/BozoEngine/releases): `cmake/bozo_engine.json` pins its
version and SHA-256, and configuring fetches it into `BozoEngine/` (or `cmake -P cmake/bozo_engine_fetch.cmake` alone).
To move to another release, change both in that file. To build on a local engine checkout, pass
`-DBOZO_ENGINE_DIR=<checkout>` (`scripts/bozo_build.sh --engine <checkout>`).

```bash
cmake -S . -B build/bozo -G Ninja -DSC3_ELF=<SLUS_212.16, SCES_533.12 or SCKA_200.59> -DSC3_ISO=<disc image>
cmake --build build/bozo                      # sc3, sc3-headless, sc3-check, sc3-irx-check
cmake --build build/bozo --target sc3_packs   # build/bozo/packs: textures, meshes, 2D
```

`scripts/bozo_build.sh` runs the same into `build/bozo` from `game/SLUS_212.16`, `SCES_533.12` or `SCKA_200.59`
(`scripts/extract_iso.sh <image>` makes `game/`), and `scripts/bozo_headless.sh <name> [args]` runs `sc3-headless` with a fresh user folder. The sound modules
are read from `IRX/` beside the ELF (`SC3_IRX_DIR`), the packs' inputs from the ELF's folder (`SC3_DISC_DIR`).

| CMake option | |
|---|---|
| `BOZO_ENGINE_DIR` | Another BozoEngine tree (default: the release `cmake/bozo_engine.json` pins, in `BozoEngine/`) |
| `SC3_REGION` | `NTSC`, `PAL`, `KOR` or `AE` (the Arcade Edition mod): the release `SC3_ELF` is (default: from its SHA-1) |
| `SC3_SYMBOL_MAP` | The library names of the stripped ELF (default `recomp/sc3_symbols.txt`, `recomp/pal/sc3_symbols.txt` for PAL, `recomp/kor/sc3_symbols.txt` for KOR) |
| `SC3_EXTERNALS` | An externals list to generate with (`bozo-calllog-tool externals`: what `sc3-check --pinned` needs) |
| `SC3_WINDOW=OFF` | No `sc3` and no SDL3 |
| `SC3_NATIVE_SOUND=OFF` | No sound modules |
| `SC3_DECOMP=ON` | Build experimental C++ replacements and use split storage on US 1.01. [Decompilation and verification](RECOMP_NOTES.md#decompilation) |
| `SC3_GEN_FILES`, `SC3_GEN_OPT` | How many files the generated code is split into (32), its optimisation (`-O1`) |
| `SC3_HOST_TOOLS`, `SC3_GUI_SUBSYSTEM` | Windows cross build: the native `bozo-externals` and `bozo-recomp`; `sc3.exe` without a console |

Windows from Linux: a mingw-w64 GCC targeting the UCRT with `cmake/mingw-cross.cmake` (the command is at its top),
`scripts/build_win_ffmpeg.sh` for the static FFmpeg, `scripts/make_win_package.sh` for a portable folder that never
leaves the machine that built it. Clang targets (zig c++, llvm-mingw) build a binary that crashes: on Win64 their
`__builtin_longjmp` restores rbp from the frame address instead of the frame pointer, which breaks BozoEngine's stops.

The release: `scripts/make_build_kit.py` (Windows, MSYS2 and the network) assembles the kit at the versions
`scripts/build_kit_packages.json` pins; `launcher/` is `SC3 Launcher.exe` and, on Linux, `sc3-launcher`; `scripts/make_release.py` makes the zip
from a commit and a `CHANGELOG.md` section, and with `--linux` the Linux `.tar.gz` (on Linux, the system's GCC, CMake and
Ninja, the launcher's libcurl and SDL3's X11, Wayland and audio development files); `.github/workflows/release.yml` runs
both on a version tag (the Linux one on Ubuntu 22.04) and makes a draft release with the two. `tests/test_release_tools.py` checks the build driver and release tools without game data (CI, Linux and
Windows).

### Running

**Checking frame rate.** Press F3 during a fight to show the frame rate. In the [log](#saves-settings-and-logs),
compare the latest `[sc3:video] game timing` with a few `[window]` lines from that fight. A European boot can
start at 50 Hz before switching to 59.94 Hz. In PAL50 mode, 50 game frames per second is full speed.

At higher frame rates the renderer draws intermediate poses for the fighters and scenery. The game still
reads inputs and advances the fight at its own rate. The HUD, 2D effects and movies keep their original timing.

If `game frames/s` stays near 60 but `presents/s` drops to 40, the game is advancing faster than the window can
show it. Press F2, open **Video** and set **Render scale** to **100%**. At 200% the renderer draws four times
as many pixels. Compare the same fight at the same window size before and after the change.

For a slowdown report, include those log lines, the `[window] OpenGL` line, disc region, CPU, GPU, RAM, window
size, render scale, and whether texture or movie packs are active.

```
sc3 [--iso image] [--elf SLUS_212.16|SCES_533.12|SCKA_200.59] [--card-dir dir] [--width w --height h] [--fullscreen] [--no-vsync]
    [--render-scale s] [--capture-dir dir] [--capture-frames n,n,...] [--quit-after n] [--pad-script [n=]file]...
    [--print] [--no-sound] [--audio-latency ms] [--wav file]
    [--save-state file --save-state-at n] [--load-state file [--load-state-at n]]
sc3-headless --frames n [--iso image] [--pad-script file] [--out run.ref] [--dump-ram dir] [--profile-io] [--wav file] ...
```

The disc image is `--iso`, else `SC3_ISO`, else the build's, else the one `.iso` beside the ELF. The packs are the
variables below, else `packs/` beside the program; the symbol map `SC3_SYMBOL_MAP`, else `sc3_symbols.txt` beside it.
`sc3-headless` runs on the game's own clock and is deterministic: two runs give the same `--out` record.
A save state (BozoEngine's, `BozoEngine/docs/save-states.md`) is the whole run at a frame: `--save-state` writes one
when `--save-state-at` frames have ended, `--load-state` loads one before the first frame or, with `--load-state-at`,
when that many have. A state loads only into the same build with the same packs. A save waits while a movie plays
(the menus' looping ones too). A headless run that loads a state goes on exactly as the run that saved it: on the
route, saved in the Practice fight at frame 9000, the RAM at 9500 and 10500 is the same loaded in a new process or
mid-run.

<details>
<summary><b>Environment variables</b></summary>

| Variable | Effect |
|---|---|
| `SC3_TEXTURE_PACK`, `SC3_MESH_PACK`, `SC3_2D_PACK` | The packs. Without the mesh or 2D pack that layer is not drawn; the game still runs |
| `SC3_TEXTURE_DUMP=<folder>` | (Also the Debug tab's "Texture dump", F2: into the user folder's `texture_dump`, from the moment it is ticked, for that session.) Each texture the game decodes written once to the folder as `<identity>.png`, the name the `texture_pack` folder takes: a start for a texture pack. Names already there are skipped, so the folder fills over several sessions |
| `SC3_TEXTURE_EXPORT=1` | With `SC3_TEXTURE_DUMP`: every texture of the packs written at start, without playing (the 3D pack's in `3d/`, the 2D pack's pages in `2d/`) |
| `SC3_SYMBOL_MAP`, `SC3_ISO` | The symbol map, the disc image |
| `SC3_LANGUAGE=en\|fr\|de\|es\|it` | The European disc's language (the console setting it reads). Set, it wins over the Game tab's "Language" (F2, kept in `sc3.ini`, at the next launch): SC3 Launcher sets it to the language chosen in its settings. Unset, the Game tab's, else `SC3_LANGUAGE_DEFAULT` (SC3 Launcher sets it to the system's language), else English |
| `SC3_BUTTONS=game\|auto\|playstation\|xbox\|switch` | Overrides the Game tab's "Buttons on screen" at launch. `game` keeps the original icons (default). `auto` follows player one's controller. |
| `SC3_NO_MOVIES=1` | Skip the one-shot movies (menu preview loops still play) |
| `SC3_NO_DEFLICKER=1` | The anti-flicker filter off (overrides `sc3.ini`'s `deflicker`) |
| `SC3_MIPMAPS=0` | Textures at level 0 only (overrides `sc3.ini`'s `mipmaps`; by default stage materials use the game's own mip levels) |
| `SC3_PAL_DIALOG=1` | The European disc asks for PAL50 or PAL60 at boot (overrides `sc3.ini`'s `pal_dialog`; by default it starts in PAL60) |
| `SC3_MODERN_START=1` | The start-up loading screen: with this game's save on the card, its memory card screens hidden under a spinner, the logos passed at a press once the game has loaded (overrides `sc3.ini`'s `modern_start`; by default the game's own start-up) |
| `SC3_THX_FILM=1` | The THX film after the logos at start-up plays (overrides `sc3.ini`'s `thx_film`; by default it is left out) |
| `SC3_MOVIE_VOLUME=0..100` | The movies' sound in percent (also the Game tab's "Movie volume", F2, kept in `sc3.ini` as `movie_volume`; 100 by default, as the game has it) |
| `SC3_QUICK_SAVES=1` | R-AE builds: the memory card's messages that only tell (checking, loading, saving) not shown, not waited on, silent, a "Please wait" box instead; its questions and errors as the game has them (overrides `sc3.ini`'s `quick_saves`, also the Game tab's "Quick saves"; off by default) |
| `SC3_MOVIE_PACK=0` | The disc's movies even when `movie_pack/` has HD ones (overrides `sc3.ini`'s `movie_pack`) |
| `SC3_NO_AI=1` | (Also the Cheats tab, F2, not saved.) The computer's fighters do nothing: their pad held released (the attract mode's demo fights too) |
| `SC3_INFINITE_HEALTH=1\|2\|12` | (Also the Cheats tab.) That side's health filled again after each hit: `1` the 1P side, `2` the 2P side, `12` both |
| `SC3_ONE_HIT_KO=1\|2\|12` | (Also the Cheats tab.) That side's health held at 1 of 240: the first hit it takes ends the round |
| `SC3_CHRONICLE_UNITS=1\|2\|12` | R-AE builds (also the Cheats tab): on the Chronicle's map, `1` the player's units lose no health, `2` the enemy's fall at the first blow |
| `SC3_CHRONICLE_FORTS=1\|2\|12` | R-AE builds (also the Cheats tab): on the Chronicle's map, `1` the player's fortresses kept at their most, `2` the enemy's held at 1 |
| `SC3_SEND_BACK=1\|2\|12` | (Also the Cheats tab.) That side sends back what would end its round: its ring out is counted as the opponent's, a hit it takes knocks the opponent out; with `12`, the first side whose round would end wins it |
| `SC3_CHEATS_LOG=1` | Each fighter's health, as each frame end finds it, in the log whenever it changes in a fight (`[sc3:cheats]`) |
| `SC3_INPUT_ASSIST=1` | USA builds: Input Assist on at launch (also the Cheats tab, F2; overrides `sc3.ini`'s `input_assist`) |
| `SC3_ASSIST_LOG=1` | USA builds: each action a fighter starts and each of the game's input tests Input Assist answered in its place, in the log (`[sc3:assist]`) |
| `SC3_WIDE_START=0` | The game starts in its 4:3 setting until a save is loaded (overrides `sc3.ini`'s `wide_start`; by default the console is set to 16:9) |
| `SC3_WIDE_2D=0..1` | (Also the Game tab's "2D at its own proportions", F2, kept in `sc3.ini`.) In the game's 16:9 setting, the 2D (menus, the fight's bars, help lines) brought back towards its own proportions, screen by screen: `0` left stretched (default), `1` its 4:3 shape; full-screen pictures stay stretched. Nothing in 4:3 |
| `SC3_INTERFACE=modern\|standard` | (Also the Game tab's "Interface", F2, kept in `sc3.ini` as `interface`.) `standard` (default): the game as the options above have it. `modern`: the Modern interface, an alpha still being tested (please do not report its bugs yet): in the game's 16:9 setting, the 2D at its own proportions whatever `SC3_WIDE_2D` says, placed for 16:9 screen by screen, and the port's retouches (help bands, Chronicles, title screen, move list, the mode menu). Nothing in 4:3 |
| `SC3_TTF_FONTS=1` | (Also the Game tab's "Modern fonts", F2, shown under Interface while Modern is chosen, kept in `sc3.ini` as `ttf_fonts`.) With the Modern interface only, and not with the Korean disc (Latin fonts), an alpha too: the menus', the help's and the fights' letters drawn with EB Garamond, BIZ UDPMincho and Della Respira, and the round markers as circles. The pictures of the big titles it has drawn are listed in the user folder's `fonts_seen.txt`, to make them ahead at the next launch |
| `SC3_WIDE_ZOOM=1..1.333` | (Also the Game tab's "Fight zoom", F2, on: 1.1, kept in `sc3.ini`.) In the game's 16:9 setting, the camera framed closer in a fight once the bars are on (eased in over half a second): `1` none (default). Nothing in 4:3 |
| `SC3_2D_DUMP=1` | (Also the Debug tab's "2D draw notes", F2, for that session; with the Modern interface its "Write this frame's 2D draws" button does what `draws.txt` does.) Every 2D draw and mesh of one frame, two seconds into each scene, in the log (place, size, depth, texture): what the 16:9 rules for a screen are made from (diagnostic). With the Modern interface: one frame each time a file named `draws.txt` appears in the current folder (its first word names the dump; the file is removed), and each text the game draws from its font pages, once (`[sc3:letters]`) |
| `SC3_NATIVE_2D=0`, `SC3_NATIVE_MESHES=0` | That layer's hooks not installed: nothing of it is drawn (diagnostic) |
| `SC3_HOLD_FRAMES=n,...` | The game stands 1 s at the end of those frames, so a capture by frame (`--capture-frames`) has that frame's picture |
| `SC3_HIDE_EE=<addr>,...`, `SC3_HIDE_TBP=<tbp>,...` | Leave out the draws of those builders, or of textures at those pages (diagnostic) |
| `SC3_TRACE_CD=1`, `SC3_MESH_DUMP=<frame>`, `SC3_MESH_TRACE_LISTS=1` | Disc reads, one frame's mesh draws, model list relocations, in the log |
| `SC3_STATS=1` | The 2D, mesh, texture, offscreen and ordering-table counters every 250 frames, in the log |
| `SC3_TRACE_SCENE=1`, `SC3_TRACE_CLOCKS=<addr>,...` | Each scene the game changes to and each start of those counters, with the frame, in the log (the PCSX2 comparison's anchors, `reference/pcsx2`) |
| `PS2X_USER_DIR=<dir>` | Another user folder |
| `PS2X_LOG_FILE=<file>` | The log there (`0`: no log file) |
| `PS2X_NO_DIALOGS=1` | Errors in the log only, no message box |
| `PS2X_WINDOW_SIZE=WxH`, `PS2X_WINDOW_MODE`, `PS2X_RENDER_SCALE`, `PS2X_FRAME_RATE`, `PS2X_TEXTURE_UPSCALE=off\|2x\|4x`, `PS2X_TEXTURE_FILTER=edge\|smooth` | Override `video.ini` |
| `PS2X_TEXTURE_STATS=1` | Texture memory and upscaled copies in the log every 10 s |
| `PS2X_SHOW_FPS=1`, `PS2X_FRAME_STATS=1` | Start with the overlay on; frame pacing statistics in the log |
| `PS2X_INPUT_CONFIG`, `PS2X_VIDEO_CONFIG`, `PS2X_GAMEPAD_DB` | Other `input.ini`, `video.ini`, controller database |
| `PS2X_RUMBLE=0` | No vibration |
| `PS2X_DETERMINISTIC=1` | Use deterministic game timing in the window. Runs uncapped unless `SC3_PACED=1` is set. |
| `SC3_PAD_RECORD=<file>` | Record player one's buttons and D-pad in `--pad-script` format. Other players and analog stick input are ignored. |
| `SC3_PACED=1` | Pace deterministic play at the game's frame rate while recording. |

</details>

### Determinism test

With a built game and your disc, record a match before changing the game logic. Use the same disc and game
edition for both commands. Run these from the source tree, replacing `<game>` with the folder containing
`sc3` or `sc3.exe`, the boot ELF and `disc.iso`.

1. Run `python scripts/sc3_determinism.py record --game <game>`. Play with player one's buttons and D-pad,
   then close the game. The recording uses copies of your settings and both memory cards, including the
   separate R-AE cards. Changes made during the recording stay in the temporary copy.
2. Run `python scripts/sc3_determinism.py check --game <game>`. Each replay starts from a fresh copy of the
   recorded settings and cards. Two replays run by default. Use `--runs N` to choose another positive count.

The engine samples guest state every 60 frames when the game can save state. It skips samples during movies,
including menu previews. A pass means every recorded checkpoint matched in every completed replay. A mismatch
reports the first differing checkpoint. Changes between checkpoints can go undetected.

The recording, `record.txt`, replay logs (`check_1.txt`, etc.) and `verdict.txt` live in `debug/determinism`
under the user folder. Use the same `--folder <path>` on both commands to keep separate recordings. A successful
recording replaces the previous one in that folder.

Every run prints `[sc3:acknowledged] N hits` at its end: the game's accesses to device registers, which have no device
behind them. It is 0 on every route checked; a non-zero count names a site still to replace (`--profile-io` lists them).

### Plugins

A `.dll` (Windows) or `.so` (Linux) in `game/plugins/` is loaded when the game window starts. It can read the game's
memory, take over game functions, receive the text the game draws, and observe the settings window, the engine's
keys and the pads, through a plain C interface (`bozo/port/sc3_plugin.h`). See [docs/PLUGINS.md](docs/PLUGINS.md)
and the example in `examples/plugin/`. `SC3_NO_PLUGINS=1` starts without them.

## How it works

```
your disc ──► sc3_build.py / CMake
                │
  boot ELF ──► bozo-externals (+ recomp/sc3_symbols.txt, sc3_stubs.txt, the port's overrides)
                └► bozo-recomp (+ recomp/sc3_patches.txt, sc3_entries.txt) ──► C++ ──┐
  IRX/CRI_ADXI, NUSOUND, SDRDRV ──► BozoEngine's native_irx ──► C++ ─────────────────┤
  ROOT.OLK ──► scripts/sc3_texture_pack.py, sc3_mesh_pack.py, sc3_2d_pack.py ──► packs/ (read at run time)
                                                                                     │
  bozo/port/*.cpp (SC3's overrides) + BozoEngine (kernel, libraries, renderer, mixer) ┴──► sc3, sc3-headless
```

- The ELF has no symbols. `recomp/sc3_symbols.txt` names its library functions from our own matcher and a hand review
  (`sc3_symbols_reviewed.txt`); BozoEngine answers those natively.
- The port names the game's addresses: `bozo/port/sc3_addresses.txt` has each one's value on the three discs (the PAL
  and Korean columns made with `recomp/pal/address_map.txt` and `recomp/kor/address_map.txt`,
  `scripts/sc3_region_map.py`). A PAL or Korean build takes its column and `recomp/pal/`'s or `recomp/kor/`'s symbol
  map and patches; an Arcade Edition build takes the USA disc's (the mod moves no code).
- `bozo/port/` holds SC3's own code: the frame kick and ordering table (`sc3_frame.cpp`, `sc3_ot.cpp`,
  `sc3_packet.cpp`), the clock (`sc3_clock.cpp`), the 2D builders (`sc3_2d.cpp`), meshes, textures and materials
  (`sc3_meshes.cpp`, `sc3_textures.cpp`, `sc3_texture_pack.cpp`, `sc3_material.cpp`), passes (`sc3_offscreen.cpp`),
  movies (`sc3_movies.cpp`), loads (`sc3_loads.cpp`), VU0 (`sc3_vu0.cpp`) and sound wiring (`bozo/sound/`).
- Textures and meshes exist on the disc only as ready-made GS and VIF data: the pack scripts convert them offline from
  your disc into the build tree, and the game's own keys find them at run time. Nothing converted is committed.
- [RECOMP_NOTES.md](RECOMP_NOTES.md) describes each piece, how it was checked, and the history.
  [`reference/`](reference/README.md) holds the hashes and scripts of the PS2Recomp build's reference runs.

## Disc facts

| | |
|---|---|
| Boot ELF | `SLUS_212.16` (USA, and the Arcade Edition mod's own), `SCES_533.12` (Europe), `SCKA_200.59` (Korea); entry `0x100008`, stripped |
| Video mode | NTSC (`SYSTEM.CNF` `VER = 1.01`); PAL (`VER = 2.00`), PAL60 at boot, or PAL50 or PAL60 chosen at boot with `SC3_PAL_DIALOG`; Korea NTSC (`VER = 1.00`) |
| IOP modules | `IRX/*.IRX`: CRI_ADXI, LIBSD, MCMAN, MCSERV, NUSOUND, PADMAN, SDRDRV, SIO2MAN |
| Data | `ROOT.OLK`, `BGM.AFS`, `SE.AFS`, `VOICE.AFS`, `MOVIE.AFS` (Sofdec) |

## Repository layout

| Path | Contents |
|---|---|
| `BozoEngine/` | The engine, fetched: the release `cmake/bozo_engine.json` pins (not committed) |
| `CMakeLists.txt`, `cmake/` | The build (`bozo.cmake`), the sound modules (`sc3_audio.cmake`), the Windows cross build |
| `bozo/` | The programs (`sc3_window.cpp`, `sc3_headless.cpp`, `sc3_check.cpp`), the port (`port/`), sound (`sound/`) |
| `recomp/` | The recompiler's inputs: symbol map, stubs, entries, patches; `pal/`, `kor/`: the European and Korean discs', and their address maps |
| `scripts/` | The build driver, packs, kit and release tools; disassembly and IRX helpers |
| `launcher/` | SC3 Launcher.exe (Windows) |
| `reference/` | The PS2Recomp build's reference records, route and A/B tools |
| `tests/` | The build driver's and release tools' tests |
| `docs/screenshots/` | Pictures of the running port |
| `game/`, `build/` | Created by the scripts, ignored by git |

Everything derived from the game (disc files, generated code, packs, builds, logs, captures) stays outside this
repository. Never commit or redistribute it.

## Credits

- [BozoEngine](https://github.com/TheBozos/BozoEngine) (MIT), the recompiler and runtime.
- *Twisted Metal: Black*'s port ([TheBozos/TMB_Recomp](https://github.com/TheBozos/TMB_Recomp)), whose build kit,
  launcher and release pattern this port follows.
- The earlier build used [PS2Recomp](https://github.com/ran-j/PS2Recomp) by ran-j and contributors, through
  [TheBozos/PS2Recomp](https://github.com/TheBozos/PS2Recomp).
- The Modern fonts (an option, off by default) are drawn with three fonts under the
  [SIL Open Font License 1.1](https://openfontlicense.org), embedded in the game with their licences in
  `bozo/port/third_party/fonts/`: [EB Garamond](https://github.com/octaviopardo/EBGaramond12) (© 2017 The EB Garamond
  Project Authors; its 600 weight, the menus' characters only), [BIZ UDPMincho](https://github.com/googlefonts/morisawa-biz-ud-mincho)
  (© 2022 The BIZ UDMincho Project Authors; its Latin characters only) and Della Respira (© 2011-2012 Nathan Willis,
  with Reserved Font Name "Della Respira"; as it is for the fights' timer, and a modified copy named "SC3 Titres", two
  glyphs redrawn, for the big titles). They are read with [stb_truetype](https://github.com/nothings/stb) 1.28 by Sean
  Barrett and contributors (public domain or MIT, `bozo/port/third_party/stb_truetype.h`).
- [bcdec](https://github.com/iOrange/bcdec) by Sergii Kudlai (MIT or public domain, `bozo/port/third_party/bcdec.h`)
  decodes compressed DDS textures.
- [xxHash](https://github.com/Cyan4973/xxHash) 0.8.4 by Yann Collet (BSD 2-Clause, `bozo/port/third_party/xxhash.h`)
  computes XXH3 hashes for PCSX2 texture packs.
- The controller buttons (`SC3_BUTTONS`): [Input Prompts](https://kenney.nl/assets/input-prompts) by Kenney (CC0).
- *Soulcalibur III* © Bandai Namco Entertainment, developed by Project Soul. This is an unofficial fan project, not affiliated with or endorsed by them.
