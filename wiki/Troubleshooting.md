# Troubleshooting

`PSX-DS/psx-ds.log` has the log of the last run: most problems show up there. A bug report (the quick bar's bug button) saves it with your settings and the moment's state, ready to attach to an [issue](https://github.com/Gin649/PSX-DS/issues).

## The game list is empty

- **The folder:** PSX-DS lists the folder in **Settings** → **Folders** → **Choose ROM folder** (and its subfolders). The default is `ROMs/psx` on the internal storage.
- **All files access:** without it, PSX-DS can't read folders outside its own. Switch it on in Android's settings → Apps → PSX-DS → Permissions (or Special app access → All files access).
- **The file types:** `.chd`, `.cue`, `.pbp`, `.m3u`, `.iso`, `.img`, `.ecm`, `.mds`. A `.bin` alone isn't listed: it needs its `.cue`.
- **Games shown:** the button at the top of the list says **All games**, **Recent** or **Second screen**; Recent and Second screen show only some games.

## A game doesn't start, or stops at a black screen

- **The BIOS:** most games need a real PS1 BIOS. Put one (such as `scph5501.bin`) in the first ROM folder, or choose its folder in **Settings** → **Folders** → **Choose BIOS folder**. The log says which BIOS was used; "No BIOS" means the built-in OpenBIOS, which many games don't start with.
- **A `.cue` without its `.bin`:** the `.bin` files must be next to the `.cue`, with the names the `.cue` gives. Converting the game to `.chd` (one file a disc) avoids this.
- **Started from a launcher:** see [[Launching from Android frontends]] and `PSX-DS/launch.log`.

## The game asks for the next disc

Use **Swap Disc** in the pause menu. It only works for games set up as an `.m3u` list or a multi-disc `.pbp` (see [Playing](Playing#several-discs)); "One Disc" means PSX-DS was given a single disc.

## Buttons

- **A button does nothing in a game, or the wrong thing:** check **Settings** → **Controls** (for all games, and the pause menu's Controls page for this game). For a controller PSX-DS doesn't know, use **Map buttons**.
- **The analog sticks do nothing:** the game may not use them, or analog mode is off: with **DualShock, analog by combo**, press L1 + R1 + L3 + R3. With **Digital pad**, there are no sticks.
- **A game behaves oddly with a DualShock** (some early games): set **Controller** to **DualShock, analog by combo** or **Digital pad**.

## Speed and sound

- **Stutter:** try **Frame buffer** on, and **Match display rate**. The log lists slow frames.
- **Crackling sound:** raise **Sound delay** (Settings → Speed and sound), or set **Map refresh** longer for games with a second screen.

## The second screen is empty

A game shows something there once you've recorded the screen it should show (pause menu → Second screen → **Record the map or menu button**; see Playing). **Second screen** must be on (Settings → Second screen).
