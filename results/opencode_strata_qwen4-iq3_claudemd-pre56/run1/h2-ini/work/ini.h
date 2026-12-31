/*
 * ini.h -- minimal header-only reader for "key = value" config files.
 *
 * Include it in each .c that needs it. Everything is static inline, so
 * including it in several translation units links fine.
 *
 * Parsing rules:
 *   - blank lines and lines starting with '#' are ignored
 *   - every other line is split on the first '=', so values may contain '='
 *   - spaces and tabs around the key and the value are ignored
 *   - a line without '=' is ignored
 *   - if a key repeats, the last occurrence wins
 *   - keys are case sensitive
 *   - CR/LF line endings and trailing whitespace are handled
 *
 * Requires C99 and POSIX getline (Linux, macOS, MinGW). With strict
 * -std=c99 add -D_POSIX_C_SOURCE=200809L; the gcc default (gnu17) is fine.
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
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

/* Value for key, or NULL if the key is not present. */
static inline const char *ini_find(const Ini *cfg, const char *key)
{
    if (!cfg || !key) return NULL;
    for (const IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) return e->value;
    }
    return NULL;
}

/* Value for key, or def if the key is not present (or cfg is NULL). */
static inline const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    const char *v = ini_find(cfg, key);
    return v ? v : def;
}

/* Integer value for key, or def if the key is missing or the value is not
 * a plain decimal integer (empty, trailing text, or out of int range). */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_find(cfg, key);
    if (!v) return def;

    char *end;
    errno = 0;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || errno == ERANGE || n < INT_MIN || n > INT_MAX)
        return def;
    return (int)n;
}

/* Frees cfg. Safe to call with NULL. */
static inline void ini_free(Ini *cfg)
{
    if (!cfg) return;
    for (IniEntry *e = cfg->head; e; ) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
    free(cfg);
}

static inline char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* Strips leading and trailing spaces/tabs plus a trailing CR or LF left by
 * getline. Modifies the buffer in place and returns the trimmed start. */
static inline char *ini_trim(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' ||
                     s[n - 1] == '\r' || s[n - 1] == '\n')) {
        s[--n] = '\0';
    }
    return s;
}

/* Takes ownership of key and value. If the key already exists the old value
 * is replaced (last one wins). Returns 0 if memory ran out. */
static inline int ini_set(Ini *cfg, char *key, char *value)
{
    if (!key || !value) {
        free(key);
        free(value);
        return 0;
    }
    for (IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            free(e->value);
            e->value = value;
            free(key);
            return 1;
        }
    }
    IniEntry *e = malloc(sizeof *e);
    if (!e) {
        free(key);
        free(value);
        return 0;
    }
    e->key = key;
    e->value = value;
    e->next = cfg->head;
    cfg->head = e;
    return 1;
}

/* Loads path. Returns NULL if the file cannot be opened or memory ran out.
 * Pass the result to ini_free. */
static inline Ini *ini_load(const char *path)
{
    if (!path) return NULL;

    FILE *f = fopen(path, "r");
    if (!f) return NULL;

    Ini *cfg = malloc(sizeof *cfg);
    if (!cfg) {
        fclose(f);
        return NULL;
    }
    cfg->head = NULL;

    char *line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, f) != -1) {
        char *p = ini_trim(line);
        if (*p == '\0' || *p == '#') continue;

        char *eq = strchr(p, '=');
        if (!eq) continue;

        *eq = '\0';
        if (!ini_set(cfg, ini_dup(ini_trim(p)), ini_dup(ini_trim(eq + 1)))) {
            free(line);
            fclose(f);
            ini_free(cfg);
            return NULL;
        }
    }

    free(line);
    fclose(f);
    return cfg;
}

#endif /* INI_H */
