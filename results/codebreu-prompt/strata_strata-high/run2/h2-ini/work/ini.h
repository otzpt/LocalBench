/*
 * ini.h - tiny header-only INI reader.
 *
 * Format: "key = value" per line.
 *   - blank lines and lines starting with '#' are ignored
 *   - spaces around the key and value are stripped
 *   - everything after the first '=' is the value (values may contain '=')
 *   - if a key repeats, the last value wins
 *
 * Usage:
 *   #include "ini.h"
 *
 *   Ini *cfg = ini_load("file.ini");          // NULL if the file can't be opened
 *   const char *name = ini_get(cfg, "name", "default");
 *   int count = ini_get_int(cfg, "count", 5); // default also if value isn't a number
 *   ini_free(cfg);
 *
 * All functions are static, so the header can be included in any number
 * of .c files without link errors. Compile with -std=c99 or later.
 */

#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

static inline char *ini_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p)
        memcpy(p, s, n);
    return p;
}

/* Strips leading and trailing whitespace in place; returns pointer into s. */
static inline char *ini_trim(char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
    return s;
}

/* Reads one line from f (no newline included). NULL on EOF or error. */
static inline char *ini_read_line(FILE *f)
{
    size_t cap = 64, len = 0;
    char *buf = malloc(cap);
    if (!buf)
        return NULL;

    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n')
            break;
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) {
                free(buf);
                return NULL;
            }
            buf = nb;
        }
        buf[len++] = (char)c;
    }
    buf[len] = '\0';
    if (c == EOF && len == 0) {
        free(buf);
        return NULL;
    }
    return buf;
}

/* Inserts or replaces a key; last write wins. */
static inline void ini_set(Ini *cfg, const char *key, const char *value)
{
    for (IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *nv = ini_strdup(value);
            if (!nv)
                return;
            free(e->value);
            e->value = nv;
            return;
        }
    }
    IniEntry *n = malloc(sizeof *n);
    if (!n)
        return;
    n->key = ini_strdup(key);
    n->value = ini_strdup(value);
    if (!n->key || !n->value) {
        free(n->key);
        free(n->value);
        free(n);
        return;
    }
    n->next = cfg->head;
    cfg->head = n;
}

static inline void ini_free_entry(IniEntry *e)
{
    while (e) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
}

/* Loads and parses a config file. Returns NULL if the file can't be opened. */
static inline Ini *ini_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return NULL;

    Ini *cfg = malloc(sizeof *cfg);
    if (!cfg) {
        fclose(f);
        return NULL;
    }
    cfg->head = NULL;

    char *line;
    while ((line = ini_read_line(f)) != NULL) {
        char *t = ini_trim(line);
        if (*t == '\0' || *t == '#') {
            free(line);
            continue;
        }
        char *eq = strchr(t, '=');
        if (!eq) {
            free(line);
            continue;
        }
        *eq = '\0';
        ini_set(cfg, ini_trim(t), ini_trim(eq + 1));
        free(line);
    }

    fclose(f);
    return cfg;
}

static inline const char *ini_find(const Ini *cfg, const char *key)
{
    if (!cfg)
        return NULL;
    for (const IniEntry *e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->value;
    return NULL;
}

/* Returns the value for key, or def if the key is missing (or cfg is NULL). */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    const char *v = ini_find(cfg, key);
    return v ? v : def;
}

/* Returns the value for key parsed as an int, or def if the key is missing
 * or the value is not a valid integer. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_find(cfg, key);
    if (!v || *v == '\0')
        return def;

    char *end;
    long n = strtol(v, &end, 10);
    if (*end != '\0' || n < INT_MIN || n > INT_MAX)
        return def;
    return (int)n;
}

/* Frees a config loaded with ini_load(). Safe to pass NULL. */
static inline void ini_free(Ini *cfg)
{
    if (!cfg)
        return;
    ini_free_entry(cfg->head);
    free(cfg);
}

#endif /* INI_H */