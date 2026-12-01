# Android notes (for sessions)

PSX-DS is Android only (the desktop build is for development). This page is
what a session needs that CLAUDE.md doesn't say.

## Build

- GitHub Actions: `.github/workflows/android.yml` runs `scripts/build-android.sh`
  on pushes to `psx`, `android` and `dev`; the APK is the run's artifact
  (`psx-ds-v<VERSION>-android`). Debug-signed until release signing secrets
  (`PSXDS_KEYSTORE*`) are set in the repo.
- The script builds SwanStation (pinned in `scripts/deps.sh`) and SDL2, packs
  two copies of the core (`libswan_a.so`, `libswan_b.so`, own sonames) as
  jniLibs, unpacked to `nativeLibraryDir` (`useLegacyPackaging`), and the app's
  `libmain.so` (`android/app/src/main/cpp/CMakeLists.txt`: the same sources as
  the desktop build plus `src/android.c`).

## Code

- `src/android.c`: JNI glue (folders, the folder picker, the RetroAchievements
  sign-in box, display ids, `android_core_setup`, which points `emu.c` at the
  two core copies).
- `src/esde.c`: PSX-DS in ES-DE's `psx` system (Settings > PSX-DS in ES-DE).
- Java (`android/app/src/main/java/io/github/gin649/psxds/`): `PsxDsActivity`
  (SDL's activity), `PsxDsHereActivity`, `LauncherActivity` (frontends'
  intents: see wiki/Launching-from-Android-frontends.md; `launch.log`).
- Screens: the game list and menus on the bottom screen, the game on the top
  (Settings > Screens > Swap). HOME is Android's: the pause menu opens with
  SELECT + START or BACK, and BACK is the default hotkey button.

## Device

- AYN Thor (the owner's): Android 13, Snapdragon 8 Gen 2, 1920x1080 top screen
  over a 1240x1080 bottom one. Checked with Gin649/ps1-dualcore-test: two
  SwanStation copies, a state copied each second, 0 late frames over 25,000
  frames, fast memory LUT best (the default now).

## For the next release

Player-facing changes go in CHANGELOG.md's open section.
