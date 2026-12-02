# Changelog

## v0.1.0 (not yet released)

- PSX-DS: a PlayStation fork of GBA DS by kyannon. SwanStation replaces mGBA, and everything specific to Game Boy Advance games (their second-screen profiles, logos, dump lists, patches list, tests and tools) is removed.
- PS1 disc images (.cue, .chd, .pbp, .m3u and others) show in the game list; save states, memory cards, cheats and sound work.
- Controls for a PlayStation pad: every button reaches the game by position (Circle right, Cross bottom, Triangle top, Square left, L1/R1, L2/R2, L3/R3), each one remappable in Settings > Controls.
- A DualShock with both analog sticks (Settings > Controls > Controller): analog on from the start, or switched with L1 + R1 + L3 + R3 for games that don't like it, or the first digital pad.
- Menus: Cross selects and Circle goes back (Confirm button: Circle, for the Japanese way). Button prompts and menu text show PlayStation buttons.
- Second screens set up per game and built into PSX-DS, the same for every player: the game's map or menu (from a hidden copy of the game) and its own HUD pieces, live, taken off the game's screen so it's a true two-screen game (SwanStation is patched for this: the HUD is drawn to a layer of its own).
- Creator mode (`creator = 1` in psx-ds.cfg, docs/CREATING.md) for making them: **Find screens for me** (a hidden copy tries the usual buttons and shows every menu that opens), **Record the map or menu button**, **Pick HUD pieces** (which suggests the boxes: the pieces the game draws last, at the same place every frame).
- Game stats on the second screen: money, health, lives and such for about 1,000 games, read from the game as it plays (where to look comes from libretro's cheat lists, CC BY-SA 4.0). Settings > Second screen > Game stats: under the map, over it, or off, for each game or all games.
- RetroAchievements for PS1 games: the game is found from its disc as RetroArch does (`.cue`/`.bin`, `.chd`, `.iso`, `.m3u`), achievements watch the PS1's memory, and **Achievements: hardcore** (Settings → Games) turns on hardcore mode (no save-state loads, no cheats).
- PSX-DS reads each disc's ID (such as SLUS-00067) from .cue, .bin, .iso, .chd, .pbp and .m3u files, so settings, cheats and (soon) second screens can be per game.
- Android only: the ROCKNIX, BananaOS and Linux ports are removed (the desktop build stays, for development).
- The BIOS folder is chosen in Settings > Folders > Choose BIOS folder (it was the first game folder, or the settings file).
- The wiki and help pages are rewritten for PS1 games on Android. Rewind and pinball rows are gone from the menus until they work.
- Fast forward and rewind: the hotkey button with R2 / L2, so L2 and R2 alone are the game's. The left stick no longer works as the D-pad unless that's switched on.

Known issues:
- No game has its second screen yet; the second screen shows nothing for now.
- Rewind is off (a PS1 state is 11 MB: it needs a different design).

GBA DS's own history: https://github.com/kyannon/gba-ds/blob/main/CHANGELOG.md
