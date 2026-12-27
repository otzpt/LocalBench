/*
 * ini.h - tiny header-only INI reader (key = value lines)
 *
 * Include this in any number of .c files; everything is static inline,
 * so no duplicate symbols and no separate implementation file needed.
 *
 * Usage:
 *   #include "ini.h"
 *
 *   Ini *cfg = ini_load("file.ini");   // NULL if the file can't be opened
 *   const char *name = ini_get(cfg, "name", "default");
 *   int level = ini_get_int(cfg, "level", 5);
 *   ini_free(cfg);
 *
 * Rules:
 *   - blank lines and lines starting with '#' (after optional spaces) are ignored
 *   - surrounding whitespace around key and value is trimmed
 *   - value is everything after the FIRST '=', so it may contain '='
 *   - if a key repeats, the last occurrence wins
 */

#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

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
    size_t len = strlen(s) + 1;
    char *dup = (char *)malloc(len);
    if (dup) memcpy(dup, s, len);
    return dup;
}

/* trim spaces/tabs in-place, returns pointer into the buffer */
static inline char *ini_trim(char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\r' || s[n-1] == '\n'))
        s[--n] = '\0';
    return s;
}

static inline void ini_put(Ini *cfg, const char *key, const char *value)
{
    IniEntry *e;
    for (e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {   /* repeated key: last one wins */
            char *v = ini_strdup(value);
            if (v) { free(e->value); e->value = v; }
            return;
        }
    }
    e = (IniEntry *)malloc(sizeof(IniEntry));
    if (!e) return;
    e->key = ini_strdup(key);
    e->value = ini_strdup(value);
    if (!e->key || !e->value) { free(e->key); free(e->value); free(e); return; }
    e->next = cfg->head;
    cfg->head = e;
}

static inline void ini_parse_line(Ini *cfg, char *line)
{
    char *p = ini_trim(line);
    if (*p == '\0' || *p == '#') return;            /* blank / comment */

    char *eq = strchr(p, '=');
    if (!eq) return;                                /* no '=', skip */

    *eq = '\0';
    char *key = ini_trim(p);
    char *value = ini_trim(eq + 1);
    if (*key == '\0') return;                       /* no key, skip */

    ini_put(cfg, key, value);
}

static inline Ini *ini_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return NULL;

    Ini *cfg = (Ini *)malloc(sizeof(Ini));
    if (!cfg) { fclose(f); return NULL; }
    cfg->head = NULL;

    char *line = NULL;
    size_t cap = 0;
    size_t len = 0;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {                            /* end of line */
            if (len > 0) {
                line[len] = '\0';
                ini_parse_line(cfg, line);
            }
            len = 0;
            continue;
        }
        if (len + 1 >= cap) {                       /* grow buffer */
            cap = cap ? cap * 2 : 128;
            char *grown = (char *)realloc(line, cap);
            if (!grown) break;                      /* OOM: stop reading */
            line = grown;
        }
        line[len++] = (char)c;
    }
    if (len > 0) {                                  /* last line w/o newline */
        line[len] = '\0';
        ini_parse_line(cfg, line);
    }
    free(line);
    fclose(f);
    return cfg;
}

static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    const IniEntry *e;
    if (!cfg) return def;
    for (e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0) return e->value;
    return def;
}

static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v || *v == '\0') return def;

    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0') return def;       /* not a number */
    return (int)n;
}

static inline void ini_free(Ini *cfg)
{
    if (!cfg) return;
    IniEntry *e = cfg->head;
    while (e) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
    free(cfg);
}

#endif /* INI_H */