PSX-DS is made for the **AYN Thor** (Android 13), and works on other Android handhelds whose second screen Android shows as a second display. On a one-screen device it runs, but there's nowhere to put the second screen.

## Install

1. Download the latest `psx-ds-v…-android.apk` from the [Releases page](https://github.com/Gin649/PSX-DS/releases) (test builds: the newest green **Android** run on the [Actions page](https://github.com/Gin649/PSX-DS/actions), under **Artifacts**).
2. Open it on the device and install it. Android asks once to allow installing from your file manager or browser; allow it.
3. Open **PSX-DS**. The first time, it explains why it needs **All files access**; tap **Continue**, switch it on for PSX-DS on Android's settings page, and go back. It needs this to read your games from any folder (an SD card included) and to keep its files where you can reach them.
4. Put your games in **`ROMs/psx`** on the internal storage (subfolders are fine), or choose another folder: in the game list, **Settings** (tap it, top right, or press **SELECT**) → **Folders** → **Choose ROM folder**. On the Thor with an ES-DE layout, that's something like `/storage/XXXX-XXXX/ROMs/psx`.
5. Add a **PS1 BIOS** (see below).

PS1 games come as disc images: `.chd` (one file a disc, the easiest), `.cue` with its `.bin` files beside it, `.pbp`, `.iso`, `.img`, `.ecm` or `.mds`. A game on several discs plays best as an **`.m3u`** list (a text file naming each disc's file, one a line) or a multi-disc `.pbp`: then **Swap Disc** in the pause menu changes discs.

**Updating:** in the game list, **Settings** → **Updates** → **Check now**, then **Update now**: PSX-DS downloads the new APK and Android asks you to confirm installing it. Or install the new APK over the old one by hand. Everything is kept either way, as long as both are signed with the same key.

## The BIOS

Most PS1 games need the PlayStation's BIOS, copied from your own console. PSX-DS looks for it in the **first ROM folder**, or in the folder chosen with **Settings** → **Folders** → **Choose BIOS folder** (RetroArch's `system` folder works). Any PS1 BIOS file works; `scph5501.bin` (North America), `scph5502.bin` (Europe) and `scph5500.bin` (Japan) are the usual ones. Without one, SwanStation's built-in OpenBIOS is used: some games start with it, many don't.

## Screens and buttons

The game plays on the top screen. The second screen, the pause menu and the game list are on the bottom touchscreen. The pause menu's **Swap Screens** swaps them. **L3** (press the left stick) brings up the quick bar.

Android keeps HOME for itself, so the pause menu opens with:
- **SELECT + START** pressed together (the game doesn't see the pair), or
- **BACK**.

See [[Playing]] for the rest.

## The PSX-DS folder

Everything except the memory cards lives in a **`PSX-DS`** folder on the internal storage:

| Path | What |
|---|---|
| `PSX-DS/states/` | save states, resume points, menu settings (`prefs.cfg`), the game list's settings (`library.cfg`), recently played games, the RetroAchievements sign-in |
| `PSX-DS/cheats/` | your RetroArch `.cht` cheat files (subfolders are fine) |
| `PSX-DS/overlays/` | your own overlay PNGs (see [[Overlays]]) |
| `PSX-DS/logos/` | your own logo images, shown on the second screen |
| `PSX-DS/screens/` | the map or menu screens you recorded, one file a game (see [[Playing]]) |
| `PSX-DS/screenshots/` | Take Screenshot's PNGs |
| `PSX-DS/bug-reports/` | bug reports from the quick bar's bug button |
| `PSX-DS/psx-ds.cfg` | optional: settings from [[Settings]] (create it; only the lines you want to change) |
| `PSX-DS/psx-ds.log` | the log of the last run |
| `PSX-DS/launch.log` | what launchers sent when they started PSX-DS (see [[Launching from Android frontends]]) |

Memory cards are kept next to the games by default (`.sav`), so other emulators can use them. **Settings** → **Folders** can keep them in a folder of their own instead.

Without All files access, these are kept in the app's own folder (`Android/data/io.github.gin649.psxds/files`), which other apps (and you, on newer Android) can't open.

## Game list settings

**Settings** in the game list (tap it, or **SELECT**) has, besides the settings pages (see [[Settings]]):
- **Folders**:
  - **Choose ROM folder**: the folder PSX-DS lists (Android's folder picker).
  - **Choose BIOS folder**: where the PS1 BIOS is (empty: the first ROM folder).
  - **Choose memory card folder**: keep memory cards in a folder of their own instead of next to the games (**Keep memory cards next to the games** goes back). A game's memory card from next to it is copied there the first time you play it.
  - **Memory cards: .sav / .srm (RetroArch's)**: `.srm` is the type RetroArch's PS1 cores use. To share memory cards with RetroArch, choose `.srm` and RetroArch's saves folder.
  - **Choose PSX-DS folder**: where the `PSX-DS` folder itself goes. Close PSX-DS and open it again: everything moves there before the game list opens. Needs All files access.
- **RetroAchievements: Sign In / Sign Out**: sign in with your retroachievements.org username and password. PSX-DS keeps a sign-in token, not the password.
- **PSX-DS in ES-DE**: see [[Launching from Android frontends]].
- **Updates**: check for a new version and install it.

## Known limits

- **Coming back from the home screen** (*experimental*): leaving PSX-DS saves the game's resume point (Android may close apps in the background). Coming back, the game should be paused with the menu open.
- **Picture:** SwanStation's software renderer, at the PS1's own resolution, scaled up. Upscaling with the GPU renderer is planned.
- **Rewind** isn't there yet.
