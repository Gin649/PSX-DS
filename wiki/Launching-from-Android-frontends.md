On Android, launchers ("frontends") can start PSX-DS straight into a game. PSX-DS then skips its game list, and **Close PSX-DS** in the pause menu goes back to the launcher. Starting another game from the launcher while PSX-DS is open saves the current game's resume point and switches.

All launchers do the same thing underneath: they send Android an *intent* naming PSX-DS's launch activity and the game.

| | |
|---|---|
| Package | `io.github.gin649.psxds` |
| Activity | `io.github.gin649.psxds.LauncherActivity` (short form `.LauncherActivity`) |
| Action | `android.intent.action.VIEW` (or none) |
| Game | the intent's data (`file://` or `content://` URI), **or** an extra named `rom` (a path or URI) |

**Prefer a path** (`-e rom {file.path}`, or `%EXTRA_rom%=%ROM%` in ES-DE) wherever a launcher offers it. A `.cue` game needs its `.bin` files beside it, and an `.m3u` needs its discs: PSX-DS can only find them from a real path.

## ES-DE

In PSX-DS's game list, open **Settings** and switch on **PSX-DS in ES-DE**. Then quit ES-DE and open it again: PlayStation games start in PSX-DS.

ES-DE keeps its other emulators in the list. To use another one for a game, open the game's metadata editor, then **Alternative emulator**.

The row is there when PSX-DS finds ES-DE's folder (`ES-DE` on the internal storage or an SD card). It puts PSX-DS into two files in `ES-DE/custom_systems`:

- `es_find_rules.xml`: where to find PSX-DS.
- `es_systems.xml`: **PSX-DS (Standalone)** first in the `psx` system's list of emulators. If you already have your own `psx` system there, PSX-DS is added to it; if not, PSX-DS adds a copy of ES-DE's own `psx` system.

Switching it off takes out only what PSX-DS added.

### By hand

Put this in `ES-DE/custom_systems/es_find_rules.xml` (with `<ruleList>` around the entry):

```xml
<emulator name="PSX-DS">
    <!-- PlayStation, dual screen: PSX-DS -->
    <rule type="androidpackage">
        <entry>io.github.gin649.psxds/.LauncherActivity</entry>
    </rule>
</emulator>
```

In `ES-DE/custom_systems/es_systems.xml`, copy the `psx` system from ES-DE's bundled `es_systems.xml` and add this as its first `<command>` (the first is the default):

```xml
<command label="PSX-DS (Standalone)">%EMULATOR_PSX-DS% %ACTIVITY_CLEAR_TASK% %ACTIVITY_CLEAR_TOP% %EXTRA_rom%=%ROM%</command>
```

## Daijisho

In Daijisho, open the **PlayStation** platform's settings and add a player:

| Field | Value |
|---|---|
| Name | `PSX-DS` |
| Package | `io.github.gin649.psxds` |
| Activity | `.LauncherActivity` |
| Arguments | `-e rom {file.path}` |

## Game Log Tracker DS Launcher, and other launchers

Any launcher that lets you set a package, activity and extras works: start `io.github.gin649.psxds/.LauncherActivity` with the extra `rom` set to the game's path.

PSX-DS accepts the game in any of these ways (in this order):

1. **An extra** with the game's path, or a `file://` / `content://` URI. Accepted names: `rom` (preferred), `ROM`, `Rom`, `path`, `PATH`, `file`, `FILE`, `romPath`, `GamePath`, `bootPath`, `BootPath`, `uri`, `URI`, `romUri`, `filePath`, `file_path`, `rom_path`, `gamePath`, `game`.
2. **The intent's data**: a `file://` or `content://` URI.
3. **ClipData**: the first item's URI.

A `content://` URI from Android's own storage provider is turned back into a plain path, which works with All files access. A URI from another app's provider is copied into the app's own storage first, which takes a while for a disc image, and a `.cue` or `.m3u` copied that way loses its other files: use a path instead.

**Testing with adb:**

```sh
adb shell am start -n io.github.gin649.psxds/.LauncherActivity --es rom "/storage/emulated/0/ROMs/psx/Castlevania - Symphony of the Night (USA).chd"
```

## When a launch doesn't work

PSX-DS writes every launch request to **`PSX-DS/launch.log`**: the action, data, extras and ClipData it received, then the game it worked out from them (or that it found none). After a failed launch:

- `action=null data=null` and no extras: the launcher didn't say which game. Set its arguments as above.
- a `content://…` data URI followed by an error: the launcher's storage provider didn't let PSX-DS read the file. Use a path extra (`-e rom {file.path}`).
- the game was found but nothing appears: see `PSX-DS/psx-ds.log` and [[Troubleshooting]].
