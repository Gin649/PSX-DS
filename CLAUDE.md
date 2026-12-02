# PSX-DS: notes for Claude sessions

PSX-DS is a PlayStation emulator for dual-screen Android handhelds (first
target: the AYN Thor). Android only: the owner has no Linux handheld, so the
ROCKNIX / BananaOS / Stock Linux ports were removed (Dec 1, 2026). The
desktop build stays, for development and headless tests only. It's a fork
of kyannon's GBA DS (https://github.com/kyannon/gba-ds), with mGBA replaced by
SwanStation (libretro, GPL-3.0). The owner is Gin649; the repo is
Gin649/PSX-DS. Keep the credit to GBA DS / kyannon in the README, the
changelog and the app's licence notes (GPL-3.0 requires it); everything else
of GBA DS's name is gone.

## How it works

- The BIOS folder: Settings > Folders > Choose BIOS folder (`bios_dir`,
  kept in library.cfg; empty: the first ROM folder).
- `src/emu.c` hosts SwanStation through libretro: the same functions GBA DS's
  mGBA wrapper had. A libretro core keeps its state in globals, so each open
  game (the game, the hidden copy) gets its own copy of the core library:
  Android ships two (`libswan_a.so`, `libswan_b.so`, each with its own soname,
  `scripts/set_soname.py`), passed with `emu_set_core_paths`; on the desktop
  build `PSXDS_CORE` names one library, copied to a temp file per copy. Checked on
  the Thor (Gin649/ps1-dualcore-test): two copies, a state copied every
  second, 0 late frames, fast memory LUT best.
- Every PS1 frame is scaled into a fixed SCREEN_W x SCREEN_H (640x480)
  picture. PS1 RAM is read at 0x00/0x80/0xA0 + offset (2 MB). The GBA's video
  hardware functions (sprite rules, layers, HUD split, VRAM, OAM) are no-ops,
  kept until the code that calls them is reworked.
- `src/profiles.c` is the second-screen engine; its game table is empty.
  Games are added one at a time, by disc ID (`emu.gameCode`, such as
  SLUS-00067: `src/discid.c` reads SYSTEM.CNF's BOOT line from .cue/.bin/.iso,
  .chd (SwanStation's libchdr), .pbp and .m3u; `make test-discid`;
  `psx-ds --supported GAME` prints it). Players record their own screens
  (pause menu > Second screen > Record the map or menu button: game.c rec_*):
  `screens/<ID>.txt` beside the state dir (PSX-DS/screens) (`open = frames:keys ...`, `wait = N`),
  read by profile_find after the built-in table (MapProfile.recorded).
- Game stats (`stats` setting; game.c draw_stats): `src/stats_data.c`, made by
  `tools/make_stats.py LIBRETRO_DATABASE` (a sparse checkout of libretro/libretro-database:
  `cht/Sony - PlayStation`, `metadat/redump`) from cheats named "Infinite X" that write one
  address, keyed by disc ID; CC BY-SA 4.0 (credited in the licence notes).
- HUD pieces (game.c hud_*, draw_hud_pieces, the picker draw_hud_pick): boxes of the
  game's 640x480 picture copied live from gameTex (ui_image_part) to the second screen;
  `screens/<ID>-hud.txt` (`hud = x,y,w,h ...`). The HUD is taken off the top screen by a
  SwanStation patch (`patches/swanstation-psxds.patch`, applied by scripts/deps.sh
  fetch_swanstation; src/core/psxds_hud.*): a primitive drawn wholly inside a box (software
  renderer) goes to a HUD layer and what it covered is put back; emu_hud_set / emu.hudFb,
  game.c hud_apply, hudLayerTex. Pick HUD pieces suggests boxes (hud_suggest: a copy runs
  100 frames listing primitives, psxds_prims; steady small ones in the last third of a
  frame, grouped). The desktop test core: deps/swanstation/build-host (patched).
- Creator mode (`creator = 1` in psx-ds.cfg; docs/CREATING.md): only then the setup rows
  (Find screens for me: game.c find_*, Record, Forget, Pick HUD pieces) and PSX-DS/screens
  files are read (profile_user_creator); players get only the built-in ones.
- Built-in setups for all players: `screens/*.txt` in the repo (the owner's files from
  PSX-DS/screens on the Thor), embedded by tools/embed_screens.py into src/screens_data.c
  (Makefile and build-android.sh run it); profile_user_open reads the creator's file, else
  the built-in one. The HUD file's `place = under|over` is the game's default placement.
- RetroAchievements (src/ra.c, rcheevos v12.5.0 in third_party, with rhash's disc hashing):
  rc_hash_generate_from_file(RC_CONSOLE_PLAYSTATION), CHDs through discid.c's disc_open
  (a custom cdreader); memory 0x000000-0x1FFFFF main RAM. Hardcore: `ra_hardcore` blocks
  game.c state_load and cheats.
- Keys: K_A right (Circle), K_B bottom (Cross), K_X top (Triangle), K_Y left
  (Square), L/R, L2/R2, L3/R3.

## Working

- Work on a branch (`psx` for now); the owner tests builds on the Thor.
- Desktop build: SDL2 in `deps/sdl-host`, SwanStation built with CMake,
  then `make`. Headless run: `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
  PSXDS_WINDOW=1024x1536 PSXDS_CORE=... build/host/psx-ds --state-dir=DIR
  --input-script=SCRIPT GAME` (script lines `TICK SHOT:file.bmp`, `TICK QUIT`).
  Without a BIOS, OpenBIOS runs (its spinning cube).
- Android: GitHub Actions (`.github/workflows/android.yml`), APK in the run's
  artifacts.
- Commit messages end with the Co-Authored-By / Claude-Session trailers the
  session gives.
