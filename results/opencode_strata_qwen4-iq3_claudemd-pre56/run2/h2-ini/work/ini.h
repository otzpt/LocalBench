/*
 * ini.h - minimal header-only .ini reader.
 *
 * Format: one "key = value" per line.
 *  - blank lines and # comments are ignored (# must be the first
 *    non-whitespace character on the line)
 *  - whitespace around the key and the value is stripped
 *  - the first '=' in a line separates key from value; the value may
 *    contain further '='
 *  - repeated keys: the last occurrence wins
 *  - lines without a '=' are ignored, as are empty keys
 *  - \r\n line endings are handled (the \r is trimmed)
 *
 * Usage:
 *    #include "ini.h"
 *
 *    Ini *cfg = ini_load("file.ini");   // NULL if the file cannot be opened
 *    const char *name = ini_get(cfg, "name", "default");
 *    int level = ini_get_int(cfg, "level", 5);
 *    ini_free(cfg);
 *
 * Header-only: every function is static inline with internal linkage, so
 * the header can be included in any number of .c files. Strings returned
 * by ini_get belong to cfg and stay valid until ini_free(cfg).
 */

#ifndef INI_H
#define INI_H

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct IniEntry {
    char *key;
    char *val;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

static inline char *ini_dup(const char *s) {
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d != NULL)
        memcpy(d, s, n);
    return d;
}

/* Strips spaces, tabs and CR in place; returns the trimmed start. */
static inline char *ini_trim(char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\r')
        s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        s[--n] = '\0';
    return s;
}

static inline const char *ini_find(const Ini *cfg, const char *key) {
    if (cfg == NULL || key == NULL)
        return NULL;
    for (const IniEntry *e = cfg->head; e != NULL; e = e->next) {
        if (strcmp(e->key, key) == 0)
            return e->val;
    }
    return NULL;
}

/* Prepends, so ini_find returns the last entry for repeated keys. */
static inline int ini_add(Ini *cfg, const char *key, const char *val) {
    IniEntry *e = malloc(sizeof *e);
    if (e == NULL)
        return 0;
    e->key = ini_dup(key);
    e->val = ini_dup(val);
    if (e->key == NULL || e->val == NULL) {
        free(e->key);
        free(e->val);
        free(e);
        return 0;
    }
    e->next = cfg->head;
    cfg->head = e;
    return 1;
}

/* Parses one line in place. Returns 0 only on allocation failure. */
static inline int ini_parse_line(Ini *cfg, char *line) {
    char *s = ini_trim(line);
    if (*s == '\0' || *s == '#')
        return 1;
    char *eq = strchr(s, '=');
    if (eq == NULL)
        return 1;
    *eq = '\0';
    char *key = ini_trim(s);
    if (*key == '\0')
        return 1;
    return ini_add(cfg, key, ini_trim(eq + 1));
}

static inline void ini_free(Ini *cfg) {
    if (cfg == NULL)
        return;
    IniEntry *e = cfg->head;
    while (e != NULL) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->val);
        free(e);
        e = next;
    }
    free(cfg);
}

static inline Ini *ini_load(const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return NULL;

    Ini *cfg = NULL;
    char *buf = NULL;
    size_t cap = 256, len = 0;
    int ok = 0;
    int c;

    cfg = malloc(sizeof *cfg);
    if (cfg == NULL)
        goto done;
    cfg->head = NULL;
    buf = malloc(cap);
    if (buf == NULL)
        goto done;

    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {
            buf[len] = '\0';
            if (ini_parse_line(cfg, buf) == 0)
                goto done;
            len = 0;
        } else {
            if (len + 1 >= cap) {
                char *nb = realloc(buf, cap * 2);
                if (nb == NULL)
                    goto done;
                buf = nb;
                cap *= 2;
            }
            buf[len++] = (char)c;
        }
    }
    if (len > 0) { /* last line without a trailing newline */
        buf[len] = '\0';
        if (ini_parse_line(cfg, buf) == 0)
            goto done;
    }
    ok = 1;

done:
    free(buf);
    fclose(f);
    if (!ok) {
        ini_free(cfg);
        cfg = NULL;
    }
    return cfg;
}

/* Returns the value for key, or def if the key is missing. The returned
 * string belongs to cfg; do not free it. */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def) {
    const char *v = ini_find(cfg, key);
    return v != NULL ? v : def;
}

/* Base-10 integer. Returns def if the key is missing, the value is empty,
 * not a valid integer, or out of int range. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def) {
    const char *v = ini_find(cfg, key);
    if (v == NULL)
        return def;
    char *end;
    errno = 0;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || errno == ERANGE)
        return def;
    if (n < INT_MIN || n > INT_MAX)
        return def;
    return (int)n;
}

#endif /* INI_H */
