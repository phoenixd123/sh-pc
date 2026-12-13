/* The four games the launcher knows: what each one is, and how to find its executable in a folder. See games.c.
 *
 * Nothing here touches SDL: the tests build it on its own, and main.c is the only part that needs a window.
 */
#pragma once
#include <stddef.h>

enum { GAME_COUNT = 4 };

typedef struct {
    const char *key;   /* "sh3": the ini key is sh3_dir */
    const char *name;  /* what the row says */
    const char *year;
    const char *exes;  /* ';' separated, highest priority first: a port is preferred over the game's own exe */
} Game;

/* The four games, in release order. */
const Game *game_list(void);

/* 1 and the full path in exe when dir holds one of the game's executables; 0 when it holds none. */
int game_exe(const Game *g, const char *dir, char *exe, size_t n);

/* The index of the game dir is a folder of, or -1 when it is none of them. */
int game_identify(const char *dir);

/* A short line for the row: "ready: sh3-pc.exe", "no folder yet", "folder is gone", "no game exe in that folder". */
void game_status(const Game *g, const char *dir, char *buf, size_t n);

/* 1 when dir is a folder that can be read. */
int game_dir_ok(const char *dir);
