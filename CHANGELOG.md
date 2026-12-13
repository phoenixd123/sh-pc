# Changelog

## 0.1.1 — the launcher has a Discord

- The launcher's footer links the Discord: `discord.gg/Wae7g6Tffn`, where news, ports and help are. The readme
  says the same.

## 0.1.0 — the first release

One launcher for Silent Hill 1, 2, 3 and 4.

- Four rows in release order, each with the folder of its game and a line saying what is in it: `ready:
  sh3-pc.exe`, `no game exe in that folder`, `no folder yet`, `folder is gone`.
- A port's executable is tried before the game's own, so a folder holding both starts the port:
  `sh3-pc.exe` / `sh3-pc-launcher.exe` / `sh3.exe`, and the same for Silent Hill 4.
- Up / Down choose, Return plays, **F** opens the Windows folder picker, Escape quits.
- A folder (or an `.exe`) dropped on the window is matched to its game by the executable inside it, whatever row
  was selected, and saved.
- `sh-pc.ini` remembers the four folders and the last row, beside the launcher.
- The launcher hides while the game runs and returns when it ends; the log says what started and how it ended.
- Tests: `tests/games_test.c` for detection, the status sentences and the ini, and `tests/e2e.sh` for the real menu
  with scripted keys and stub games.
