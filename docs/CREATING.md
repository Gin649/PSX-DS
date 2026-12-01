# Making a game's second screen (creator mode)

The second screens ship with PSX-DS: every player gets the same setup for a
game, made by the owner on the Thor. Players can't change them.

## Turn creator mode on

Add a line to `PSX-DS/psx-ds.cfg` on the device (make the file if it isn't
there), then restart PSX-DS:

    creator = 1

The pause menu's **Second screen** page (the pin) then has the setup rows, and
PSX-DS reads your own files in `PSX-DS/screens/` before the built-in ones.

## Set up a game

Play to normal gameplay (out of the intro, in control of the character),
then in the pause menu, Second screen:

1. **Find screens for me**: a hidden copy of the game tries the usual buttons
   (START, SELECT, the face buttons, the shoulders, and START or SELECT then
   another) from this moment and shows every menu that opened. Tap the map or
   pause menu. If it finds nothing, use **Record the map or menu button**:
   press the buttons yourself, then open the pause menu again.
2. **Pick HUD pieces**: PSX-DS suggests boxes (the pieces the game draws last,
   at the same place every frame, while you stand still); check them, Undo or
   Clear to change, drag your own (up to 4). Done takes the HUD off the game's
   screen: everything the game draws wholly inside a box goes to the second
   screen instead. A box should hold only HUD: anything of the game's world
   drawn wholly inside it goes too.
3. **Game stats**: where the pieces go for this game (Under the map, Over the
   map); it's saved with them when you press Done in Pick HUD pieces.
4. Play a little: check the second screen updates and shows the right thing
   in a few places (a town, a dungeon, a boss).

## Ship it

The game's files are in `PSX-DS/screens/`: `<disc ID>.txt` (the screen) and
`<disc ID>-hud.txt` (the HUD pieces). Put them in the repository's
`screens/` folder on the `psx` branch (GitHub's "Add file > Upload files", or
send them to a Claude session); the next build has them for every player.
