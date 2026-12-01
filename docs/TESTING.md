# Testing (for sessions)

The owner tests every APK on the AYN Thor. In a session, the desktop build
runs the app without a screen:

    scripts/setup-host.sh        # once: SwanStation and SDL2 into deps/
    make
    SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy PSXDS_WINDOW=1024x1536 \
    PSXDS_CORE=deps/swanstation/build-host/swanstation_libretro.so \
    LD_LIBRARY_PATH=deps/sdl-host/lib \
    build/host/psx-ds --state-dir=DIR --quick_bar_hint=0 --input-script=SCRIPT [GAME]

Script lines: `TICK BUTTONS` (CROSS, CIRCLE, TRIANGLE, SQUARE, L1, R1, L2, R2,
START, SELECT, UP..., HOME; `-` for none; `+` joins), `TICK SHOT:file.bmp`
(both screens), `TICK TAP:x,y` and `TICK SWIPE:x0,y0,x1,y1` (fractions of the
window), `TICK QUIT`. Without a game the game list opens (`--rom_dir=DIR`).
Without a BIOS, SwanStation's OpenBIOS runs (its spinning cube), which is
enough to check menus, shaders and states. Look at the screenshots (Pillow
to PNG, then Read) before sending a build.

`build/host/harness GAME OUTDIR SCRIPT` (`make tools`) drives the core frame
by frame: `wait N`, `hold BUTTONS N`, `shot NAME`, `peek ADDR LEN`,
`poke ADDR LEN VAL`, `dumpram NAME` (the 2 MB of PS1 RAM), `save/load NAME`;
`tools/ramdiff.py` compares RAM dumps, for finding a game's addresses.
