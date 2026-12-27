#ifndef INI_H
#define INI_H

/*
 * ini.h - tiny header-only reader for `key = value` config files.
 *
 * Everything is `static inline`, so this header can be included from
 * multiple .c files without duplicate-symbol linker errors.
 *
 * Rules:
 *   - blank lines and lines starting with '#' are ignored
 *   - spaces/tabs around a key or value are trimmed
 *   - the first '=' splits key and value; the value may contain '='
 *   - if a key appears more than once, the last occurrence wins
 *   - keys are case-sensitive
 *   - lines without '=' and entries with an empty key are ignored
 *
 * Usage:
 *   #include "ini.h"
 *
 *   Ini *cfg = ini_load("app.ini");            // NULL if not readable
 *   const char *name = ini_get(cfg, "name", "anonymous");
 *   int port = ini_get_int(cfg, "port", 8080);
 *   ini_free(cfg);
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

/* Copy n bytes into a fresh NUL-terminated heap string. */
static inline char *ini_dup(const char *s, size_t n)
{
    char *p = malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

/* Pointer/length pair for s[0..len), with leading/trailing spaces & tabs cut off. */
static inline void ini_trim(const char *s, size_t len, const char **out, size_t *out_len)
{
    while (len > 0 && (*s == ' ' || *s == '\t')) { s++; len--; }
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) len--;
    *out = s;
    *out_len = len;
}

/*
 * Read one line from f into *buf (grown as needed).
 * Returns 1 on a line (may be empty, NUL-terminated), 0 at EOF, -1 on malloc failure.
 * Handles both LF and CRLF line endings.
 */
static inline int ini_readline(FILE *f, char **buf, size_t *cap)
{
    size_t len = 0;
    int c;

    while ((c = fgetc(f)) != EOF && c != '\n') {
        if (c == '\r') continue;               /* CRLF: drop the \r */
        if (len == *cap) {
            size_t ncap = (*cap == 0) ? 64 : *cap * 2;
            char *nb = realloc(*buf, ncap);
            if (!nb) return -1;
            *buf = nb;
            *cap = ncap;
        }
        (*buf)[len++] = (char)c;
    }
    if (len > 0) (*buf)[len] = '\0';
    return (len > 0 || c != EOF) ? 1 : 0;
}

/* Insert or overwrite key=value (overwrite keeps "last one wins"). Returns 0 on success. */
static inline int ini_set(Ini *cfg, const char *key, size_t klen,
                         const char *val, size_t vlen)
{
    char *k = ini_dup(key, klen);
    char *v = ini_dup(val, vlen);
    IniEntry *e;

    if (!k || !v) { free(k); free(v); return -1; }

    for (e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, k) == 0) {
            free(e->value);
            e->value = v;
            free(k);
            return 0;
        }
    }

    e = malloc(sizeof *e);
    if (!e) { free(k); free(v); return -1; }
    e->key = k;
    e->value = v;
    e->next = cfg->head;
    cfg->head = e;
    return 0;
}

static inline void ini_free(Ini *cfg);

/* Open and parse path. Returns a new Ini, or NULL if the file can't be opened/read. */
static inline Ini *ini_load(const char *path)
{
    FILE *f;
    Ini *cfg;
    char *line = NULL;
    size_t cap = 0;
    int r;

    f = fopen(path, "rb");
    if (!f) return NULL;

    /* Skip a UTF-8 BOM if present (e.g. files saved by Notepad on Windows). */
    {
        unsigned char bom[3];
        if (fread(bom, 1, 3, f) == 3 &&
            bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF) {
            /* BOM consumed */
        } else {
            rewind(f);
        }
    }

    cfg = calloc(1, sizeof *cfg);
    if (!cfg) { fclose(f); return NULL; }

    while ((r = ini_readline(f, &line, &cap)) == 1) {
        const char *start, *ks, *vs;
        size_t len, kn, vn;
        const char *eq;

        ini_trim(line, strlen(line), &start, &len);
        if (len == 0 || start[0] == '#') continue;   /* blank or comment */

        eq = memchr(start, '=', len);
        if (!eq) continue;                            /* no '=': ignore line */

        ini_trim(start, (size_t)(eq - start), &ks, &kn);
        ini_trim(eq + 1, len - (size_t)(eq - start) - 1, &vs, &vn);
        if (kn == 0) continue;                          /* "= value": ignore */

        if (ini_set(cfg, ks, kn, vs, vn) != 0) break;    /* out of memory */
    }

    free(line);
    fclose(f);

    if (r < 0) { ini_free(cfg); return NULL; }
    return cfg;
}

/* Value for key, or def if the key is missing (or cfg is NULL).
 * The returned pointer is owned by cfg: valid until ini_free(cfg). */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    const IniEntry *e;
    if (!cfg || !key) return def;
    for (e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0) return e->value;
    return def;
}

/* Value for key parsed as a base-10 int, or def if the key is missing or
 * the value is not a fully-numeric integer (overflow included). */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    char *end;
    long n;

    if (!v) return def;

    errno = 0;
    n = strtol(v, &end, 10);
    while (*end == ' ' || *end == '\t') end++;
    if (end == v || *end != '\0' || errno == ERANGE) return def;

    return (int)n;
}

/* Free everything allocated by ini_load. Safe with NULL. */
static inline void ini_free(Ini *cfg)
{
    IniEntry *e;
    if (!cfg) return;
    for (e = cfg->head; e; ) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
    free(cfg);
}

#ifdef __cplusplus
}
#endif

#endif /* INI_H */
