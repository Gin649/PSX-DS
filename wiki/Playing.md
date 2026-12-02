# Playing

## The two screens

The game plays on the top screen, as on a TV. The bottom screen shows the game's own map or menu for games with second-screen support (see [[Supported games]]): PSX-DS keeps a hidden second copy of the game a moment behind yours, opens the map there and copies the picture over, so your game is never paused or touched. Other games show their logo, or nothing.

**Swap Screens** (pause menu, or the hotkey button + Square) puts the game on the bottom screen instead.

## Buttons

PSX-DS gives the game a **DualShock** by default: every button by position, and both analog sticks.

| On the device | In the game |
|---|---|
| Right face button | Circle |
| Bottom face button | Cross |
| Top face button | Triangle |
| Left face button | Square |
| L1 / R1, L2 / R2 | L1 / R1, L2 / R2 |
| Pressing the sticks | L3 / R3 |
| Left and right sticks | the DualShock's sticks |
| START / SELECT | Start / Select |

Some older games don't like a DualShock in analog mode: set **Settings** → **Controls** → **Controller** to **DualShock, analog by combo** (L1 + R1 + L3 + R3 switches analog on and off, like the pad's Analog button) or **Digital pad**. Every button can be given another in **Settings** → **Controls**, for all games or just one.

In PSX-DS's own menus, **Cross** selects and **Circle** goes back (**Confirm button** in Settings → Controls makes it the Japanese way round).

## The pause menu

**SELECT + START** together, or **BACK**, opens it. Its pages, along the top (L1 / R1 to switch):

- **Game** (the disc): Resume, Restart Game, Save State / Load State and the slot, Cheats, **Swap Disc**, Take Screenshot, Submit a Bug Report, Close Game, Close PSX-DS.
- **Display**: scale and the shader (Sharp pixels, Smooth, CRT scanlines, CRT shadow mask, Composite).
- **Screens**: Swap Screens, the overlays, screen shapes and placement.
- **Controls**: the buttons, as in Settings.
- **Speed**: fast forward, Show FPS, Match Display Rate, Frame Buffer.
- **Second screen** (the pin): the second screen on or off, **Game stats** and **Map refresh**.

Changes made here are for the game you're playing; Settings in the game list sets them for all games.

## The second screen

Games with second-screen support show their own map or menu there, brought up to date every second from a hidden copy of the game (your game isn't paused or touched), and the game's own HUD (health bars, counters), live, taken off the game's screen. Each game's setup is built into PSX-DS (see [[Supported games]]).

## Game stats

For about 1,000 games, the second screen also shows a few of the game's numbers (money, health, lives, time...), read from the game as you play. Where each game keeps them comes from libretro's cheat lists, so some may be wrong or missing. **Game stats** on the pause menu's Second screen page puts them under the map, over its bottom edge, or turns them off, for this game or all games.

## The quick bar

**L3**, or a swipe up from the bottom edge of the bottom screen, brings up the quick bar: save state, load state, settings, bug report and close. The pin keeps it up.

## Hotkeys

Hold the **hotkey button** (BACK by default) and press:

| | |
|---|---|
| START | close the game |
| R1 / L1 | save state / load state |
| Triangle | the quick bar |
| Square | swap screens |
| Circle | the next shader |
| R2 (held) | fast forward |

**Settings** → **Controls** → **Hotkeys** changes them.

## Save states and memory cards

**Save State** keeps the moment in one of ten slots (0–9: L1 / R1 on the slot row picks one). With **Save on quit** on, closing a game saves where you are, and **Auto-load** picks up from there next time.

The game's own saves go on its memory card: a `.sav` file next to the game (or `.srm`, RetroArch's type, or in a folder of their own: **Settings** → **Folders**). Save in the game as usual; the card is written when you leave the game.

## Several discs

For a game on several discs, use an **`.m3u`** list or a multi-disc `.pbp`. When the game asks for the next disc, open the pause menu and choose **Swap Disc**: the next disc goes in, as if you'd opened the PlayStation's lid. It shows which disc is in ("Swap Disc: 2 of 3"); after the last it goes back to the first.

An `.m3u` is a text file next to the discs, naming one disc's file a line:

```
Final Fantasy VII (USA) (Disc 1).chd
Final Fantasy VII (USA) (Disc 2).chd
Final Fantasy VII (USA) (Disc 3).chd
```

## Cheats

Put RetroArch `.cht` files in `PSX-DS/cheats/`, named like the game (`Castlevania - Symphony of the Night (USA).cht` for `Castlevania - Symphony of the Night (USA).cue`). In the pause menu, **Cheats** lists them; switch each on or off. GameShark codes (`XXXXXXXX YYYY`) work as they are.

## RetroAchievements

Sign in under the game list's **Settings** (RetroAchievements: Sign In). PSX-DS finds a game's achievements from its disc, as RetroArch does, for `.cue`/`.bin`, `.chd`, `.iso` and `.m3u` files (not `.pbp`). Unlocks pop up on the second screen; the pause menu lists them.

**Achievements: hardcore** (Settings → Games) plays in RetroAchievements' hardcore mode: save states can't be loaded (memory-card saves still work) and cheats are off while you play.

## Bug reports

The quick bar's bug button, or **Submit a Bug Report** in the pause menu, saves a zip in `PSX-DS/bug-reports/` with the log, the settings and the moment's save state. Attach it to an [issue](https://github.com/Gin649/PSX-DS/issues) with a line on what went wrong.
