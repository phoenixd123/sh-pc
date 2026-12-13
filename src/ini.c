/* sh-pc.ini: the folder of each game and which row was selected. The file is small and is rewritten whole by
 * ini_write, which keeps every line it does not own, so a hand-written comment survives a save.
 */
#include "ini.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INI_MAX (64 * 1024)

static char *read_all(const char *path, long *len) {
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || n > INI_MAX || fseek(f, 0, SEEK_SET)) {
        fclose(f);
        return NULL;
    }
    if (!(buf = malloc((size_t)n + 1))) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[n] = 0;
    if (len) *len = n;
    return buf;
}

static char *trim(char *s) {
    char *e;
    while (*s == ' ' || *s == '\t') s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) e--;
    *e = 0;
    return s;
}

int ini_read(const char *path, const char *key, char *out, size_t n) {
    char *buf, *line;
    size_t klen;
    int found = 0;
    if (out && n) out[0] = 0;
    if (!path || !key || !out || !n) return 0;
    if (!(buf = read_all(path, NULL))) return 0;
    klen = strlen(key);
    for (line = buf; line && *line && !found;) {
        char *next = strchr(line, '\n');
        char *t;
        if (next) *next++ = 0;
        t = trim(line);
        if (t[0] && t[0] != '#' && t[0] != ';' && !strncmp(t, key, klen) && t[klen] == '=') {
            snprintf(out, n, "%s", trim(t + klen + 1));
            found = 1;
        }
        line = next;
    }
    free(buf);
    return found;
}

int ini_write(const char *path, const char *key, const char *value) {
    char *buf = read_all(path, NULL), *next = NULL, *line, *tmp;
    size_t need = (size_t)strlen(key) + (value ? strlen(value) : 0) + 8, cap, used = 0;
    int replaced = 0, ok = 1;
    char *outp;
    FILE *f;
    size_t klen = strlen(key);

    if (buf) need += strlen(buf) + 1;
    cap = need + INI_MAX / 2;
    if (!(outp = malloc(cap))) {
        free(buf);
        return 0;
    }
    if (!(tmp = malloc(strlen(path) + 5))) {
        free(outp);
        free(buf);
        return 0;
    }
    sprintf(tmp, "%s.tmp", path);

    for (line = buf; line && *line;) {
        char *nl = strchr(line, '\n');
        char *t;
        if (nl) *nl++ = 0;
        t = trim(line);
        if (!replaced && t[0] && t[0] != '#' && t[0] != ';' && !strncmp(t, key, klen) && t[klen] == '=') {
            used += (size_t)snprintf(outp + used, cap - used, "%s=%s\n", key, value ? value : "");
            replaced = 1;
        } else {
            used += (size_t)snprintf(outp + used, cap - used, "%s\n", line);
        }
        if (used + 4 >= cap) {
            ok = 0;
            break;
        }
        line = nl;
    }
    if (ok && !replaced) used += (size_t)snprintf(outp + used, cap - used, "%s=%s\n", key, value ? value : "");
    if (ok && (f = fopen(tmp, "wb"))) {
        if (fwrite(outp, 1, used, f) != used) ok = 0;
        if (fclose(f)) ok = 0;
        if (ok) {
            remove(path);
            if (rename(tmp, path)) ok = 0;
        }
        if (!ok) remove(tmp);
    } else {
        ok = 0;
    }
    free(tmp);
    free(outp);
    free(buf);
    return ok;
}
