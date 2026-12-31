/*
 * ini.h -- minimal INI reader, header-only.
 *
 * Supported format: "key = value" lines. Blank lines and lines starting
 * with '#' are ignored. Whitespace around the key and the value is
 * trimmed. The value is everything after the first '=', so it may
 * contain '=' itself. If a key repeats, the last value wins.
 * Lines without '=', lines with an empty key are skipped.
 *
 * Include it in one .c file as the owner of the implementation:
 *
 *     #include "ini.h"
 *
 * All functions are static inline, so including this header in several
 * .c files is safe (no duplicate symbols, no unused-function warnings).
 */

#ifndef INI_H
#define INI_H

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *key;
    char *val;
} IniEntry;

typedef struct {
    IniEntry *entries;
    size_t    count;
    size_t    cap;
} Ini;

/* Frees everything the Ini owns. Safe to call with NULL. */
static inline void ini_free(Ini *cfg)
{
    if (!cfg)
        return;
    for (size_t i = 0; i < cfg->count; i++) {
        free(cfg->entries[i].key);
        free(cfg->entries[i].val);
    }
    free(cfg->entries);
    free(cfg);
}

/* Copies n bytes from s into a NUL-terminated heap string. */
static inline char *ini_dup_n(const char *s, size_t n)
{
    char *d = malloc(n + 1);
    if (!d)
        return NULL;
    memcpy(d, s, n);
    d[n] = '\0';
    return d;
}

/* Returns a pointer just past the first '=' in [s, end), or NULL. */
static inline char *ini_find_eq(const char *s, const char *end)
{
    for (const char *p = s; p < end; p++) {
        if (*p == '=')
            return (char *)p;
    }
    return NULL;
}

/* Finds an existing key of the given length, returns its index or
 * (size_t)-1. The key does not have to be NUL-terminated. */
static inline size_t ini_find(const Ini *cfg, const char *key, size_t keylen)
{
    for (size_t i = 0; i < cfg->count; i++) {
        if (strlen(cfg->entries[i].key) == keylen &&
            memcmp(cfg->entries[i].key, key, keylen) == 0)
            return i;
    }
    return (size_t)-1;
}

/* Appends or replaces one key/value pair given as ranges. Returns 0 on
 * success, -1 on allocation failure. */
static inline int ini_set(Ini *cfg, const char *key, const char *key_end,
                          const char *val, const char *val_end)
{
    size_t keylen = (size_t)(key_end - key);
    char *k = ini_dup_n(key, keylen);
    char *v = ini_dup_n(val, (size_t)(val_end - val));
    if (!k || !v) {
        free(k);
        free(v);
        return -1;
    }

    size_t i = ini_find(cfg, key, keylen);
    if (i != (size_t)-1) {
        /* Last value wins: replace the old one. */
        free(cfg->entries[i].val);
        cfg->entries[i].val = v;
        free(k);
        return 0;
    }

    if (cfg->count == cfg->cap) {
        size_t ncap = cfg->cap ? cfg->cap * 2 : 8;
        IniEntry *ne = realloc(cfg->entries, ncap * sizeof *ne);
        if (!ne) {
            free(k);
            free(v);
            return -1;
        }
        cfg->entries = ne;
        cfg->cap = ncap;
    }
    cfg->entries[cfg->count].key = k;
    cfg->entries[cfg->count].val = v;
    cfg->count++;
    return 0;
}

/* Loads a config file. Returns NULL if the file cannot be opened or if
 * a memory allocation fails. */
static inline Ini *ini_load(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;

    Ini *cfg = malloc(sizeof *cfg);
    if (!cfg) {
        fclose(f);
        return NULL;
    }
    cfg->entries = NULL;
    cfg->count = 0;
    cfg->cap = 0;

    /* Read the whole file so values of any length are supported. */
    char *buf = NULL;
    size_t size = 0, used = 0;
    for (;;) {
        if (used == size) {
            size_t nsize = size ? size * 2 : 4096;
            char *nbuf = realloc(buf, nsize);
            if (!nbuf) {
                free(buf);
                ini_free(cfg);
                fclose(f);
                return NULL;
            }
            buf = nbuf;
            size = nsize;
        }
        size_t n = fread(buf + used, 1, size - used, f);
        if (n == 0) {
            if (ferror(f)) {
                free(buf);
                ini_free(cfg);
                fclose(f);
                return NULL;
            }
            break;
        }
        used += n;
    }
    fclose(f);

    /* Parse line by line. */
    char *p = buf;
    char *end = buf + used;
    while (p < end) {
        char *nl = memchr(p, '\n', (size_t)(end - p));
        char *line_end = nl ? nl : end;

        /* Trim trailing whitespace (covers \r\n files too). */
        while (line_end > p &&
               (*(line_end - 1) == ' ' || *(line_end - 1) == '\t' ||
                *(line_end - 1) == '\r'))
            line_end--;

        const char *s = p;
        while (s < line_end && (*s == ' ' || *s == '\t'))
            s++;

        if (s < line_end && *s != '#') {
            char *eq = ini_find_eq(s, line_end);
            if (eq) {
                /* Trim trailing whitespace from the key. */
                const char *key_end = eq;
                while (key_end > s &&
                       (*(key_end - 1) == ' ' || *(key_end - 1) == '\t'))
                    key_end--;

                /* Trim leading whitespace from the value. */
                const char *val = eq + 1;
                while (val < line_end && (*val == ' ' || *val == '\t'))
                    val++;

                if (key_end > s && ini_set(cfg, s, key_end, val, line_end) < 0) {
                    free(buf);
                    ini_free(cfg);
                    return NULL;
                }
            }
            /* No '=' or empty key: skip the line. */
        }

        p = nl ? nl + 1 : end;
    }
    free(buf);
    return cfg;
}

/* Returns the stored text for key, or def if the key is absent.
 * The returned pointer belongs to cfg; valid until ini_free. */
static inline const char *ini_get(const Ini *cfg, const char *key,
                                  const char *def)
{
    if (!cfg)
        return def;
    size_t i = ini_find(cfg, key, strlen(key));
    return i == (size_t)-1 ? def : cfg->entries[i].val;
}

/* Returns the value of key parsed as int. Returns def if the key is
 * absent, the value is empty, it is not a valid integer, or it is
 * out of int range. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v || *v == '\0')
        return def;

    errno = 0;
    char *endp;
    long n = strtol(v, &endp, 10);
    if (errno != 0 || *endp != '\0' ||
        n < (long)INT_MIN || n > (long)INT_MAX)
        return def;
    return (int)n;
}

#endif /* INI_H */
