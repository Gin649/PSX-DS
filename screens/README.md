# Built-in second screens

Each game's second-screen setup that ships with PSX-DS, by disc ID, as made
on a device (they're copied from `PSX-DS/screens/` there):

- `<disc ID>.txt`: the recorded map or menu button (pause menu → Second
  screen → Record the map or menu button)
- `<disc ID>-hud.txt`: the HUD pieces and where they go (Pick HUD pieces)

Every build puts these in the app (`tools/embed_screens.py` makes
`src/screens_data.c`). A player's own file in `PSX-DS/screens/` is used in
place of the built-in one.
