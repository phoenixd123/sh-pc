/* Silent Hill PC: one launcher for the four games. See README.md.
 *
 * The games keep their own folders and their own ports: this program finds them, remembers where they are
 * (sh-pc.ini beside itself) and starts the right executable. It draws a 1280x720 canvas on the CPU and blits it to
 * the window, so it needs no shaders and works before any game is set up.
 *
 * Keys: Up / Down to choose, Return to play, F to pick a folder, Escape to quit. A folder dropped on the window is
 * matched to its game by the executable inside it. For tests, SHPC_KEYS scripts the keys and SHPC_DROP drops a
 * folder; a scripted run keeps the window hidden unless SHPC_SHOW is set, and SHPC_SHOT writes the canvas as a
 * .bmp after half a second so the screen can be looked at.
 */
#include "games.h"
#include "ini.h"
#include <SDL2/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PORT_AUTHOR
#define PORT_AUTHOR "phoenixd123"
#endif
#ifndef PORT_VERSION
#define PORT_VERSION "0.1.1"
#endif

#ifndef DISCORD
#define DISCORD "DISCORD  discord.gg/Wae7g6Tffn"
#endif
#ifndef SRC_DIR
#define SRC_DIR "."
#endif

#define CW 1280
#define CH 720
#define INI_NAME "sh-pc.ini"
#define DIR_MAX 1024
#define ROWS (GAME_COUNT + 1)
#define QUIT_ROW GAME_COUNT

/* The font atlas is built into the binary: the release is an .exe and a DLL, with no assets beside them. */
#ifdef _WIN32
#define ASSET(name, path)                                                                                          \
    __asm__(".section .rdata,\"dr\"\n.balign 16\n.globl " #name "_bmp\n" #name "_bmp:\n.incbin \"" SRC_DIR "/" path \
            "\"\n.globl " #name "_bmp_end\n" #name "_bmp_end:\n.text");                                          \
    extern const uint8_t name##_bmp[], name##_bmp_end[];
#else
#define ASSET(name, path)                                                                                          \
    __asm__(".section .rodata\n.balign 16\n.global " #name "_bmp\n" #name "_bmp:\n.incbin \"" SRC_DIR "/" path     \
            "\"\n.global " #name "_bmp_end\n" #name "_bmp_end:\n.previous");                                       \
    extern const uint8_t name##_bmp[], name##_bmp_end[];
#endif
ASSET(font, "assets/font.bmp") /* ASCII 32-126, 16x6 cells of 40x80, baseline at 60, 36 px advance */

/* ---- logging ---- */

static FILE *logfile;

static void logf_(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    fflush(stderr);
    if (logfile) {
        va_start(ap, fmt);
        vfprintf(logfile, fmt, ap);
        va_end(ap);
        fputc('\n', logfile);
        fflush(logfile);
    }
}

/* ---- the canvas ---- */

static uint32_t canvas[CW * CH];
static uint32_t *layer = canvas;
static uint32_t *font_px;
static int font_w;
static int glyph_track;

static uint32_t rgb(int r, int g, int b) { return 0xFF000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r; }

/* Text at x (left edge) and baseline y; size = glyph height in px (80 = the atlas'), sampled bilinearly. */
static int text(int x, int y, int size, uint32_t color, const char *s) {
    float k = size / 80.0f;
    int adv = (int)(36 * k + 0.5f), cw = (int)(40 * k + 0.5f), ch = size, top = y - (int)(60 * k);
    for (; *s; s++, x += adv + glyph_track) {
        int c = (unsigned char)*s - 32;
        if (c <= 0 || c >= 96 || !font_px) continue;
        int gx = c % 16 * 40, gy = c / 16 * 80;
        for (int py = 0; py < ch; py++) {
            int oy = top + py;
            if (oy < 0 || oy >= CH) continue;
            float fy = (py + 0.5f) / k - 0.5f;
            int y0 = (int)fy;
            float ty = fy - y0;
            if (y0 < 0) y0 = 0, ty = 0;
            if (y0 >= 79) y0 = 78, ty = 1;
            for (int px = 0; px < cw; px++) {
                int ox = x + px;
                if (ox < 0 || ox >= CW) continue;
                float fx = (px + 0.5f) / k - 0.5f;
                int x0 = (int)fx;
                float tx = fx - x0;
                if (x0 < 0) x0 = 0, tx = 0;
                if (x0 >= 39) x0 = 38, tx = 1;
                const uint32_t *r0 = font_px + (size_t)(gy + y0) * font_w + gx + x0, *r1 = r0 + font_w;
                /* The atlas is white on black in one channel, so its brightness is the glyph's coverage. */
                float a = ((r0[0] & 0xFF) * (1 - tx) + (r0[1] & 0xFF) * tx) * (1 - ty) +
                          ((r1[0] & 0xFF) * (1 - tx) + (r1[1] & 0xFF) * tx) * ty;
                if (a < 1) continue;
                uint32_t *d = &layer[oy * CW + ox], o = 0xFF000000u;
                for (int sh = 0; sh < 24; sh += 8) {
                    float v = ((*d >> sh) & 0xFF) + (((color >> sh) & 0xFF) - (float)((*d >> sh) & 0xFF)) * a / 255;
                    o |= (uint32_t)v << sh;
                }
                *d = o;
            }
        }
    }
    return x;
}

static int text_w(int size, const char *s) { return (int)strlen(s) * (int)(36 * size / 80.0f + 0.5f); }

static void fill(int x, int y, int w, int h, uint32_t c) {
    int a = (int)(c >> 24);
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= CH) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= CW) continue;
            uint32_t *d = &layer[py * CW + px];
            if (a >= 255) {
                *d = c;
                continue;
            }
            uint32_t o = 0xFF000000u;
            for (int sh = 0; sh < 24; sh += 8) {
                float v = ((*d >> sh) & 0xFF) + (((c >> sh) & 0xFF) - (float)((*d >> sh) & 0xFF)) * a / 255.0f;
                o |= (uint32_t)v << sh;
            }
            *d = o;
        }
    }
}

static uint32_t *decode(const uint8_t *bmp, const uint8_t *end, int *w, int *h) {
    SDL_Surface *s = SDL_LoadBMP_RW(SDL_RWFromConstMem(bmp, (int)(end - bmp)), 1), *c;
    uint32_t *px = NULL;
    if (s && (c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0))) {
        *w = c->w;
        *h = c->h;
        if ((px = malloc((size_t)*w * *h * 4)))
            for (int y = 0; y < *h; y++)
                memcpy(px + (size_t)y * *w, (uint8_t *)c->pixels + (size_t)y * c->pitch, (size_t)*w * 4);
        SDL_FreeSurface(c);
    }
    SDL_FreeSurface(s);
    return px;
}

/* ---- state ---- */

static const uint32_t C_BG0 = 0xFF0A0C10u;  /* the gradient's top, ABGR */
static const uint32_t C_BG1 = 0xFF182029u;
static const uint32_t C_INK = 0xFFE6E1D4u;
static const uint32_t C_DIM = 0xFF8C939Cu;
static const uint32_t C_ACCENT = 0xFF3C4BC8u; /* rgb(200, 75, 60) */
static const uint32_t C_SEL = 0xFF241A14u;

static char dirs[GAME_COUNT][DIR_MAX];
static int sel;
static int quit_flag;
static char note[300];
static Uint64 note_until;

/* ---- scripted runs ---- */

typedef struct {
    double at;
    SDL_Keycode key;
} ScriptKey;

static ScriptKey script[32];
static int script_n, script_i;
static Uint64 t0;
static const char *drop_env;
static int drop_done;

static SDL_Keycode key_named(const char *s) {
    if (!strcmp(s, "Return") || !strcmp(s, "Enter")) return SDLK_RETURN;
    if (!strcmp(s, "Escape") || !strcmp(s, "Esc")) return SDLK_ESCAPE;
    if (!strcmp(s, "Down")) return SDLK_DOWN;
    if (!strcmp(s, "Up")) return SDLK_UP;
    if (!strcmp(s, "f") || !strcmp(s, "F")) return SDLK_f;
    return SDLK_UNKNOWN;
}

/* "1:Return,3:Escape" - a key at that many seconds from start, as the other launchers' SH3_KEYS does. */
static void script_load(const char *spec) {
    const char *p = spec;
    while (p && *p && script_n < (int)(sizeof script / sizeof script[0])) {
        char word[40];
        const char *comma = strchr(p, ',');
        size_t n = comma ? (size_t)(comma - p) : strlen(p);
        char *colon;
        if (n >= sizeof word) break;
        memcpy(word, p, n);
        word[n] = 0;
        if ((colon = strchr(word, ':'))) {
            *colon++ = 0;
            script[script_n].at = atof(word);
            script[script_n].key = key_named(colon);
            if (script[script_n].key != SDLK_UNKNOWN) script_n++;
        }
        p = comma ? comma + 1 : NULL;
    }
}

static void script_pump(void) {
    double now = (SDL_GetTicks64() - t0) / 1000.0;
    while (script_i < script_n && now >= script[script_i].at) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = script[script_i].key;
        e.key.repeat = 0;
        SDL_PushEvent(&e);
        script_i++;
    }
}

/* ---- sh-pc.ini ---- */

static void save_ini(void) {
    char key[32];
    for (int i = 0; i < GAME_COUNT; i++) {
        snprintf(key, sizeof key, "%s_dir", game_list()[i].key);
        ini_write(INI_NAME, key, dirs[i]);
    }
    snprintf(key, sizeof key, "%d", sel);
    ini_write(INI_NAME, "last", key);
}

static void load_ini(void) {
    char key[32], val[DIR_MAX];
    for (int i = 0; i < GAME_COUNT; i++) {
        snprintf(key, sizeof key, "%s_dir", game_list()[i].key);
        dirs[i][0] = 0;
        if (ini_read(INI_NAME, key, val, sizeof val)) snprintf(dirs[i], sizeof dirs[i], "%s", val);
    }
    if (ini_read(INI_NAME, "last", val, sizeof val)) {
        int n = atoi(val);
        if (n >= 0 && n < ROWS) sel = n;
    }
}

/* ---- starting a game ---- */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h> /* SHBrowseForFolderW: the folder picker */
#endif

static int start_wait(const char *exe, const char *dir) {
#ifdef _WIN32
    char cmd[DIR_MAX + 1300];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DWORD code = 0;
    snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    ZeroMemory(&pi, sizeof pi);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        logf_("start: could not start %s (error %lu)", exe, GetLastError());
        return -1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
#else
    char cmd[DIR_MAX + 1300];
    (void)dir;
    snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    return system(cmd);
#endif
}

/* The folder picker: the Windows one, because a folder is what the rows hold. 1 and a path in out when picked. */
static int pick_folder(char *out, size_t n) {
#ifdef _WIN32
    BROWSEINFOW bi;
    LPITEMIDLIST pidl;
    wchar_t wide[MAX_PATH];
    ZeroMemory(&bi, sizeof bi);
    bi.lpszTitle = L"Pick the game folder - the one holding the game's .exe";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    if (!(pidl = SHBrowseForFolderW(&bi))) return 0;
    if (SHGetPathFromIDListW(pidl, wide) &&
        WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)n, NULL, NULL) > 0) {
        CoTaskMemFree(pidl);
        return 1;
    }
    CoTaskMemFree(pidl);
    return 0;
#else
    (void)out;
    (void)n;
    return 0;
#endif
}

static void strip_sep(char *p) {
    size_t l = strlen(p);
    while (l > 3 && (p[l - 1] == '\\' || p[l - 1] == '/')) p[--l] = 0;
}

/* A folder (or a file in one) handed to the launcher: gives it to the game whose executable is inside, or to the
 * selected row when it holds none of them. */
static void take_folder(const char *path, int from_drop) {
    char buf[DIR_MAX];
    int gi;
    if (!path || !*path) return;
    snprintf(buf, sizeof buf, "%s", path);
    strip_sep(buf);
    if (!game_dir_ok(buf)) {
        char *slash = strrchr(buf, '\\');
        char *fwds = strrchr(buf, '/');
        char *cut = slash > fwds ? slash : fwds;
        if (!cut) {
            logf_("drop: not a folder: %s", buf);
            snprintf(note, sizeof note, "That is not a folder.");
            note_until = SDL_GetTicks64() + 6000;
            return;
        }
        *cut = 0;
        if (!game_dir_ok(buf)) return;
    }
    gi = game_identify(buf);
    if (gi >= 0) {
        snprintf(dirs[gi], sizeof dirs[gi], "%s", buf);
        sel = gi;
        logf_("found %s in %s", game_list()[gi].name, buf);
        snprintf(note, sizeof note, "%s found.", game_list()[gi].name);
    } else {
        snprintf(dirs[sel], sizeof dirs[sel], "%s", buf);
        logf_("%s%s has no game exe the launcher knows: set for %s", from_drop ? "drop: " : "", buf,
              game_list()[sel].name);
        snprintf(note, sizeof note, "No game exe in that folder (%s).", game_list()[sel].name);
    }
    note_until = SDL_GetTicks64() + 6000;
    save_ini();
}

static void play(SDL_Window *win) {
    const Game *g = &game_list()[sel];
    char exe[1500], status[200];
    const char *base;
    if (sel == QUIT_ROW) {
        quit_flag = 1;
        return;
    }
    if (!game_exe(g, dirs[sel], exe, sizeof exe)) {
        snprintf(note, sizeof note, "Nothing to start in that folder. Press F to pick another one.");
        note_until = SDL_GetTicks64() + 6000;
        game_status(g, dirs[sel], status, sizeof status);
        logf_("play: %s - %s", g->name, status);
        return;
    }
    base = strrchr(exe, '\\');
    if (!base) base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    logf_("play: started %s in %s", base, dirs[sel]);
    SDL_HideWindow(win);
    int rc = start_wait(exe, dirs[sel]);
    SDL_ShowWindow(win);
    SDL_RaiseWindow(win);
    logf_("play: %s ended (%d)", base, rc);
    snprintf(note, sizeof note, "%s ended.", g->name);
    note_until = SDL_GetTicks64() + 6000;
}

/* ---- drawing ---- */

static const char *blurb(int i) {
    switch (i) {
        case 0: return "1999 - starts your own copy of the game";
        case 1: return "2001 - starts your own copy, or the port installed beside it";
        case 2: return "2003 - starts sh3-pc beside the game when it is there";
        case 3: return "2004 - starts sh4-pc beside the game when it is there";
        default: return "Close the launcher. The games are saved beside it.";
    }
}

static void draw(void) {
    for (int y = 0; y < CH; y++) {
        float t = y / (float)(CH - 1);
        int r = (int)(10 + 14 * t), g = (int)(12 + 16 * t), b = (int)(16 + 25 * t);
        for (int x = 0; x < CW; x++) canvas[y * CW + x] = rgb(r, g, b);
    }
    layer = canvas;
    fill(0, 0, CW, 3, C_ACCENT);

    text(80, 150, 64, C_INK, "SILENT HILL");
    glyph_track = 4;
    text(80 + text_w(64, "SILENT HILL") + 26, 150, 64, C_ACCENT, "PC");
    glyph_track = 0;
    text(84, 196, 18, C_DIM, "ONE LAUNCHER  FOR  THE  FOUR  GAMES");
    fill(80, 226, 1120, 1, 0xFF2A323Cu);

    for (int i = 0; i < ROWS; i++) {
        int y = 288 + i * 74;
        int on = i == sel;
        char status[200];
        if (on) {
            fill(64, y - 42, 1152, 62, C_SEL);
            fill(64, y - 42, 6, 62, C_ACCENT);
        }
        if (i == QUIT_ROW) {
            text(100, y, 32, on ? C_INK : C_DIM, "Quit");
            continue;
        }
        {
            const Game *g = &game_list()[i];
            int nx = text(100, y, 32, on ? C_INK : 0xFFC6C2B8u, g->name);
            text(nx + 22, y, 16, C_DIM, g->year);
            game_status(g, dirs[i], status, sizeof status);
            text(1180 - text_w(20, status), y, 20, on ? 0xFFC8C2B4u : C_DIM, status);
        }
    }

    {
        Uint64 now = SDL_GetTicks64();
        text(84, 624, 19, 0xFFA8AEB8u, (note[0] && now < note_until) ? note : blurb(sel));
    }
    fill(80, 650, 1120, 1, 0xFF222A34u);
    text(84, 682, 17, C_DIM, "UP / DOWN CHOOSE     RETURN PLAY     F SET FOLDER     ESC QUIT");
    text(1196 - text_w(17, "drop a game folder on this window"), 682, 17, 0xFF6E7580u,
         "drop a game folder on this window");
    text(84, 704, 13, 0xFF5A616Bu, PORT_AUTHOR);
    text(660, 704, 13, 0xFF5A616Bu, "no game files are included");
    text(1196 - text_w(13, DISCORD), 704, 13, 0xFF46579Au, DISCORD);
}

/* ---- main ---- */

int main(int argc, char **argv) {
    SDL_Window *win;
    SDL_Renderer *ren;
    SDL_Texture *tex;
    const char *keys, *show, *drop, *shot;
    int running = 1, font_h = 0, shot_done = 0;

    setvbuf(stderr, NULL, _IONBF, 0);
    if (getenv("SHPC_LOG")) logfile = fopen("sh-pc.log", "wb");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        logf_("sdl: %s", SDL_GetError());
        return 1;
    }
    if (!(win = SDL_CreateWindow("Silent Hill PC", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, CW, CH,
                                 SDL_WINDOW_SHOWN))) {
        logf_("window: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    if (!(ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED))) ren = SDL_CreateRenderer(win, -1, 0);
    if (!ren || !(tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, CW, CH))) {
        logf_("renderer: %s", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    if (!(font_px = decode(font_bmp, font_bmp_end, &font_w, &font_h)) || font_h <= 0) {
        logf_("the font atlas could not be read");
        return 1;
    }

    load_ini();
    keys = getenv("SHPC_KEYS");
    show = getenv("SHPC_SHOW");
    drop = getenv("SHPC_DROP");
    shot = getenv("SHPC_SHOT");
    if (keys) {
        script_load(keys);
        if (script_n && !show) SDL_HideWindow(win);
    }
    if (drop) drop_env = drop;
    for (int i = 0; i < GAME_COUNT; i++) {
        char status[200];
        game_status(&game_list()[i], dirs[i], status, sizeof status);
        logf_("%s: %s", game_list()[i].key, status);
    }
    if (argc > 1) take_folder(argv[1], 0);

    t0 = SDL_GetTicks64();
    note_until = 0;
    while (running) {
        SDL_Event e;
        script_pump();
        if (drop_env && !drop_done && (SDL_GetTicks64() - t0) >= 1000) {
            drop_done = 1;
            take_folder(drop_env, 1);
        }
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_DROPFILE) {
                take_folder(e.drop.file, 1);
                SDL_free(e.drop.file);
            } else if (e.type == SDL_KEYDOWN) {
                /* A scripted run pushes the same events, so a key has one handler whether it was typed or scripted. */
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = 0; break;
                    case SDLK_UP: sel = (sel + ROWS - 1) % ROWS; break;
                    case SDLK_DOWN: sel = (sel + 1) % ROWS; break;
                    case SDLK_RETURN:
                    case SDLK_KP_ENTER: play(win); if (quit_flag) running = 0; break;
                    case SDLK_f:
                        if (sel != QUIT_ROW) {
                            char picked[DIR_MAX];
                            if (pick_folder(picked, sizeof picked)) take_folder(picked, 0);
                        }
                        break;
                    default: break;
                }
            }
        }
        draw();
        if (shot && !shot_done && (SDL_GetTicks64() - t0) >= 500) {
            SDL_Surface *s = SDL_CreateRGBSurfaceFrom(canvas, CW, CH, 32, CW * 4, 0x000000FFu, 0x0000FF00u,
                                                      0x00FF0000u, 0xFF000000u);
            if (s && !SDL_SaveBMP(s, shot)) logf_("shot: %s", shot);
            else logf_("shot: could not write %s", shot);
            SDL_FreeSurface(s);
            shot_done = 1;
        }
        {
            SDL_Rect dst;
            int ww, wh;
            float s;
            SDL_GetRendererOutputSize(ren, &ww, &wh);
            s = (float)ww / CW < (float)wh / CH ? (float)ww / CW : (float)wh / CH;
            dst.w = (int)(CW * s);
            dst.h = (int)(CH * s);
            dst.x = (ww - dst.w) / 2;
            dst.y = (wh - dst.h) / 2;
            SDL_UpdateTexture(tex, NULL, canvas, CW * 4);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, tex, NULL, &dst);
            SDL_RenderPresent(ren);
        }
        SDL_WaitEventTimeout(NULL, 16);
    }

    save_ini();
    logf_("launcher: closed");
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    free(font_px);
    if (logfile) fclose(logfile);
    return 0;
}
