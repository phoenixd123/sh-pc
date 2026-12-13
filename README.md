<div align=center>

<h1>Silent Hill PC</h1>

<p><b>0.1.1</b> — one launcher for the four games, by <b>phoenixd123</b></p>

<p><b><a href="https://discord.gg/Wae7g6Tffn">Discord</a></b> — news, ports and help</p>

</div>

One window for **Silent Hill**, **Silent Hill 2**, **Silent Hill 3** and **Silent Hill 4: The Room**. It finds each
game where it is installed, remembers the folder, and starts the right program for it — the game's own executable,
or the port of it that sits in the same folder.

<p align=center><b><a href="https://github.com/phoenixd123/sh-pc/releases/latest">Download the Windows launcher</a></b>
(no build needed). It is the launcher only: no game files, and no port is inside it.</p>

<div align="center">

![The launcher, with three games set up](docs/menu.png)

</div>

The picture is the launcher running from a build of this tree, with three test folders: two ready, one folder with
no game executable in it.

> [!NOTE]
> This is a hub, not a game. Every game is still its own project and its own copy of the game. Nothing here
> contains game files, and nothing is downloaded for you.

## What it does

- **Four rows, one window.** Silent Hill (1999), Silent Hill 2 (2001), Silent Hill 3 (2003) and Silent Hill 4: The
  Room (2004), in release order.
- **It finds the game.** The row checks its folder for the executables it knows and says what it found:
  `ready: sh3-pc.exe`, `no game exe in that folder`, `no folder yet`, or `folder is gone` when the folder moved.
- **It remembers.** The folders and the last row are saved in `sh-pc.ini` beside the launcher, so the next start
  goes straight to the list.
- **A port comes first.** A folder that holds both a port and the game's own executable starts the port. The order
  is in the table below.
- **A folder on the window sets it.** Drop a game folder (or its `.exe`) on the launcher and the game it belongs
  to gets that folder, whatever row was selected. **F** opens the Windows folder picker instead.
- **It waits and comes back.** The launcher hides while the game runs and returns to the list when the game ends,
  so switching games is one key away.

## What each row starts

| Game | Executables, highest priority first | Usually |
| --- | --- | --- |
| Silent Hill | `sh1-pc.exe`, `sh1.exe`, `Silent Hill.exe` | your own copy of the 1999 PC game |
| Silent Hill 2 | `sh2-pc.exe`, `sh2pc.exe`, `Silent Hill 2.exe` | your own copy, or its installed port |
| Silent Hill 3 | `sh3-pc.exe`, `sh3-pc-launcher.exe`, `sh3.exe` | [sh3-pc](https://github.com/phoenixd123/sh3-pc) beside the game |
| Silent Hill 4: The Room | `sh4-pc.exe`, `sh4-pc-launcher.exe`, `SILENT HILL 4.exe` | [sh4-pc](https://github.com/phoenixd123/sh4-pc) beside the game |

The names are compared without case, so `SILENT HILL 4.exe` and `Silent Hill 4.exe` are the same file.

## Getting it running

1. **Download the launcher.** Unpack `sh-pc-launcher-0.1.1-win64.zip` anywhere you like, for example
   `C:\Games\Silent Hill PC\`. It holds `sh-pc.exe`, `SDL2.dll` and this readme.
2. **Point each game at its folder.** Choose the row, press **F**, and pick the folder that holds the game's
   `.exe`. Or drop the folder on the window: the launcher works out which game it is by the executable inside.
3. **Press Return.** The launcher starts the game and comes back when it ends.

No game is required for the launcher to start: an empty list with four "no folder yet" rows is the first run.

## Settings

`sh-pc.ini`, beside `sh-pc.exe`. The launcher writes it; it can also be edited by hand.

```ini
# written by the launcher
last=2
sh1_dir=C:\Games\Silent Hill
sh2_dir=D:\Games\Silent Hill 2
sh3_dir=C:\Games\Silent Hill 3
sh4_dir=
```

| Key | Meaning |
| --- | --- |
| `sh1_dir` … `sh4_dir` | the folder of that game; empty when it has none |
| `last` | the row that was selected, 0-3, or 4 for Quit |

## Building

The launcher is C11 and SDL2, about 1,200 lines, with no game code. Two ways to build it on Windows:

```sh
# zig, no MSYS2: SDL2_DIR is a mingw SDL2 tree (include/SDL2 and lib/libSDL2.dll.a)
ZIG=/path/to/zig.exe SDL2_DIR=/path/to/SDL2-mingw bash build/build-win.sh   # -> build/sh-pc.exe

# or CMake with MSYS2's mingw-w64 and SDL2
cmake -S . -B build/msys2 -G Ninja && cmake --build build/msys2
```

`SDL2.dll` goes beside the executable.

### Tests

```sh
bash tests/run.sh
```

- `tests/games_test.c`: finding the four games in fake folders (a port before the game's own exe, a name in
  capitals, a file that is not a folder), the status sentences, and `sh-pc.ini` reading, replacing a key and
  keeping the others.
- `tests/e2e.sh`: the real menu, driven by scripted keys, with a stub `.exe` in place of each game. A row starts
  its port, a dropped folder is matched to its game and saved, a folder with no executable is reported instead of
  starting something, and Escape closes the launcher and keeps the selection.

Three variables exist for those runs: `SHPC_KEYS="1:Return,3:Escape"` scripts keys, `SHPC_DROP=<folder>` drops a
folder, and `SHPC_SHOT=<file.bmp>` writes the screen after half a second. A scripted run keeps the window hidden
unless `SHPC_SHOW=1` is set. `SHPC_LOG=1` writes `sh-pc.log`.

## Community

The Discord is where the ports are announced and where help is: **[discord.gg/Wae7g6Tffn](https://discord.gg/Wae7g6Tffn)**.
A bug report with the `sh-pc.log` (set `SHPC_LOG=1`) is the quickest way to get one fixed.

## What is next

- **Silent Hill and Silent Hill 2 do not have a port in this project yet.** Their rows start the copy that is in
  the folder. When a port lands, its executable name goes at the front of that row's list and the row starts it.
- **PlayStation discs** are not read here. A folder holding only an image is "no game exe in that folder", which is
  what it is.

## Credits

This launcher is by **phoenixd123** (@phoenixdobsonyc on Instagram). It stands on:

- **Konami and Team Silent**, who made the four games. This is an unofficial fan project, not affiliated with
  Konami.
- **[SDL2](https://libsdl.org)**, the window, the renderer and the folder drop.
- **[sh3-pc](https://github.com/phoenixd123/sh3-pc)** and **[sh4-pc](https://github.com/phoenixd123/sh4-pc)**, the
  ports the last two rows start, and the launcher font atlas, which comes from sh3-pc.

The community is on Discord: **[discord.gg/Wae7g6Tffn](https://discord.gg/Wae7g6Tffn)**.

## Legal

Silent Hill is a trademark of Konami. This repository holds no assets or program code from the games; every player
supplies their own copy. The launcher's own code is MIT ([LICENSE](LICENSE)).
