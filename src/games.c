/* Finding the four games: the executables each one may be started from, and which game a folder belongs to.
 *
 * A folder is a game's when one of its executables is in it, compared without case because the game's own installs
 * name them in capitals (SILENT HILL 4.exe) while a port's build does not (sh4-pc.exe). A port's executable is
 * tried before the game's own, so a folder holding both starts the port.
 */
#include "games.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <dirent.h>
#else
#include <dirent.h>
#endif

#ifdef _WIN32
#define SEP "\\"
#else
#define SEP "/"
#endif

static const Game list[GAME_COUNT] = {
    {"sh1", "Silent Hill", "1999", "sh1-pc.exe;sh1.exe;Silent Hill.exe"},
    {"sh2", "Silent Hill 2", "2001", "sh2-pc.exe;sh2pc.exe;Silent Hill 2.exe"},
    {"sh3", "Silent Hill 3", "2003", "sh3-pc.exe;sh3-pc-launcher.exe;sh3.exe"},
    {"sh4", "Silent Hill 4: The Room", "2004", "sh4-pc.exe;sh4-pc-launcher.exe;SILENT HILL 4.exe"},
};

const Game *game_list(void) { return list; }

static int ci_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++, b++;
    }
    return *a == *b;
}

/* The folder entry `name` is in, as the disk spells it, or 0. */
static int find_entry(const char *dir, const char *name, char *out, size_t n) {
    DIR *d = opendir(dir && *dir ? dir : ".");
    struct dirent *e;
    int ok = 0;
    if (!d) return 0;
    while ((e = readdir(d))) {
        if (!ci_eq(e->d_name, name)) continue;
        snprintf(out, n, "%s", e->d_name);
        ok = 1;
        break;
    }
    closedir(d);
    return ok;
}

static void join(const char *dir, const char *name, char *out, size_t n) {
    size_t l = strlen(dir);
    int need = l && dir[l - 1] != '/' && dir[l - 1] != '\\';
    snprintf(out, n, "%s%s%s", dir, need ? SEP : "", name);
}

int game_dir_ok(const char *dir) {
    struct stat st;
    if (!dir || !*dir) return 0;
    if (stat(dir, &st)) return 0;
    return (st.st_mode & S_IFMT) == S_IFDIR;
}

int game_exe(const Game *g, const char *dir, char *exe, size_t n) {
    const char *p;
    if (!g || !exe || !n || !dir || !*dir) return 0;
    for (p = g->exes; *p;) {
        const char *semi = strchr(p, ';');
        size_t len = semi ? (size_t)(semi - p) : strlen(p);
        char want[160], actual[300];
        if (len >= sizeof want) break;
        memcpy(want, p, len);
        want[len] = 0;
        if (find_entry(dir, want, actual, sizeof actual)) {
            join(dir, actual, exe, n);
            return 1;
        }
        if (!semi) break;
        p = semi + 1;
    }
    return 0;
}

int game_identify(const char *dir) {
    char exe[1200];
    int i;
    for (i = 0; i < GAME_COUNT; i++)
        if (game_exe(&list[i], dir, exe, sizeof exe)) return i;
    return -1;
}

void game_status(const Game *g, const char *dir, char *buf, size_t n) {
    char exe[1200];
    const char *base = NULL;
    if (!buf || !n) return;
    if (!dir || !*dir) {
        snprintf(buf, n, "no folder yet");
        return;
    }
    if (!game_dir_ok(dir)) {
        snprintf(buf, n, "folder is gone");
        return;
    }
    if (!game_exe(g, dir, exe, sizeof exe)) {
        snprintf(buf, n, "no game exe in that folder");
        return;
    }
    {
        const char *fwd = strrchr(exe, '/'), *back = strrchr(exe, '\\');
        base = back > fwd ? back : fwd;
    }
    snprintf(buf, n, "ready: %s", base ? base + 1 : exe);
}
