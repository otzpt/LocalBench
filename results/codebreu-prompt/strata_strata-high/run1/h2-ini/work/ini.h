#ifndef INI_H
#define INI_H

/*
 * ini.h - tiny header-only INI reader ("key = value" lines).
 *
 *   Ini *cfg = ini_load("file.ini");        // NULL if the file can't be opened
 *   const char *s = ini_get(cfg, "key", "default");
 *   int n         = ini_get_int(cfg, "key", 5);
 *   ini_free(cfg);
 *
 * Format rules:
 *  - one "key = value" per line; '=' inside the value is fine
 *    (everything after the first '=' is the value)
 *  - blank lines and lines whose first non-space character is '#' are skipped
 *  - whitespace around the key and the value is ignored
 *  - values may be any length
 *  - if a key repeats, the last value wins
 *
 * All functions are `static inline`, so the header can be included from
 * several .c files without linker clashes (each translation unit gets its
 * own private copies; unused ones produce no warnings).
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **keys;
    char **vals;
    int    n;
    int    cap;
} Ini;

static inline void ini_free(Ini *cfg); /* forward decl: used by ini_load */

/* ------------------------------------------------------------------ */
/* internal helpers                                                    */
/* ------------------------------------------------------------------ */

static inline char *ini_dup(const char *s) {
    size_t len = strlen(s) + 1;
    char *p = malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

/* Returns a malloc'd copy of the next line, or NULL at EOF / on error.
 * Handles lines of any length and a final line without a newline. */
static inline char *ini_read_line(FILE *f) {
    size_t cap = 128, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') break;
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        buf[len++] = (char)c;
    }
    if (c == EOF && len == 0) { free(buf); return NULL; }
    buf[len] = '\0';
    return buf;
}

/* Strips leading and trailing whitespace in place (NUL-terminates). */
static inline char *ini_trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) *--end = '\0';
    return s;
}

/* ------------------------------------------------------------------ */
/* public API                                                          */
/* ------------------------------------------------------------------ */

/* Loads a config file. Returns NULL if it can't be opened
 * (or if memory runs out while parsing). Caller must ini_free() it. */
static inline Ini *ini_load(const char *path) {
    FILE *f = path ? fopen(path, "r") : NULL;
    if (!f) return NULL;

    Ini *cfg = malloc(sizeof *cfg);
    if (!cfg) { fclose(f); return NULL; }
    cfg->keys = NULL;
    cfg->vals = NULL;
    cfg->n = 0;
    cfg->cap = 0;

    for (;;) {
        char *line = ini_read_line(f);
        if (!line) break;

        char *s = ini_trim(line);          /* also eats \r on CRLF files */
        char *eq = strchr(s, '=');
        char *key = NULL, *val = NULL;

        if (*s != '\0' && *s != '#' && eq) {
            *eq = '\0';
            key = ini_dup(ini_trim(s));
            val = ini_dup(ini_trim(eq + 1));
        }
        free(line);
        if (!key || !val || *key == '\0') {  /* blank, comment, no '=', empty key */
            free(key);
            free(val);
            continue;
        }

        /* repeated key: last value wins */
        int i;
        for (i = 0; i < cfg->n; i++)
            if (strcmp(cfg->keys[i], key) == 0) break;

        if (i < cfg->n) {
            free(cfg->vals[i]);
            cfg->vals[i] = val;
            free(key);
            continue;
        }

        if (cfg->n == cfg->cap) {
            int ncap = cfg->cap ? cfg->cap * 2 : 8;
            char **nk = malloc((size_t)ncap * sizeof *nk);
            char **nv = malloc((size_t)ncap * sizeof *nv);
            if (!nk || !nv) {
                free(nk); free(nv); free(key); free(val);
                ini_free(cfg); fclose(f);
                return NULL;
            }
            if (cfg->n) {
                memcpy(nk, cfg->keys, (size_t)cfg->n * sizeof *nk);
                memcpy(nv, cfg->vals, (size_t)cfg->n * sizeof *nv);
            }
            free(cfg->keys);
            free(cfg->vals);
            cfg->keys = nk;
            cfg->vals = nv;
            cfg->cap = ncap;
        }
        cfg->keys[cfg->n] = key;
        cfg->vals[cfg->n] = val;
        cfg->n++;
    }

    fclose(f);
    return cfg;
}

/* Returns the value for `key`, or `def` if the key is absent.
 * The returned pointer stays valid until ini_free(cfg). */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def) {
    if (!cfg || !key) return def;
    for (int i = 0; i < cfg->n; i++)
        if (strcmp(cfg->keys[i], key) == 0) return cfg->vals[i];
    return def;
}

/* Returns the value for `key` parsed as a base-10 int.
 * Falls back to `def` if the key is missing, the value is not a plain
 * number, or it overflows int. */
static inline int ini_get_int(const Ini *cfg, const char *key, int def) {
    const char *v = ini_get(cfg, key, NULL);
    if (!v || *v == '\0') return def;
    char *end;
    errno = 0;
    long n = strtol(v, &end, 10);
    if (*end != '\0' || errno == ERANGE || n < INT_MIN || n > INT_MAX) return def;
    return (int)n;
}

/* Frees everything. Safe to call with NULL. */
static inline void ini_free(Ini *cfg) {
    if (!cfg) return;
    for (int i = 0; i < cfg->n; i++) {
        free(cfg->keys[i]);
        free(cfg->vals[i]);
    }
    free(cfg->keys);
    free(cfg->vals);
    free(cfg);
}

#endif /* INI_H */