# Silent Hill PC on Windows

**Silent Hill PC 0.1.1** — one launcher for Silent Hill 1, 2, 3 and 4. By phoenixd123.

This folder is the launcher only. No game files are in it.

**Discord: https://discord.gg/Wae7g6Tffn** — news, ports and help. The launcher's footer links it too.

## Start it

1. Unpack this folder anywhere, for example `C:\Games\Silent Hill PC\`.
2. Run `sh-pc.exe`. Keep `SDL2.dll` beside it.
3. Point the launcher at your game:
   - drop the game folder on the launcher window, or
   - choose the game row and press **F**, or
   - put the game folder next to the launcher and drop it once.

The launcher finds the game by the executable inside the folder and remembers the folder in `sh-pc.ini` beside
`sh-pc.exe`.

## Keys

| Key | Action |
| --- | --- |
| Up / Down | choose a game |
| Return | play the chosen game |
| F | pick the chosen game's folder |
| Escape | quit |

## What each row starts

| Game | Executables, highest priority first |
| --- | --- |
| Silent Hill | `sh1-pc.exe`, `sh1.exe`, `Silent Hill.exe` |
| Silent Hill 2 | `sh2-pc.exe`, `sh2pc.exe`, `Silent Hill 2.exe` |
| Silent Hill 3 | `sh3-pc.exe`, `sh3-pc-launcher.exe`, `sh3.exe` |
| Silent Hill 4: The Room | `sh4-pc.exe`, `sh4-pc-launcher.exe`, `SILENT HILL 4.exe` |

The port's executable is tried first, so a folder that holds both the port and the game starts the port.

## If something is wrong

- `no folder yet`: the row has no folder. Press **F** or drop the folder on the window.
- `folder is gone`: the saved folder was moved or deleted.
- `no game exe in that folder`: the launcher knows no executable of that game in the folder. Check the name
  against the table above.
- A log is written when `SHPC_LOG=1` is set: `sh-pc.log` beside the launcher.

Nothing is downloaded and nothing is installed: the ports are their own projects, on their own pages.
