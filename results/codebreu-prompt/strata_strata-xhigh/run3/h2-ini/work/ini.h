/*
 * ini.h -- tiny read-only INI reader (header only).
 *
 * Include it in as many .c files as you like: every symbol here is `static`
 * (internal linkage), so each translation unit gets its own private copy and
 * the linker never sees duplicate definitions.
 *
 * File format:
 *
 *     key = value
 *     # comment line
 *     (blank lines are ignored)
 *
 *   - the key is everything before the FIRST '=', with surrounding spaces and
 *     tabs removed;
 *   - the value is everything after that first '=' (it may contain '='), with
 *     surrounding spaces and tabs removed;
 *   - if a key appears more than once, the LAST value wins;
 *   - key lookup is case sensitive;
 *   - lines without a '=' are skipped;
 *   - CR LF line endings are handled.
 *
 * Example:
 *
 *     Ini *cfg = ini_load("game.ini");
 *     if (cfg == NULL) {
 *         fprintf(stderr, "cannot open game.ini\n");
 *         return 1;
 *     }
 *
 *     const char *name  = ini_get(cfg, "name", "anonymous");
 *     int         level = ini_get_int(cfg, "level", 5);
 *
 *     ini_free(cfg);
 */

#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* Keep the compiler quiet when a .c file includes this header but only uses
 * part of the API (e.g. no ini_get_int call anywhere in that file). */
#if defined(__GNUC__)
#define INI_DEF static __attribute__((unused))
#else
#define INI_DEF static
#endif

#define INI_LINE_CAP 256

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
    IniEntry *tail;
    size_t count;
} Ini;

/* ini_load() needs to clean up on failure, so declare it up front. */
INI_DEF void ini_free(Ini *cfg);

/* ---- internal helpers ---- */

INI_DEF char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy != NULL) {
        memcpy(copy, s, n);
    }
    return copy;
}

/* Reads one line from fp into *buf (capacity *cap), returning the line with
 * its '\n' kept, or NULL at end of file / on error. The buffer grows as needed,
 * so values of any length are fine. */
INI_DEF char *ini_read_line(FILE *fp, char **buf, size_t *cap)
{
    size_t len = 0;
    int c;

    for (;;) {
        if (len + 1 >= *cap) {
            size_t ncap = *cap * 2;
            char *grown = realloc(*buf, ncap);
            if (grown == NULL) {
                return NULL;
            }
            *buf = grown;
            *cap = ncap;
        }

        c = fgetc(fp);
        if (c == EOF) {
            if (len == 0) {
                return NULL; /* clean end of file */
            }
            break;           /* last line has no newline */
        }

        (*buf)[len++] = (char)c;
        if (c == '\n') {
            break;
        }
    }

    (*buf)[len] = '\0';
    return *buf;
}

/* Appends key/value as a new entry, or replaces the value of an existing key
 * (so the last occurrence of a key wins) and keeps the file order. */
INI_DEF int ini_set(Ini *cfg, const char *key, const char *value)
{
    for (IniEntry *e = cfg->head; e != NULL; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *nv = ini_dup(value);
            if (nv == NULL) {
                return 0;
            }
            free(e->value);
            e->value = nv;
            return 1;
        }
    }

    char *nk = ini_dup(key);
    if (nk == NULL) {
        return 0;
    }
    char *nv = ini_dup(value);
    if (nv == NULL) {
        free(nk);
        return 0;
    }

    IniEntry *e = malloc(sizeof *e);
    if (e == NULL) {
        free(nk);
        free(nv);
        return 0;
    }
    e->key = nk;
    e->value = nv;
    e->next = NULL;

    if (cfg->tail == NULL) {
        cfg->head = e;
    } else {
        cfg->tail->next = e;
    }
    cfg->tail = e;
    cfg->count++;
    return 1;
}

/* ---- public API ---- */

/* Loads and parses path. Returns NULL if the file cannot be opened or if
 * memory runs out. The returned Ini must be released with ini_free(). */
INI_DEF Ini *ini_load(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return NULL;
    }

    Ini *cfg = malloc(sizeof *cfg);
    if (cfg == NULL) {
        fclose(fp);
        return NULL;
    }
    cfg->head = NULL;
    cfg->tail = NULL;
    cfg->count = 0;

    char *line = malloc(INI_LINE_CAP);
    size_t cap = INI_LINE_CAP;
    if (line == NULL) {
        free(cfg);
        fclose(fp);
        return NULL;
    }

    for (;;) {
        char *raw = ini_read_line(fp, &line, &cap);
        if (raw == NULL) {
            break;
        }

        /* drop the line ending */
        size_t len = strlen(raw);
        while (len > 0 && (raw[len - 1] == '\n' || raw[len - 1] == '\r')) {
            raw[--len] = '\0';
        }

        /* skip leading whitespace: blank lines and comments */
        char *p = raw;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0' || *p == '#') {
            continue;
        }

        char *eq = strchr(p, '=');
        if (eq == NULL) {
            continue; /* no '=', not a key/value line */
        }
        *eq = '\0';

        /* trim the key */
        char *kend = eq;
        while (kend > p && (kend[-1] == ' ' || kend[-1] == '\t')) {
            kend--;
        }
        *kend = '\0';
        if (p == kend) {
            continue; /* empty key */
        }

        /* trim the value */
        char *val = eq + 1;
        while (*val == ' ' || *val == '\t') {
            val++;
        }
        size_t vlen = strlen(val);
        while (vlen > 0 && (val[vlen - 1] == ' ' || val[vlen - 1] == '\t')) {
            val[--vlen] = '\0';
        }

        if (!ini_set(cfg, p, val)) {
            free(line);
            fclose(fp);
            ini_free(cfg);
            return NULL;
        }
    }

    int read_error = ferror(fp);
    free(line);
    fclose(fp);

    if (read_error) {
        ini_free(cfg);
        return NULL;
    }
    return cfg;
}

/* Returns the text stored for key, or def when the key is absent.
 * The returned pointer belongs to cfg: it stays valid until ini_free(cfg). */
INI_DEF const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    if (cfg == NULL || key == NULL) {
        return def;
    }
    for (const IniEntry *e = cfg->head; e != NULL; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            return e->value;
        }
    }
    return def;
}

/* Returns the integer stored for key, or def when the key is absent, the value
 * is not a plain integer, or the number does not fit in an int. */
INI_DEF int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (v == NULL) {
        return def;
    }

    char *end;
    long n = strtol(v, &end, 10);
    if (end == v) {
        return def; /* nothing parseable at the start */
    }
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != '\0') {
        return def; /* trailing junk, e.g. "12abc" or "0x10" */
    }
    if (n < (long)INT_MIN || n > (long)INT_MAX) {
        return def;
    }
    return (int)n;
}

/* Frees everything ini_load() allocated. Safe with NULL. */
INI_DEF void ini_free(Ini *cfg)
{
    if (cfg == NULL) {
        return;
    }
    IniEntry *e = cfg->head;
    while (e != NULL) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
    free(cfg);
}

#endif /* INI_H */