/*
 * ini.h -- tiny, header-only reader for "key = value" config files.
 *
 * Include it in as many .c files as you need. Everything is `static inline`,
 * so each translation unit gets its own copy and there are no linker clashes.
 *
 * Example:
 *
 *     #include "ini.h"
 *
 *     Ini *cfg = ini_load("file.ini");        // NULL if the file can't be opened
 *     if (!cfg) { ... }                       // handle the error
 *
 *     const char *host = ini_get(cfg, "host", "localhost");
 *     int port         = ini_get_int(cfg, "port", 8080);
 *
 *     ini_free(cfg);
 *
 * Parsing rules:
 *   - blank lines and lines starting with '#' are ignored (leading spaces ok)
 *   - spaces around the key and the value are ignored
 *   - the value starts after the first '=' and may contain '=' itself
 *   - values can be of any length (lines are buffered dynamically)
 *   - if a key appears more than once, the last occurrence wins
 *   - a line without '=' is ignored; a line with an empty key is ignored
 *   - CRLF line endings are handled
 */

#ifndef INI_H
#define INI_H

#include <ctype.h>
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

/* strdup() duplicate, to stay portable (strdup is POSIX-only). */
static inline char *ini_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p)
        memcpy(p, s, n);
    return p;
}

/* Strips surrounding whitespace in place; returns the trimmed start. */
static inline char *ini_trim(char *s)
{
    while (*s && isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1]))
        n--;
    s[n] = '\0';
    return s;
}

/* Insert or overwrite. Returns 1 on success, 0 on allocation failure. */
static inline int ini_set(Ini *cfg, const char *key, const char *val)
{
    for (IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *nv = ini_strdup(val);
            if (!nv)
                return 0;
            free(e->val);
            e->val = nv;
            return 1;
        }
    }
    IniEntry *e = malloc(sizeof *e);
    if (!e)
        return 0;
    e->key = ini_strdup(key);
    e->val = ini_strdup(val);
    if (!e->key || !e->val) {
        free(e->key);
        free(e->val);
        free(e);
        return 0;
    }
    e->next = cfg->head;
    cfg->head = e;
    return 1;
}

/* Parses one line into cfg. Returns 1 if handled/skipped, 0 on OOM. */
static inline int ini_parse_line(Ini *cfg, char *line)
{
    char *p = ini_trim(line);
    if (*p == '\0' || *p == '#')
        return 1;

    char *eq = strchr(p, '=');
    if (!eq)
        return 1;                  /* no '=' -> ignore the line */

    *eq = '\0';
    char *key = ini_trim(p);
    char *val = ini_trim(eq + 1);
    if (*key == '\0')
        return 1;                  /* empty key -> ignore */

    return ini_set(cfg, key, val);
}

/* Frees everything ini_load allocated. Passing NULL is safe. */
static inline void ini_free(Ini *cfg)
{
    if (!cfg)
        return;
    for (IniEntry *e = cfg->head; e; ) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->val);
        free(e);
        e = next;
    }
    free(cfg);
}

/* Loads a config file. Returns NULL if it can't be opened or read. */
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

    size_t cap = 256, len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        fclose(f);
        free(cfg);
        return NULL;
    }

    int ok = 1;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {
            buf[len] = '\0';
            if (!ini_parse_line(cfg, buf)) {
                ok = 0;
                break;
            }
            len = 0;
        } else {
            if (len + 1 >= cap) {
                char *grown = realloc(buf, cap * 2);
                if (!grown) {
                    ok = 0;
                    break;
                }
                buf = grown;
                cap *= 2;
            }
            buf[len++] = (char)c;
        }
    }
    if (ok && len > 0) {           /* last line without a trailing newline */
        buf[len] = '\0';
        ok = ini_parse_line(cfg, buf);
    }
    if (ok && ferror(f))
        ok = 0;                    /* read error, e.g. path is a directory */

    free(buf);
    fclose(f);
    if (!ok) {
        ini_free(cfg);
        return NULL;
    }
    return cfg;
}

/* Returns the value for key, or def if cfg is NULL or the key is missing.
 * The returned pointer is owned by cfg and stays valid until ini_free(cfg). */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    if (!cfg)
        return def;
    for (const IniEntry *e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->val;
    return def;
}

/* Same as ini_get, but parses an int. Returns def if the key is missing,
 * the value is not a plain integer, or the number is out of int range. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v)
        return def;
    char *end;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0')
        return def;
    if (n < INT_MIN || n > INT_MAX)
        return def;
    return (int)n;
}

#endif /* INI_H */