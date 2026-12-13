# One launcher for Silent Hill 1, 2, 3 and 4

**December 13, 2026**

The PC ports are getting a front door.

Until today, each port had its own launcher and its own folder: sh3-pc with its Options and its mods, sh4-pc with
its Options and its mods, and the first two games with nothing at all. Three windows to keep track of, three
settings files, and no answer to "where did I install Silent Hill 3 again".

**Silent Hill PC** is one launcher for the four games:

- **Silent Hill** (1999)
- **Silent Hill 2** (2001)
- **Silent Hill 3** (2003)
- **Silent Hill 4: The Room** (2004)

All four are in one window, in release order. Choose a game, press Return, and it starts. The launcher hides while
the game runs and comes back when it ends, so moving from one game to the next is one key.

## What it does

- **It finds the game.** Each row looks in its folder for the executables it knows and says what it found:
  `ready: sh3-pc.exe`, or `no game exe in that folder`, or `no folder yet`. No silent failures.
- **A port comes first.** If a folder holds both a port and the game's own `.exe`, the port starts. The order of
  names is in the readme.
- **Drop a folder on it.** The launcher works out which game the folder is by the executable inside, sets that
  row, and saves it. **F** opens the Windows folder picker if you would rather click.
- **One settings file.** `sh-pc.ini` holds the four folders and the row you used last, beside the launcher.

## What it is not

It is not a game, and it is not a port of Silent Hill 1 or 2. It ships no game files and downloads nothing. Silent
Hill 3 and Silent Hill 4 still run their own ports — the launcher starts them. Silent Hill and Silent Hill 2 start
your own copy of the game from the folder you point at, and when those ports exist, their executable name goes at
the front of the row and the launcher starts them the same way.

## Discord

News, the next ports and help with a setup are in the Discord: **[discord.gg/Wae7g6Tffn](https://discord.gg/Wae7g6Tffn)**.
The launcher's footer links it too.

## Download

The Windows launcher is a zip with `sh-pc.exe`, `SDL2.dll` and a readme. Unpack it anywhere, drop a game folder on
it, press Return.

The code is on GitHub, with the launcher's own tests:
**[github.com/phoenixd123/sh-pc](https://github.com/phoenixd123/sh-pc)**

The ports it starts keep their own pages:
**[sh3-pc](https://github.com/phoenixd123/sh3-pc)** and **[sh4-pc](https://github.com/phoenixd123/sh4-pc)**.

Silent Hill is a trademark of Konami. This is an unofficial fan project, not affiliated with Konami.
