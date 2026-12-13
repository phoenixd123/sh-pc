/* The four games' detection and sh-pc.ini, without a window: fake folders are made and the rules are checked.
 *
 *   bash tests/run.sh
 */
#include "../src/games.h"
#include "../src/ini.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#define rm_dir(p) _rmdir(p)
#else
#include <unistd.h>
#define make_dir(p) mkdir(p, 0755)
#define rm_dir(p) rmdir(p)
#endif

static int fail;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAILED: %s\n", what);
        fail = 1;
    }
}

static void touch(const char *path) {
    FILE *f = fopen(path, "wb");
    if (f) fclose(f);
}

int main(void) {
    Game const *g = game_list();
    char exe[1200], status[200];
    char path[1200];

    check(GAME_COUNT == 4, "four games");
    check(!strcmp(g[0].key, "sh1") && !strcmp(g[3].key, "sh4"), "the games are in release order");

    make_dir("games_tmp");
    make_dir("games_tmp/sh3");
    make_dir("games_tmp/sh3port");
    make_dir("games_tmp/sh4");
    touch("games_tmp/sh3/sh3.exe");
    touch("games_tmp/sh3port/sh3.exe");
    touch("games_tmp/sh3port/sh3-pc.exe");
    touch("games_tmp/sh4/SILENT HILL 4.exe");

    check(game_exe(&g[2], "games_tmp/sh3", exe, sizeof exe), "sh3.exe is found");
    check(strstr(exe, "sh3.exe") != NULL, "the path names sh3.exe");
    check(game_exe(&g[2], "games_tmp/sh3port", exe, sizeof exe), "a port folder is found");
    check(strstr(exe, "sh3-pc.exe") != NULL, "the port is preferred over the game's own exe");
    check(game_exe(&g[3], "games_tmp/sh4", exe, sizeof exe), "a name in capitals is found");
    check(game_exe(&g[0], "games_tmp/sh4", exe, sizeof exe) == 0, "another game's exe does not count");

    check(game_identify("games_tmp/sh3") == 2, "the sh3 folder is identified as Silent Hill 3");
    check(game_identify("games_tmp/sh4") == 3, "the sh4 folder is identified as Silent Hill 4");
    check(game_identify("games_tmp") == -1, "a folder with no game exe is none of them");
    check(game_identify("games_tmp/missing") == -1, "a folder that is not there is none of them");

    game_status(&g[2], "", status, sizeof status);
    check(!strcmp(status, "no folder yet"), "an unset row says so");
    game_status(&g[2], "games_tmp/missing", status, sizeof status);
    check(!strcmp(status, "folder is gone"), "a folder that went away says so");
    game_status(&g[2], "games_tmp", status, sizeof status);
    check(!strcmp(status, "no game exe in that folder"), "a folder with no exe says so");
    game_status(&g[2], "games_tmp/sh3port", status, sizeof status);
    check(!strcmp(status, "ready: sh3-pc.exe"), "a ready row names the exe it starts");

    check(!game_dir_ok("games_tmp/sh3/sh3.exe"), "a file is not a folder");

    /* sh-pc.ini: a value is written, read back, replaced in place, and other lines are kept. */
    remove("games_tmp/sh-pc.ini");
    check(ini_write("games_tmp/sh-pc.ini", "sh3_dir", "C:\\Games\\SH3"), "a value is written");
    check(ini_read("games_tmp/sh-pc.ini", "sh3_dir", path, sizeof path), "the value is read back");
    check(!strcmp(path, "C:\\Games\\SH3"), "backslashes come back unchanged");
    check(ini_write("games_tmp/sh-pc.ini", "sh4_dir", "D:\\SH4"), "a second key is written");
    check(ini_write("games_tmp/sh-pc.ini", "sh3_dir", "E:\\SH3"), "the first key is replaced");
    check(ini_read("games_tmp/sh-pc.ini", "sh3_dir", path, sizeof path) && !strcmp(path, "E:\\SH3"),
          "the replaced value is what is read");
    check(ini_read("games_tmp/sh-pc.ini", "sh4_dir", path, sizeof path) && !strcmp(path, "D:\\SH4"),
          "the other key survived the rewrite");
    check(ini_read("games_tmp/sh-pc.ini", "nope", path, sizeof path) == 0 && path[0] == 0,
          "a missing key is not found");
    check(ini_write("games_tmp/sh-pc.ini", "sh2_dir", ""), "an empty value is written");
    check(ini_read("games_tmp/sh-pc.ini", "sh2_dir", path, sizeof path) && path[0] == 0,
          "an empty value reads as empty");

    remove("games_tmp/sh-pc.ini");
    remove("games_tmp/sh3/sh3.exe");
    remove("games_tmp/sh3port/sh3.exe");
    remove("games_tmp/sh3port/sh3-pc.exe");
    remove("games_tmp/sh4/SILENT HILL 4.exe");
    rm_dir("games_tmp/sh3");
    rm_dir("games_tmp/sh3port");
    rm_dir("games_tmp/sh4");
    rm_dir("games_tmp");

    if (!fail) printf("games: all checks passed\n");
    return fail;
}
