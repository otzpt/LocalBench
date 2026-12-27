/*
 * ini.h - tiny header-only reader for "key = value" config files.
 *
 * Include it in as many .c files as you like: every function is static
 * inline, so each translation unit gets its own private copy and there are
 * no link-time duplicate symbols.
 *
 *   #include "ini.h"
 *
 *   Ini *cfg = ini_load("file.ini");
 *   if (!cfg) { ... }                      // file could not be opened
 *   const char *name = ini_get(cfg, "name", "anonymous");
 *   int port         = ini_get_int(cfg, "port", 8080);
 *   ini_free(cfg);
 *
 * Rules:
 *   - blank lines and comment lines (first non-space char is '#') are skipped
 *   - surrounding spaces/tabs on key and value are ignored
 *   - only the FIRST '=' separates key from value; the value may contain '='
 *   - a line with no '=' or an empty key is skipped
 *   - repeated keys: the last occurrence wins
 */

#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct {
    char *key;
    char *value;
} IniEntry;

typedef struct {
    IniEntry *entries;
    size_t    count;
    size_t    cap;
} Ini;

/* ------------------------------------------------------------------ */
/* internals                                                           */
/* ------------------------------------------------------------------ */

static inline char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

/* Removes leading/trailing blanks in place, returns the same pointer. */
static inline char *ini_trim(char *s)
{
    char *p = s;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;

    size_t n = strlen(p);
    while (n > 0 &&
           (p[n - 1] == ' ' || p[n - 1] == '\t' ||
            p[n - 1] == '\r' || p[n - 1] == '\n'))
        n--;

    memmove(s, p, n);
    s[n] = '\0';
    return s;
}

/* Reads one line (without the '\n'), or NULL at end of file / OOM. */
static inline char *ini_readline(FILE *f)
{
    size_t cap = 128, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;

    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') break;
        if (len + 1 >= cap) {
            char *grown = realloc(buf, cap * 2);
            if (!grown) { free(buf); return NULL; }
            buf = grown;
            cap *= 2;
        }
        buf[len++] = (char)c;
    }
    if (c == EOF && len == 0) { free(buf); return NULL; }

    buf[len] = '\0';
    return buf;
}

/* Inserts or replaces a key (replacing keeps "last one wins"). 0 = OOM. */
static inline int ini_store(Ini *cfg, const char *key, const char *value)
{
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->entries[i].key, key) == 0) {
            char *v = ini_dup(value);
            if (!v) return 0;
            free(cfg->entries[i].value);
            cfg->entries[i].value = v;
            return 1;
        }
    }

    if (cfg->count == cfg->cap) {
        size_t ncap = cfg->cap ? cfg->cap * 2 : 8;
        IniEntry *grown = realloc(cfg->entries, ncap * sizeof *grown);
        if (!grown) return 0;
        cfg->entries = grown;
        cfg->cap = ncap;
    }

    char *k = ini_dup(key);
    char *v = ini_dup(value);
    if (!k || !v) { free(k); free(v); return 0; }

    cfg->entries[cfg->count].key = k;
    cfg->entries[cfg->count].value = v;
    cfg->count++;
    return 1;
}

static inline void ini_discard(Ini *cfg)
{
    if (!cfg) return;
    for (size_t i = 0; i < cfg->count; i++) {
        free(cfg->entries[i].key);
        free(cfg->entries[i].value);
    }
    free(cfg->entries);
    free(cfg);
}

/* ------------------------------------------------------------------ */
/* public API                                                          */
/* ------------------------------------------------------------------ */

/* Loads path. Returns NULL if the file cannot be opened or memory runs out. */
static inline Ini *ini_load(const char *path)
{
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return NULL;

    Ini *cfg = calloc(1, sizeof *cfg);
    if (!cfg) { fclose(f); return NULL; }

    char *line;
    while ((line = ini_readline(f)) != NULL) {
        ini_trim(line);

        char *p = line;
        while (*p == ' ' || *p == '\t') p++;

        if (*p == '\0' || *p == '#') { free(line); continue; }

        char *eq = strchr(p, '=');
        if (!eq) { free(line); continue; }   /* malformed line */
        *eq = '\0';

        char *key = ini_trim(p);
        char *val = ini_trim(eq + 1);
        if (*key == '\0') { free(line); continue; }

        if (!ini_store(cfg, key, val)) {
            free(line);
            ini_discard(cfg);
            fclose(f);
            return NULL;
        }
        free(line);
    }

    fclose(f);
    return cfg;
}

/* Value for key, or def when the key is absent. Never NULL unless def is. */
static inline const char *ini_get(const Ini *cfg, const char *key,
                                  const char *def)
{
    if (!cfg || !key) return def;
    for (size_t i = 0; i < cfg->count; i++)
        if (strcmp(cfg->entries[i].key, key) == 0)
            return cfg->entries[i].value;
    return def;
}

/* Integer value for key, or def when absent or not a plain decimal number. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v || *v == '\0') return def;

    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v) return def;                    /* nothing parsed */
    while (*end == ' ' || *end == '\t') end++;
    if (*end != '\0') return def;                /* trailing junk */
    if (n < INT_MIN || n > INT_MAX) return def;  /* out of range */

    return (int)n;
}

/* Frees everything ini_load allocated. Safe with NULL. */
static inline void ini_free(Ini *cfg)
{
    ini_discard(cfg);
}

#endif /* INI_H */