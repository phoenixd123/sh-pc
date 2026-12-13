/* sh-pc.ini: one "key=value" a line, beside the launcher. See ini.c. */
#pragma once
#include <stddef.h>

/* 1 and the value in out when key is in the file; 0 when it is not (out is emptied). */
int ini_read(const char *path, const char *key, char *out, size_t n);

/* Writes key=value, keeping the file's other lines. 1 when the file was written. */
int ini_write(const char *path, const char *key, const char *value);
