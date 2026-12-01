# Settings

Open **Settings** in the game list (tap it, top right, or press **SELECT**). Settings there are for every game. The pause menu's pages change the same settings for the game you're playing only (there, **Square** on a setting sets it for all games, and **Triangle** undoes this game's own value).

Every setting can also be written in `PSX-DS/psx-ds.cfg` as a `key = value` line (the key is in brackets below).

## Games

| Setting | What it does |
|---|---|
| Games shown (`game_list`) | **All games**, **Recent** (the games you've played, newest first) or **Second screen** (only games with second-screen support). The button at the top of the game list switches too. |
| Game names (`name_tags`) | Shows or hides tags in file names, like (USA) or (En,Fr,De). |
| Save on quit (`save_on_quit`) | Closing a game saves where you are. |
| Auto-load (`auto_load`) | Starting a game picks up where you closed it. |
| Custom logos (`custom_logos`) | Your own logo images (in `PSX-DS/logos/`) on the second screen. |

## Display

| Setting | What it does |
|---|---|
| Game screen scale (`scale`) | How the game's picture fills its screen. |
| Second screen scale (`map_scale`) | How the map or logo fills its screen. |
| Shader (`shader`) | **Sharp pixels** (the picture as it is), **Smooth** (softened scaling), **CRT scanlines** (dark lines between the rows, like a TV), **CRT shadow mask** (scanlines and a TV's colour dots) or **Composite** (the soft, blended look of an AV cable). |
| Shader strength (`lcd_strength`) | How strong the scanlines, shadow mask and composite look are. |
| Light/dark mode (`theme`) | The menus' buttons: dark grey or light grey. |
| Color (`accent`) | The menus' colours. **PlayStation** (the default): charcoal and slate, with Cross's blue for what's selected. |

## Screens

| Setting | What it does |
|---|---|
| Screens (`swap`) | Which screen the game is on. |
| Screen shapes (`screen_match`) | Only when your two screens differ in shape, as on the Thor: keep each screen's own shape, or match them. *Experimental.* |
| Screen placement (`screen_placement`) | Pictures in the middle of their screens, or close together across the gap. |
| Overlays (`overlays`) | PSX-DS's generated bezel, your own PNGs, or none, round the picture (see [[Overlays]]). |
| Overlays on (`overlay_screens`) | Which screens have them. |
| Bezel logo (`bezel_logo`) | The PSX-DS logo in the generated bezel. |
| Top / Bottom screen brightness (`brightness_top`, `brightness_bottom`) | Darkens a screen in PSX-DS only. |

## Controls

| Setting | What it does |
|---|---|
| Controller (`pad_type`) | **DualShock** (both sticks, analog on from the start), **DualShock, analog by combo** (L1 + R1 + L3 + R3 switches analog on and off, for games that don't like it), or **Digital pad** (the first PlayStation pad). Takes effect when a game starts. |
| Left stick as D-pad (`left_stick_dpad`) | The left stick also presses the D-pad, for games without analog control. |
| Confirm button (`ab_swap`) | The button that selects in PSX-DS's menus: **Cross**, or **Circle** (the Japanese way). Games keep their own. |
| Each button (`button_right`, `button_bottom`, `button_top`, `button_left`, `button_l`, `button_r`, `button_l2`, `button_r2`, `button_l3`, `button_r3`, `button_dpad_…`) | What that button gives the game: any PlayStation button, Turbo Circle, Turbo Cross, or nothing. |
| Turbo speed (`turbo_rate`) | How fast the turbo buttons press. |
| Map buttons | For a controller PSX-DS doesn't know, or a button that does the wrong thing: press each button as it asks. |
| Hotkeys | The shortcuts: the hotkey button held with another (see [Playing](Playing#hotkeys)). |

## Speed and sound

| Setting | What it does |
|---|---|
| Show FPS (`show_fps`) | Frames a second, above the game. |
| Match display rate (`match_display`) | Runs at the display's rate: no small regular stutter. |
| Frame buffer (`frame_buffer`) | Smoother, with one frame more input delay. |
| Fast forward (`fast_forward`) | Hold the hotkey button and R2 to play faster, at this speed. |
| Sound delay (`audio_latency`) | Raise it if the sound crackles. |

## Second screen

| Setting | What it does |
|---|---|
| Record the map or menu button | (Pause menu only.) Records the buttons that open the game's map or menu; see Playing. |
| Forget the recorded screen | (Pause menu only.) Takes the recorded screen away. |
| Second screen (`map`) | Off: every game plays on one screen. |
| Game stats (`stats`) | Where the HUD pieces (see Playing) or the stats go: **Under the map**, **Over the map** (over its bottom edge; also where there's no room under it) or **Off**: money, health, lives and such, for the games PSX-DS knows (about 1,000, from libretro's cheat lists). Set it for one game in the pause menu. |
| Map refresh (`map_interval`) | How often the map is brought up to date. Shorter can make the sound crackle on a slow device. |

## Folders (Android)

Under **Settings** → **Folders**: the ROM folder, the **BIOS folder** (`bios_dir`; empty: the first ROM folder), the memory card folder and type, and PSX-DS's own folder. See [[Install on Android]].
