# Recompilation notes

How *Soulcalibur III* (SLUS-21216, the European SCES-53312, the Korean SCKA-20059 and the Arcade Edition fan mod)
runs on BozoEngine: how the stripped ELF is bound, what SC3's port code answers and why, how each piece was checked, and what is still open. Build steps are in the [README](README.md). The earlier
PS2Recomp build is summarised at the end.

Golden rule: no emulation. The build has no GS, VIF, VU, GIF, DMAC, IOP machine or SPU2 model, and no interpreter.
Textures and meshes that the disc holds only as ready-made GS and VIF data are converted offline from the player's
disc, never read from packets at run time.

## Binding the ELF

- `bozo-recomp` translates the whole `.text`: 16,656 functions, 578 jump tables (11,540 entries, as gotos), 0
  untranslated instructions. Three `jr` stay unresolved and go through the dispatcher: 0x429768 (a longjmp shape),
  0x42A0E8 and 0x42A248 (C++ exception landings).
- The ELF has no symbols. `recomp/sc3_symbols.txt` names its library functions from our own matcher, never from
  PS2Recomp's analyzer; `recomp/sc3_symbols_reviewed.txt` adds the names found by hand (0x420A00 `sceGsSyncVCallback`,
  0x426B28 `sceMcChdir`). Named functions BozoEngine knows are answered natively.
- `bozo-externals` writes the externals list from the ELF, the symbol map, `recomp/sc3_stubs.txt` and the port's
  overrides (`scripts/sc3_overrides_list.py` scans `bozo/port/*.cpp` for `registerFunction(0x...)`).
  `scripts/sc3_externals_all_transfers.py` turns every override into a `stub` kind, so a direct `j` to an override
  reaches it too (bozo-recomp sends a `j` to an `override` to the guest body by design; that had left 32,885 x 3
  device hits on the route).
- `recomp/sc3_patches.txt` (`bozo-recomp --patches`, guarded: the image in RAM is unchanged) turns the device polls
  left inside large guest functions into always-taken branches or calls: the VIF0/VIF1 error checks, CSR, IMR and
  PMODE stores, the 14 reachable `BC0T` interlocks, the waits 0x10F2F8 and 0x1259E8, and the timer reads of the main
  loop's neighbours (redirected to dead guest addresses 0x12D0D8, 0x12D0E8, 0x10E910, 0x10E920, which have no
  caller).
- `recomp/sc3_entries.txt` is empty: since BozoEngine #60 the analysis finds every entry the old hint lists named.

## Decompilation

Configure a separate build directory with `-DSC3_DECOMP=ON` and build `sc3-headless`. The usual disc, pack and
controller inputs apply. The normal build leaves this option disabled. In the experimental build, the environment
variable `SC3_DECOMP` selects which implementation runs.

| Value | Behavior |
|---|---|
| `off` (default) | Run the generated originals. |
| `check` | Evaluate each candidate on a copy of the CPU context, defer its write, then run the original. Abort if the context or the proposed destination bytes differ. Report checks per address and fallbacks at thread exit. |
| `on` | Commit the candidate's context and write when all accesses are supported. |

`scripts/sc3_decomp.py` indexes the generated bodies against the resume table. It emits a second set of sources in
`sc3_decomp/` under the build directory, preserving the original entry points. The `coverage.txt` there lists each
start address, exclusive end and conversion decision. This counts generated bodies. Only the check log counts
calls actually exercised. Generated files stay local.

The first pass handles straight-line integer and float-bit operations, reads and a single final store, including
the return delay slot. Each register definition becomes a local value. The bridge preserves the registers the
original leaves for its caller. The hand-written colour interpolation at 0x102FA0 uses BozoEngine's vector
arithmetic and requires an exact match of the generated body after whitespace normalization.

The engine's decomp helpers handle RAM and scratchpad access. An unsupported address discards the trial and runs
the original once. Resumes inside a routine, existing externals, syscalls and calls that can yield keep their
original paths.

### Native storage

With the US 1.01 ELF (SHA-1 `9bbb67a70137052931bc245855eedeee6bbe5b49`), a standard 32 MiB engine configuration
and `-DSC3_DECOMP=ON`, the game and headless runner use seven independent allocations. These hold low memory,
the program, the globals before the frame record, the frame record itself, the remaining globals, the game heap
and the scratchpad with VU0 data. The split applies in all three runtime modes. The static layout follows this
ELF's two load segments and the end of BSS rounded up to 16 bytes.

`sc3_memory.h` owns the frame state at 0x46E5C0. Frame submission uses the C++ fields directly. Generated
loads, stores, engine libraries and decompiled functions see those same bytes. In this mode the pointer passed
to a generated function is a storage handle. Use `sc3::memory::at(handle, offset, size)` for a contiguous view
and `GuestMemory::visit` for a range that can cross regions. Memory dumps, saves and hashes still use guest
address order. No second copy of RAM is kept in sync.

The logical EE address space still covers 32 MiB and the allocations together back all of it. The game allocator
and remaining generated code still use PS2 addresses. Other executables, extended-memory configurations,
`sc3-check`, and games with a loaded v1 plugin keep the contiguous layout. Plugins can use their raw RAM
pointers as before.

### Verification

From the source root, with `build/decomp` as the experimental build directory:

```sh
python3 tests/verify_decomp.py build/decomp
python3 scripts/sc3_decomp_libraries.py build/decomp
```

The first command compiles the original and lifted leaves with the engine's test stubs. It checks registers,
pending writes and the final RAM and scratchpad against separate copies using deterministic random data, pointer
chains and small indices. An address with no valid inputs fails the test. The second command uses the engine's
`decomp_sig.py` with the disc ELF, the existing symbol map and the generated function ranges. It lists name and
signature matches outside existing externals for review. It does not install any bindings.

## The frame

- **Kick** (`sc3_frame.cpp`). 0x10F098 is C++: the kick's start state, the ordering-table walk, then the effects the
  FINISH handler had (0x46E5CE = 1, 0x46E60C += 1, 0x5BE782 = 1, 0x467494 = 0, the SIGNAL counters 0x5BE792/93 from
  the frame's counts). The game's skip route (0x10F248: over budget, or nothing to send) clears that frame's mirror
  without drawing. 0x10E4B8 and 0x10E5C8, which only linked DMA tags, are empty. SC3's DMA driver (0x10C890,
  0x10C9D0-0x10CED0, the scratchpad copies 0x10CF10, 0x10CFF8) is answered at its functions.
- **Ordering table** (`sc3_ot.cpp`). A native mirror of the game's table: GIF and VIF1 lists by segment, layer and
  bucket, published with `Renderer::endFrame`/`beginFrame` at the kick. 0x10EA38's two VIF1 lists are both kept (0
  before 1); ZBUF_1's ZMSK is an entry of the list, so depth writes follow the game.
- **Packet API** (`sc3_packet.cpp`). The begin 0x10F4B8 and the closes 0x10D9A0, 0x10DB88, 0x10DC90, 0x10E1F8 and CRI's
  copies 0x3AE058/0x3AE130 are plain memory copies with no channel register. Proved by a temporary differential build
  that ran guest body and C++ on the same state and compared all 32 MB of RAM and the 16 KB scratchpad: 0 differences
  over 2000+ calls of each.
- **Clock** (`sc3_clock.cpp`). The main loop's budget wait and frame code polled Timer0 and Timer3 (18.9 M and 2.6 M
  reads on the route). They now read lines and a frame clock from the EE clock, an unchanged count charging one
  period as the register model did. A differential build read every answer through the register too: 18,727,759
  clock answers and 2,624,695 lines on the route, 0 different. The vblank handler's FIELD read comes from RAM word
  0xFFFF8, written by its override.
- **Frame end** at 0x148098 (from 0x12EA90) and ADXM's sleep 0x3F0F10 (from 0x12E654) end a host frame; the window
  is paced to 60 by BozoEngine's `FramePacer`.
- **Device accesses.** `[sc3:acknowledged]` at a run's end counts every guest access to a device register (GIF/VIF
  status, IMR, SIGLBLID, BC0, channel registers, timers, IPU, D_ENABLE). Before the C++ kick the 3000-frame boot had
  17,488 GIF/VIF status, 5,499 IMR, 2,749 SIGLBLID, 1,572,939 BC0 and 2,526,966 scratchpad CHCR hits. Now it reads 0 on
  the route, the boot with movies, the route without movies and the nine modes, on Linux and Windows. BozoEngine's
  register stand-ins (#58, #59, #61) are no longer reached; #63's scratchpad copy is kept in the engine but SC3 no
  longer reaches it.

## Drawing

- **2D** (`sc3_2d.cpp`, `scripts/sc3_2d_pack.py`). The builders 0x1388E8, 0x124C80, 0x11EA80, 0x123340, 0x1223D0,
  0x1220C0, 0x1280F8, 0x12C690/0x12C7E0, 0x1134A0, 0x110E50, 0x1107E0/0x110258, 0x112148, 0x114B50, 0x114018 and the preview
  picture copies 0x217E28/0x118B68 are C++, emitting `Material` draws in screen space. Their logic comes from the
  PS2Recomp build, where a check mode compared them word for word with the game's own packets. 0x118020 takes a page's size and ST rows from the file in RAM. Screen objects with no file and no ST
  table (0x1107E0, Tales of Souls) are skipped as the game skips them.
- **Strips** (0x1134A0, 0x114018 and, in screen space, 0x114B50). One item layout for the three; its PRIM bits (+0xB)
  make some items triangle fans (Soul Wave's burst). 0x114018 (Night Terror's beams and Soul Wave) also clips the
  triangles the others leave out, those with a vertex behind the view or off the GS's range. The game cuts them with its
  polygon clipper (0x113F50, 0x108170, 0x107F50, 0x108518); the port does it in `sc3_strip_clip.h`, at w 0.08 and the
  GS's range. 0x114018 was not hooked before 0.9.1 and nothing counted its calls (#151): a builder with no hook leaves
  no trace in the statistics, only a picture that differs from the console's.
- **Meshes** (`sc3_meshes.cpp`, `scripts/sc3_mesh_pack.py`). Model parts are drawn at the game's hooks 0x10A178,
  0x109990, 0x10A4E8, 0x10B970, 0x10B7E0, 0x14A7D8, 0x12FE98 from the mesh pack, with the vertex programs' routines in
  C++ (skinning, lights, fog, culling). Written: A 0xD8, 0x2B0, 0x450, 0x768, 0xA48, 0xC18, 0xF68, 0x1268, 0x1558,
  0x1730, 0x18C0, 0x1AB8, 0x1D28, 0x1F00 and setups A:0x10, A:0x1C80; B 0xD8, 0x350, 0x5B0, 0x910, 0xB78, 0xDD0 (Night
  Terror's lightning in Tales of Souls), 0x1388, 0x15E8, 0x1A40, 0x1CA8, 0x1EF0 and setups B:0x10, B:0x1990. A:0x1268
  and B:0xD8 are not yet run on a part. Not written, never reached in 302.2 M program calls recorded on the PS2Recomp
  build over every mode nor on any BozoEngine run: A:0xDA8, A:0x2098 (a setup) with A:0x2140 and A:0x2330, B:0x10F0,
  B:0x21E0 (a setup) with B:0x2290, B:0x24F8 and B:0x2740. `[sc3:mesh] 250 frames: parts drawn by routine` gives the
  coverage of a run. A chain part's REFs are relative to the model it sits in, which the pack finds by its header
  (03 04 04 00, or 09 xx 1c 0b for characters, weapons and story props: the second byte differs between models).
- **Strand parts** (hair's see-through layer). 0x109990 leaves a part whose flags lack the raw bit to the handler the
  routine table at 0x467410 names; on every checked route that is 0x10B3F0. It skins and lights the vertices with VU0
  on the EE (microprogram 0x3E8, then 0x443ED0) and links each triangle as its own packet through 0x10DC90, sorted by
  depth. The bones come from 0x10B330's VIF0 transfer to VU0 memory (bone k at quadwords 4k to 4k + 3), which the
  hook does natively; each triangle linked from 0x10B4D8 becomes a draw of the part's material in the game's bucket.
  LOST counts the table's parts that do not reach 0x10B3F0 ("routine table").
  A model of strand parts only has no object in the mesh pack, only its materials: 58 files of `/5`, among them Nobleman
  Moustache (`/5/308`-`322`), Baron's Beard (`/5/278`-`292`) and Warrior's Beard (`/5/293`-`307`). Left out of the pack,
  their triangles were refused for want of a material (#144).
- **What the game lists as unlocked.** 2,404 items (creation parts, characters and more), four bits each, in the array
  0x5045D0 points to; 0x1FF320 reads one, 0x1FF048 writes it. Creation shows an item at 5 or 6; 7 is no item.
- **Textures** (`sc3_textures.cpp`, `sc3_texture_pack.cpp`, `scripts/sc3_texture_pack.py`). Each upload list of a
  model is played offline into a picture of GS memory and every texture a material selects becomes a record, keyed by
  the list's place in `ROOT.OLK` and the material's TEX0 (`.keys`). Stage materials carry the game's own mip levels
  (589 materials, MXL 1-3), sampled with the game's TEX1 (BozoEngine #71); the settings' Game tab (`sc3.ini`
  `mipmaps`) or `SC3_MIPMAPS=0` turns them off.
  Characters, weapons and menus are LCM 1, K 0, MXL 0: bilinear, as on the GS.
- **Two lists on the same pages.** A part takes the newest CALLed list whose record matches its TEX0, CALLed for its own
  VIF1 list first (0x10EA38's selector, Renderer + 0x8C, when the CALL is noted and when the part is drawn). Custom
  Character Creation's faces (`/5/143`, `/5/131`) have two lists, one per VIF1 list, that fill overlapping pages: the
  second's 32x32 CT32 block at 0x2C48 covers the eyes' PSMT8 texels at 0x2C49. The newest list alone gave the eyes the
  second list's texels and kept the eye colour's CLUT out (#33). `/5/736`'s two lists are two colours of one 0x2C44
  texture; the vest took the sash's. On the route no part changes texture; on the CCC route only those three models'
  parts do.
- **Palettes the game rewrites** (`sc3_loaded_reads.h`). A palette is read again from the game's memory where the file it
  came from is still known to be there. A later read or copy over part of a file takes only that part off the map:
  Zasalamel's second costume (`/6/287`, read in two chunks) has the end of its second chunk reused, and losing the whole
  chunk kept Color Edit's colours off it (#146).
- **Pack misses.** A 2D page or mesh part the packs lack is built natively and its draw dropped (`[sc3:2d] ... pages
  dropped`, `[sc3:mesh] ... dropped for the packs`); the game's builders run only for structural refusals. So the game
  state does not depend on the packs: a headless route with older packs (7,397 2D pages dropped) and with the current
  ones (0 dropped) gives equal RAM, scratchpad, calls, threads, sound and EE cycles on all 11,700 frames.
- **Passes** (`sc3_offscreen.cpp`). Glow, heat haze, shadow volumes and their darkening, the sun flare's depth probe
  (0x13BDF0 from the renderer's `depthAt`), the frame reads at TBP 0 and 0x2C40, and the display copy: the game's last pass
  copies the frame through TFX Highlight2 with a colour 0x13D130 computes each frame (R x1.00, G x1.09, B x1.12, +6),
  which is the "teal lift" PCSX2 and the PS2Recomp build both show. The heat haze (Burning Gallery) is an object
  (handlers at 0x57BDD0) whose update 0x173098 cycles three buffers and rebuilds one each frame through 0x171CF0: a
  TRISTRIP grid of 10 x 29 cells sampling the frame (TBP 0) about 2 px off into FBP 0x162, which CALLs ten sprites
  copying it back onto the frame. Its draw 0x1730F8 CALLs the buffer through 0x104350's batch list like the glow's
  0x172E90; the port reads the grid from the buffer and draws it straight onto the frame (`Material::sampleTarget`).
- **View state** (the views' own packets, which no builder makes). 0x12CB40 writes a view's XYOFFSET (its +0x3F0 /
  +0x3F4, (2048 - centre) * 16); for mode > 0 with bit 0, XYOFFSET_1 goes to the VIF1 list (and to the GIF list with
  bit 0x4000), and the context 1 parts made after it are drawn with that move of the origin (Custom Character Creation's
  model in the arch at (0x7840, 0x71D0), the character select's weapon). A part keeps the origin it was made with: the
  second VIF1 list, the faces' see-through layers (brows, painted beards, scars), plays after the first has put the
  origin back, and read there, in 4:3, it drew them 196 px to the right, behind the menu (#144). 0x13AB70 writes ZBUF (0x13AA98: flag >= 0
  ZBUF_2, ZMSK when it is 0) to the GIF list, the VIF1 list or the layer's first bucket: the views mask ZBUF_2 for
  their layer and unmask it after, so the menus' 2D writes depth and, testing GEQUAL, a dialog hides the text under it
  (seen in a PCSX2 GS dump of the SAVE dialog). ZBUF_2, and XYOFFSET_1 for the GIF list's 2D, become state entries of
  the ordering table where the game linked the packet; XYOFFSET_1 in the VIF1 list leaves an empty one, which keeps the
  second list's place after it. A frame starts at (0x6C00, 0x7200) with ZBUF_2 unmasked (0x12DB20's set-up packet). Not followed:
  XYOFFSET_2 (context 2 parts and 2D keep the default origin; 0x13CDC0 reads its shadow itself), the XYOFFSET_1 and
  ZBUF_2 the off-screen passes' set-ups write (0x13AC88, 0x13B3F0), ZBUF_1 from 0x13AB70. The route's stills with and
  without the ZBUF_2 depth writes differ only by animation phase.
- **Materials** (`sc3_material.cpp`). The register values the builders compute become `Material` fields: blend from
  ALPHA, depth from TEST and ZBUF, alpha test, fog, colour mask, Q. No SC3 draw has a depth write without a test
  (counted: 0 of 2.1 M mesh draws in World Competition).
  A sprite's edges go to the bounds of the pixels the GS fills (integer coordinates in [x0, x1)), so sprites that meet on a half
  pixel, as Kunpaetku Shrine Ruin's 64-pixel backdrop columns do, leave no gap when the picture is drawn larger.

Checked against the PS2Recomp build (`reference/ab`): the route held at the same game frames on both builds, main's
still at n against ours at n-6..n+3, best offset kept. Fight stills: 20.42 to 27.71 dB, against main's own floor of
22.63 to 35.54 dB (two main runs). Contributors found: animation phase (the same tiles as the floor), the water's
scroll phase (8040 to 8360; main against itself 18.7 dB there), sub-pixel fighter edges. The 2D builders that read
the frame have no counterpart in three PCSX2 GS dumps (Tales of Souls character select, stage intro, stage select),
so they are drawn but unchecked.

## Movies

- `sc3_movies.cpp` answers Sofdec at the `mwPly*` level. `mwPlyStartAfs`/`AfsLp` on partition 1 start an FFmpeg
  decoder on `MOVIE.AFS`'s entry, read from the disc image. Full-screen pictures go to `Renderer::setBackdrop`;
  previews go to the 2D builders as RGBA pictures. `mwPlyCreate` 0x3AA698 and `mwPlyDestroy` 0x3AAC38 are C++ slots
  with no decoder, so Sofdec's SFD create path, Timer1 and the IPU are never reached (coverage of 0x3A0000-0x400000:
  826 generated functions reached before, 558 after).
- The clock is the game's frames: a picture every 1001/30000 s of EE time. With a host clock a stall left the
  soundtrack queued while the game moved on, which made the silence after file 4 vary from 3.4 to 4.6 s.
- Measured: file 4, 1051 pictures in 35.10 s (29.95/s), file 0 at 29.98/s. The silence between them is the game's
  own count (scene 0x31: 240 frames, then a 31-frame fade); 4.6 s here, 4.7 to 5.0 s on main.
- FFmpeg needs avformat (mpegps), swresample, swscale, the ADX decoder and the adx/ac3/mpegvideo raw demuxers and
  parsers: without them mpegps cannot probe an SFD's streams. Without FFmpeg every start reports its end.

## Sound

- CRI_ADXI, NUSOUND and SDRDRV are translated from the disc at build time by BozoEngine's `native_irx`
  (`cmake/sc3_audio.cmake`, `scripts/sc3_irx_images.py`) and started by `bozo/sound/sc3_audio_modules.cpp`. Their
  libsd calls go to BozoEngine's native libsd and mixer; there is no LIBSD image. CRI_ADXI is loaded with
  `thpri=39 spucore=2`.
- Fixed on the way (BozoEngine #68): the IOP step could run past an input half when a task's charge had already
  passed it, so one step of about 794 samples covered two halves with no handler. On the route it left 104 and 106
  stale runs of 280-285 samples (left, right); now 0.
- Against the PS2Recomp build, route with no one-shot movies, 11700 frames: 71.3 dB both, per 10 s level median
  0.64 dB, max 4.21 dB, cosine min 0.885, median 0.984. The large windows are alignment (one lag for the whole file).
  Boot with movies: 74.3 dB both, cosine 0.999.
- Not checked: playback on a real device. Test runs use SDL's dummy driver and measure the mixer's output (`--wav`).

## The European release (SCES_533.12)

The PAL disc ("Europe, Australia", v2.00) has the USA disc's files; its ELF's `.text` is 0x5800 bytes longer, its data
moved by varying amounts. The port names the game's addresses, and each disc has its own value for every name.

- `scripts/sc3_region_map.py build SLUS_212.16 SCES_533.12 recomp/pal/address_map.txt` lines the two up. Functions (a
  jal target to the next) match by their bodies with every relocated field masked, unique on both sides first, then
  through the callees the matched ones name, then in order between matched neighbours; PAL reorders some, so one diff
  of the whole `.text` is not enough. The initialised data is diffed word by word with pointers masked; `.sbss` and
  `.bss` take their ranges from the addresses the matched code computes (lui pairs, `$gp` offsets, pointers). 651 of
  8,715 functions differ beyond their place, and a function whose calls or addresses disagree with the map counts as
  changed even when its masked body is equal (callers that PAL sends to another function).
- Checked: the 733 names of `recomp/sc3_symbols.txt` land, through the map, exactly where `bozo_symbolmap.py` finds them
  in SCES_533.12 on its own, `_vfprintf_r` included. Of the 70 patches, 67 hold the same word at the mapped place, two
  were found by the instruction search (PAL scheduled them elsewhere) and one is written by hand
  (`recomp/pal/sc3_patches_reviewed.txt`: PAL keeps the frame clock's count in `$4`).
- `bozo/port/sc3_addresses.txt` is the port's one list of game addresses: a name, its SLUS_212.16 and SCES_533.12
  values, a note on what lives there. The port reads them as `sc3::addr::Name` and calls the game's functions as
  `sc3::fn::Name`, from the `sc3_region.h` the build writes from the disc's column (`sc3_region_map.py header`); the
  override list and the 2D pack's ELF texture files read the same column. `sc3_region_map.py addresses` fills the PAL
  column from the map; a row inside a function PAL changed is read by hand and marked `reviewed` (five are), and
  `tests/test_region_map.py` checks the committed column against the map.
- PAL asks at boot for PAL50 or PAL60 (and counts 30 s down on PAL50). `recomp/pal/sc3_patches_extra.txt` (PAL's own
  patches, which `sc3_region_map.py patches` appends) has the dialog start on the event the port leaves at 0x7FFC: its
  PAL60 choice by default, its first page with `SC3_PAL_DIALOG` or the Game tab's `pal_dialog`. A PAL60 choice ends it
  one frame later, without the "can you see this?" page. The frame pacer, the field a frame with no wait
  of its own takes, and the movie clock follow the field rate BozoEngine's kernel keeps from the game's display set-up:
  50 or 60 game frames a second.
- `SC3_LANGUAGE` (en, fr, de, es, it) sets the OSD language GetOsdConfigParam answers, at `_InitSys`. The launcher's
  settings pass it for the European disc.
- The screen type GetOsdConfigParam answers (bits 1-2) is 16:9 at `_InitSys` with the Game tab's "Start in 16:9"
  (`wide_start`, `SC3_WIDE_START`): the game takes its 16:9 setting from it at boot, and a loaded save's setting
  replaces it.
- Open: PAL's movie copy (0x217E28 in NTSC terms) does more on its early return (a call to 0x128B38's PAL twin, a
  field +0x4C set); the port's override skips the copy when it shows movie pictures itself, PAL's addition with it.
  Nothing missing was seen on the opening movie.

## The Korean release (SCKA_200.59)

The Korean disc (v1.00, NTSC) has the USA disc's files; its ELF's `.text` is 0x5630 bytes longer, its sections laid out
like PAL's (the same `.bss` size). The game is NTSC: 60 frames a second, no field-rate choice, and its menus and text
are Korean whatever the console language, so `SC3_LANGUAGE` is not passed to it.

- `scripts/sc3_region_map.py build SLUS_212.16 SCKA_200.59 recomp/kor/address_map.txt`: 628 of 8,715 functions differ
  beyond their place. The port's address table has a third column for it (`addresses --column kor`); three rows sit in
  functions Korea changed and are marked `reviewed=kor`: the main loop's two returns (the same `sb 0xABD` before the
  calls to 0x3B3908 and 0x1483B0) and ShadowVolumes (its body relocated word for word). PAL's additions to the movie
  copy are not in it: MovieCopy and MovieTaskEnd are in functions the map finds unchanged.
- `recomp/kor/sc3_symbols.txt` is `bozo_symbolmap.py match` on SCKA_200.59 with three lines carried by hand: the match
  puts sceReadlink three words into its prologue (0x444444, the map's 0x444438) and names neither vfprintf nor
  _vfprintf_r (0x435368, 0x4353E0: SCES_533.12's relocated by 0x130). All 733 names of `recomp/sc3_symbols.txt` land,
  through the map, where that file has them. Of the patches, all but the main loop's clock store carry over; that one
  is read by hand (`recomp/kor/sc3_patches_reviewed.txt`: Korea keeps the count in `$4`, as PAL).
- The 2D pack reads the ELF's texture files at the Korean column's ElfTextures. The Korean menus and text draw with no
  change to the port: on the route (booted with a card, 11,700 frames headless) 0 mesh parts lost, 0 2D pages dropped,
  and the same one lost icon draw (0x1280F8, no cause counted) as the USA disc on the same route.
- Saves go to `BKSCKA-20059SC3`; a save state is tagged with `SCKA-20059`, so it does not load into another disc's build.

## The Arcade Edition fan mod (v1.20)

*Soulcalibur III: Arcade Edition* (released as *Definitive Edition* too: the two images are the same file, SHA-1
`9851c479...`) is the USA disc patched: its `SYSTEM.CNF` still boots `SLUS_212.16`, so the build tells it apart by the
ELF's SHA-1 (`0c7e6998...`), not by its name. Of the disc's files only that ELF and `ROOT.OLK` differ.

- The ELF keeps its size and every section where it was: 195 bytes differ, 15 instruction words (call arguments at
  0x18FBAC to 0x19013C, character select's layout constants at 0x1A6738 to 0x1AB098, a branch register at 0x28ED84,
  and at 0x2D8E70 a `jal 0x11B328` replaced by the constant 2.0) and some read-only data (two fighters' names, the
  roster tables at 0x5A4A90 and on). `sc3_region_map.py build` on the two finds every offset +0 and 3 of 8,715
  functions changed beyond their relocated fields.
- None of those words is a port override, a patch of `recomp/sc3_patches.txt` or a row of `sc3_addresses.txt`, so an AE
  build takes the USA disc's recomp inputs and address column unchanged. Its generated code differs from the USA disc's
  only at the mod's instructions.
- `ROOT.OLK` has 48 leaves changed and 161 added (sub-archive 0 goes from 1 leaf to 162). The packs are made from the
  disc as for any other: with the USA disc's packs, about 60 of the mod's leaves are "not the image the pack was made
  from" and their parts are not drawn.
- The game's own code writes its saves to `BASLUS-21216SC3`, as the USA disc's does: an AE build keeps its memory cards
  in `arcade-edition/` in the user folder (`kCardFolder`) and tags its save states `SLUS-21216-AE`, so neither mixes with
  the USA disc's.
- Checked: the route, 11,700 frames headless (0 mesh parts lost, 0 2D pages dropped, the USA disc's one lost icon draw,
  0 device registers touched), and in a window the character select with the mod's extra roster slot. The data-only
  way (the USA disc's code on the mod's ELF and disc) runs the route too, but without the mod's 15 instructions:
  that roster slot is missing.
- Only v1.20 is pinned; a later version is another SHA-1 to check (and to map with `sc3_region_map.py` if its code
  moves).

## Checks and how they are run

- **Headless state.** `sc3-headless --out run.ref` writes BozoEngine's PS2XREF1 record (RAM, scratchpad, calls,
  threads, sound, EE cycles, draws per frame). Two runs of one binary give byte-identical records. Windows and Linux
  give equal records on every field, `draws` included once both link the same FFmpeg configuration (the system
  FFmpeg's x86 assembly rounds movie pictures differently from the kit's).
- **Reference.** `reference/` holds the hashes of the PS2Recomp build's deterministic recordings (boot, menus, fight)
  and the scripts that made and compare them. Game state was compared at five moments aligned by disc reads: the
  renderer's callback, OT group bitmap, VU batch counts and per-player words agree; the attract fighters differ by
  `rand`'s position, the low bits of some matrices by libm.
- **Routes.** The route (`reference/scripts/route_frames.txt`, 11700 frames) and the nine modes (7000 frames each from
  Mode Select) are checked for: no `FAULT`, `LOST 0` mesh parts, 0 dropped 2D pages, `[sc3:acknowledged]` 0, a clean
  exit. Exit loops (3 boots and a route) have 0 aborts since the shutdown order fix (players stopped before the
  renderer goes).
- **Custom Character Creation.** The nine modes only enter Character Creation. `reference/scripts/ccc_check.sh` runs
  `ccc_frames.txt` through its sub-screens headless (the route's checks) and compares seven held stills (the SAVE
  dialog, its prompt, the slot list, the edit screen, the "All" list and its confirmation, the Face tab) with a local
  baseline; the fixed build was checked against PCSX2 on the first six.
- **Windows.** A Windows 11 VM (4 cores, Mesa llvmpipe) ran the cross-built and the kit-built game: game state equal
  to Linux on every frame of the route and the boot, WAVs byte-identical headless, window sound against Linux max
  0.02 to 2.14 dB per 10 s window, stills within Linux's own floor, 12 of 12 exits clean.

## Open

- The fault at 0x117808 (`unhandled device read at 0xfffffffc`, frame 2680 of the route, after preview loops 8 and 9
  start): 4 of 15 runs early in the migration, none in the more than 100 runs logged since. In 0x1177E0 a file with
  entry count 0 and table +0xC 0 gives index -1; the caller is unknown (10+ callers). The next occurrence prints
  `[sc3:frame] 0x1177E0 file ... has no entries` with `ra`.
- The pause menu's fading "HIGH" label: the game pauses one step earlier than main (EE timing).
- `mwPlyPause` does not freeze the picture.
- A chain list missing from the mesh pack places one placeholder where a hit places one per batch: two mesh packs
  that disagree on a chain list would give different RAM. Not seen.
- Not done: a human play session, a real sound device, a real GPU and a gamepad on Windows, widescreen.

## The PS2Recomp build

From 2026-10 to 2026-11-06 the port ran on PS2Recomp (TheBozos fork, last pin 27ebdbc4; SC3 main `da8a761`):

- `recomp/sc3.toml` from `ps2_analyzer` (12,851 functions), a headless Ghidra map and hint lists for pointer-only
  entries; about 12,900 functions recompiled.
- The runtime's emulated EE devices, GS and IOP at first, then step by step: the eight IRX modules recompiled, the
  IOP and SPU2 on the wall clock, the GS drawn through an OpenGL back end, the VU1 and VU0 programs lifted to C++,
  their output drawn without GIF packets, then textures, meshes and the 2D from offline packs.
- Every mode played through with scripted input (Tales of Souls to the credits, Chronicles of the Sword battles,
  World Competition, Soul Arena, Museum, Character Creation, Shop, Options, saves loaded back after a restart), and
  long sessions by a human on 2026-11-01. Fights at 58-60 frames a second on a Ryzen 7 7800X3D.
- What carried over to BozoEngine: the pack converters, the 2D builders' logic, the mesh hooks and skinning, the
  texture keys, the Sofdec answers, the frame-end hooks, the route and its checks. What did not: everything that read
  packets, the GS back end, the VU sandbox and the fork's IOP.

Its code, notes and scripts remain in main's history at `da8a761`; `reference/` describes how its reference runs were
recorded.
