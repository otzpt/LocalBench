/*
 * ini.h -- tiny, header-only config file reader for "key = value" lines.
 *
 * Include this header in every .c file that needs it. All functions are
 * `static inline`, so including it in multiple translation units is safe:
 * no linker conflicts, no need to define anything in exactly one file.
 * Requires C99 or later (also works from C++).
 *
 * Quick start:
 *
 *     Ini *cfg = ini_load("file.ini");
 *     if (!cfg) { ... }   // file could not be opened
 *
 *     const char *name = ini_get(cfg, "name", "anonymous");
 *     int ports        = ini_get_int(cfg, "ports", 5);
 *
 *     ini_free(cfg);
 *
 * File format:
 *   - one "key = value" pair per line
 *   - blank lines and lines whose first non-space character is '#' are ignored
 *   - spaces/tabs around the key and the value are ignored
 *   - the value is everything after the FIRST '=', so it may contain '='
 *     and can be of any length (including empty)
 *   - if a key repeats, the last occurrence wins
 *   - lines without an '=' are ignored; keys are case sensitive
 */

#ifndef INI_H
#define INI_H

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One "key = value" pair. */
typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

/* A parsed config file: a linked list of entries. */
typedef struct Ini {
    IniEntry *head;
    int count;
} Ini;

/* ------------------------------------------------------------------ */
/* internals                                                           */
/* ------------------------------------------------------------------ */

static inline int ini_ws(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

/* Copy n bytes of s into a fresh NUL-terminated string. */
static inline char *ini_dup(const char *s, size_t n)
{
    char *d = (char *)malloc(n + 1);
    if (!d) return NULL;
    memcpy(d, s, n);
    d[n] = '\0';
    return d;
}

/* Read the whole file into a NUL-terminated buffer. NULL on failure. */
static inline char *ini_read_file(const char *path)
{
    FILE *f;
    long size;
    size_t n;
    char *buf;

    f = fopen(path, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    size = ftell(f);
    if (size < 0) { fclose(f); return NULL; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }

    buf = (char *)malloc((size_t)size + 1);
    if (!buf) { fclose(f); return NULL; }

    n = fread(buf, 1, (size_t)size, f);
    fclose(f);
    if (n != (size_t)size) { free(buf); return NULL; } /* read error */

    buf[n] = '\0';
    return buf;
}

/* ------------------------------------------------------------------ */
/* public API                                                          */
/* ------------------------------------------------------------------ */

/* Forward declaration: ini_load() calls ini_free() on allocation failure. */
static inline void ini_free(Ini *cfg);

/*
 * Load and parse a config file.
 * Returns a new Ini, or NULL if the file cannot be opened/read
 * (or memory runs out). An empty/blank file yields a valid, empty Ini.
 */
static inline Ini *ini_load(const char *path)
{
    char *buf;
    char *p;
    Ini *cfg;
    int ok = 1;

    if (!path) return NULL;

    buf = ini_read_file(path);
    if (!buf) return NULL;

    cfg = (Ini *)malloc(sizeof(*cfg));
    if (!cfg) { free(buf); return NULL; }
    cfg->head = NULL;
    cfg->count = 0;

    p = buf;
    while (*p && ok) {
        char *line = p;
        char *s, *eq, *kend, *v, *vend, *key, *val;
        IniEntry *e, *n;

        while (*p && *p != '\n') p++;
        if (*p == '\n') *p++ = '\0';       /* isolate the line */

        s = line;
        while (ini_ws(*s)) s++;
        if (*s == '\0' || *s == '#') continue;   /* blank line / comment */

        eq = strchr(s, '=');
        if (!eq) continue;                       /* no '=', not a pair */

        kend = eq;                              /* trim key */
        while (kend > s && ini_ws(kend[-1])) kend--;
        if (kend == s) continue;                 /* empty key, ignore */

        v = eq + 1;                              /* trim value */
        while (ini_ws(*v)) v++;
        vend = v + strlen(v);
        while (vend > v && ini_ws(vend[-1])) vend--;

        key = ini_dup(s, (size_t)(kend - s));
        val = ini_dup(v, (size_t)(vend - v));
        if (!key || !val) { free(key); free(val); ok = 0; break; }

        e = cfg->head;                           /* duplicate key: last wins */
        while (e && strcmp(e->key, key) != 0) e = e->next;
        if (e) {
            char *old = e->value;
            e->value = val;
            free(old);
            free(key);
        } else {
            n = (IniEntry *)malloc(sizeof(*n));
            if (!n) { free(key); free(val); ok = 0; break; }
            n->key = key;
            n->value = val;
            n->next = cfg->head;
            cfg->head = n;
            cfg->count++;
        }
    }

    free(buf);
    if (!ok) { ini_free(cfg); return NULL; }     /* out of memory */
    return cfg;
}

/*
 * Return the value for key, or def if the key is missing (or cfg/key
 * is NULL). The returned pointer belongs to cfg: it stays valid until
 * ini_free(cfg) and must not be freed by the caller.
 */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    IniEntry *e;

    if (!cfg || !key) return def;
    for (e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->value;
    return def;
}

/*
 * Return the value for key parsed as a decimal int (optional +/- sign).
 * Returns def if the key is missing, the value is not a plain integer,
 * or the number does not fit in an int.
 */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    char *end;
    long n;

    if (!v || *v == '\0') return def;

    errno = 0;
    n = strtol(v, &end, 10);
    if (errno == ERANGE || end == v || *end != '\0') return def;
    if (n < (long)INT_MIN || n > (long)INT_MAX) return def;
    return (int)n;
}

/*
 * Free everything owned by cfg. Safe to call with NULL. After this,
 * cfg (and any pointers returned by ini_get) must not be used.
 */
static inline void ini_free(Ini *cfg)
{
    IniEntry *e, *next;

    if (!cfg) return;
    for (e = cfg->head; e; e = next) {
        next = e->next;
        free(e->key);
        free(e->value);
        free(e);
    }
    free(cfg);
}

#ifdef __cplusplus
}
#endif

#endif /* INI_H */