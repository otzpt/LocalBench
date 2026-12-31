/*
 * ini.h -- tiny header-only reader for simple "key = value" config files.
 *
 * Everything is static inline, so you can #include this file in as many .c
 * files as you like: each translation unit gets its own private copy of the
 * code and nothing collides at link time. Load and free an Ini within the
 * same .c file; don't pass the pointer between translation units.
 *
 * File format:
 *   - one "key = value" pair per line
 *   - the value is everything after the FIRST '=', so it may contain '='
 *   - spaces and tabs around keys and values are ignored
 *   - blank lines and lines starting (after any spaces) with '#' are ignored
 *   - lines without a '=' are ignored
 *   - if a key is repeated, the last value wins
 *   - '\r' counts as whitespace, so CRLF (Windows) files work too
 *
 * Example:
 *   Ini *cfg = ini_load("app.ini");
 *   if (cfg == NULL) {
 *       fprintf(stderr, "cannot read app.ini\n");
 *       return 1;
 *   }
 *   const char *name = ini_get(cfg, "name", "anonymous");
 *   int port = ini_get_int(cfg, "port", 8080);
 *   ini_free(cfg);
 *
 * Requires C99 or later. Public domain: do whatever you want with it.
 */

#ifndef INI_H
#define INI_H

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *key;
    char *value;
} IniPair;

typedef struct {
    IniPair *pairs;
    int count;
    int cap;
} Ini;

/* ---------------- internal helpers (not part of the API) ---------------- */

static inline int ini_is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == '\v' || c == '\f';
}

static inline char *ini_lskip(char *s)
{
    while (ini_is_space((unsigned char)*s))
        s++;
    return s;
}

/* Strip leading and trailing whitespace from s, in place. */
static inline void ini_trim(char *s)
{
    char *start = ini_lskip(s);
    char *end = s + strlen(s);
    while (end > start && ini_is_space((unsigned char)end[-1]))
        end--;
    *end = '\0';
    if (start != s)
        memmove(s, start, (size_t)(end - start) + 1);
}

static inline char *ini_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = (char *)malloc(n);
    if (copy != NULL)
        memcpy(copy, s, n);
    return copy;
}

/* Parse one NUL-terminated line and store it in cfg.
 * Returns 1 if stored, 0 if the line was ignored, -1 on out-of-memory. */
static inline int ini_parse_line(Ini *cfg, char *line)
{
    char *p = ini_lskip(line);
    char *eq, *k, *v;
    int i;

    if (*p == '\0' || *p == '#')
        return 0;                      /* blank line or comment */

    eq = strchr(p, '=');
    if (eq == NULL)
        return 0;                      /* not a "key = value" line */

    *eq = '\0';
    ini_trim(p);                       /* key part  */
    ini_trim(eq + 1);                  /* value part */
    if (*p == '\0')
        return 0;                      /* empty key */

    for (i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->pairs[i].key, p) == 0) {
            char *nv = ini_strdup(eq + 1);
            if (nv == NULL)
                return -1;
            free(cfg->pairs[i].value);
            cfg->pairs[i].value = nv;  /* repeated key: last one wins */
            return 1;
        }
    }

    if (cfg->count == cfg->cap) {
        int newcap = cfg->cap > 0 ? cfg->cap * 2 : 8;
        IniPair *grown = (IniPair *)realloc(cfg->pairs,
                                            (size_t)newcap * sizeof(IniPair));
        if (grown == NULL)
            return -1;
        cfg->pairs = grown;
        cfg->cap = newcap;
    }

    k = ini_strdup(p);
    v = ini_strdup(eq + 1);
    if (k == NULL || v == NULL) {
        free(k);
        free(v);
        return -1;
    }
    cfg->pairs[cfg->count].key = k;
    cfg->pairs[cfg->count].value = v;
    cfg->count++;
    return 1;
}

/* ------------------------------ public API ------------------------------ */

/* Free everything ini_load allocated. Safe to call with NULL. */
static inline void ini_free(Ini *cfg)
{
    int i;
    if (cfg == NULL)
        return;
    for (i = 0; i < cfg->count; i++) {
        free(cfg->pairs[i].key);
        free(cfg->pairs[i].value);
    }
    free(cfg->pairs);
    free(cfg);
}

/*
 * Load and parse the file at path.
 * Returns NULL if the file cannot be opened or read (or memory ran out).
 * An empty file still yields a valid, empty Ini.
 * Strings returned by ini_get/ini_get_int stay valid until ini_free(cfg).
 */
static inline Ini *ini_load(const char *path)
{
    FILE *f;
    Ini *cfg;
    char *buf, *p;
    size_t cap, len;

    if (path == NULL)
        return NULL;

    f = fopen(path, "rb");
    if (f == NULL)
        return NULL;

    cap = 4096;
    buf = (char *)malloc(cap);
    if (buf == NULL) {
        fclose(f);
        return NULL;
    }

    /* Slurp the whole file; values may be of any length. */
    len = 0;
    for (;;) {
        if (len + 1 >= cap) {
            size_t ncap = cap * 2;
            char *grown = (char *)realloc(buf, ncap);
            if (grown == NULL) {
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = grown;
            cap = ncap;
        }
        size_t n = fread(buf + len, 1, cap - len - 1, f);
        if (n == 0) {
            if (ferror(f)) {
                free(buf);
                fclose(f);
                return NULL;
            }
            break;
        }
        len += n;
    }
    buf[len] = '\0';
    fclose(f);

    cfg = (Ini *)malloc(sizeof(Ini));
    if (cfg == NULL) {
        free(buf);
        return NULL;
    }
    cfg->pairs = NULL;
    cfg->count = 0;
    cfg->cap = 0;

    /* Parse line by line, in place ('\n' becomes '\0'). */
    p = buf;
    while (*p != '\0') {
        char *nl = strchr(p, '\n');
        if (nl != NULL)
            *nl = '\0';
        if (ini_parse_line(cfg, p) < 0) {
            free(buf);
            ini_free(cfg);
            return NULL;
        }
        if (nl == NULL)
            break;
        p = nl + 1;
    }

    free(buf);
    return cfg;
}

/*
 * Look up key (case sensitive) and return its text, or def if the key is
 * missing or cfg is NULL. The returned pointer belongs to cfg: do not free
 * it, and it is invalid after ini_free(cfg).
 */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    int i;
    if (cfg == NULL || key == NULL)
        return def;
    for (i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->pairs[i].key, key) == 0)
            return cfg->pairs[i].value;
    }
    return def;
}

/*
 * Look up key and return its value as an int.
 * Returns def if the key is missing, cfg is NULL, or the value is not a
 * plain base-10 integer ("12abc", "0x1F", "", "one", ... are not numbers).
 * Values too large/small for int are clamped to INT_MAX / INT_MIN.
 */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *s = ini_get(cfg, key, NULL);
    char *end;
    long v;

    if (s == NULL || *s == '\0')
        return def;

    v = strtol(s, &end, 10);
    if (end == s || *end != '\0')
        return def;                    /* not a plain number */
    if (v > INT_MAX)
        return INT_MAX;
    if (v < INT_MIN)
        return INT_MIN;
    return (int)v;
}

#endif /* INI_H */