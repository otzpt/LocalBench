#ifndef INI_H
#define INI_H

/* Header-only INI config reader.
 *
 * Include this file in as many .c files as you like: all functions are
 * static inline, so there are no duplicate symbols at link time.
 *
 * Format:
 *   key = value
 * Blank lines and lines starting with '#' are ignored.
 * Spaces/tabs around the key and value are ignored.
 * The value may contain '=' and may be any length.
 * If a key is repeated, the last one wins.
 *
 * Usage:
 *   Ini *cfg = ini_load("file.ini");      // NULL if the file can't be opened
 *   const char *v = ini_get(cfg, "key", "default");
 *   int n = ini_get_int(cfg, "key", 5);   // default also if not a number
 *   ini_free(cfg);
 *
 * ini_get returns a pointer to a string owned by cfg (do not free it),
 * or the default pointer you passed if the key is missing.
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *key;
    char *value;
} IniEntry;

typedef struct {
    IniEntry *entries;
    size_t count;
    size_t capacity;
} Ini;

static inline int ini_is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == '\f' || c == '\v';
}

/* Duplicate s[start .. start+len) with leading/trailing whitespace trimmed.
 * Returns NULL on allocation failure. */
static inline char *ini_dup_trimmed(const char *s, size_t start, size_t len)
{
    size_t first = start;
    size_t last = start + len; /* exclusive */

    while (first < last && ini_is_space(s[first]))
        first++;
    while (last > first && ini_is_space(s[last - 1]))
        last--;

    size_t n = last - first;
    char *out = malloc(n + 1);
    if (out == NULL)
        return NULL;
    if (n > 0)
        memcpy(out, s + first, n);
    out[n] = '\0';
    return out;
}

/* Read one line dynamically (no length limit). Trailing \n and \r are
 * stripped. Returns NULL at EOF (with no characters read). */
static inline char *ini_read_line(FILE *fp)
{
    size_t len = 0;
    size_t cap = 128;
    char *buf = malloc(cap);
    if (buf == NULL)
        return NULL;

    int c;
    while ((c = fgetc(fp)) != EOF && c != '\n') {
        if (len + 1 > cap) {
            size_t new_cap = cap * 2;
            char *nb = realloc(buf, new_cap);
            if (nb == NULL) {
                free(buf);
                return NULL;
            }
            buf = nb;
            cap = new_cap;
        }
        buf[len++] = (char)c;
    }

    if (c == EOF && len == 0) {
        free(buf);
        return NULL;
    }

    /* Strip a trailing CR (CRLF files). */
    if (len > 0 && buf[len - 1] == '\r')
        len--;

    buf[len] = '\0';
    return buf;
}

/* Find a key, or NULL if not present. */
static inline const IniEntry *ini_find(const Ini *cfg, const char *key)
{
    if (cfg == NULL || key == NULL)
        return NULL;
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->entries[i].key, key) == 0)
            return &cfg->entries[i];
    }
    return NULL;
}

/* Load a config file. Returns NULL if the file cannot be opened
 * (or on allocation failure). */
static inline Ini *ini_load(const char *path)
{
    if (path == NULL)
        return NULL;

    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return NULL;

    Ini *cfg = calloc(1, sizeof(Ini));
    if (cfg == NULL) {
        fclose(fp);
        return NULL;
    }

    char *line;
    while ((line = ini_read_line(fp)) != NULL) {
        /* Skip blank lines and comment lines (after leading whitespace). */
        size_t i = 0;
        while (line[i] != '\0' && ini_is_space(line[i]))
            i++;
        if (line[i] == '\0' || line[i] == '#') {
            free(line);
            continue;
        }

        /* Split at the first '=' only: the value may contain '='. */
        char *eq = strchr(line, '=');
        if (eq == NULL) {
            free(line);
            continue;
        }

        size_t eq_pos = (size_t)(eq - line);
        size_t line_len = strlen(line);

        char *key = ini_dup_trimmed(line, 0, eq_pos);
        char *value = ini_dup_trimmed(line, eq_pos + 1, line_len - eq_pos - 1);
        free(line);

        if (key == NULL || value == NULL) {
            free(key);
            free(value);
            continue;
        }
        if (key[0] == '\0') { /* empty key: ignore */
            free(key);
            free(value);
            continue;
        }

        /* Last occurrence wins. */
        const IniEntry *existing = ini_find(cfg, key);
        if (existing != NULL) {
            size_t idx = (size_t)(existing - cfg->entries);
            free(cfg->entries[idx].value);
            cfg->entries[idx].value = value;
            free(key); /* duplicate of the stored key */
        } else {
            if (cfg->count == cfg->capacity) {
                size_t new_cap = cfg->capacity == 0 ? 8 : cfg->capacity * 2;
                IniEntry *nb = realloc(cfg->entries, new_cap * sizeof(IniEntry));
                if (nb == NULL) {
                    free(key);
                    free(value);
                    break;
                }
                cfg->entries = nb;
                cfg->capacity = new_cap;
            }
            cfg->entries[cfg->count].key = key;
            cfg->entries[cfg->count].value = value;
            cfg->count++;
        }
    }

    fclose(fp);
    return cfg;
}

/* Return the value for key, or def if the key is not present.
 * The returned string is owned by cfg: do not free it. */
static inline const char *ini_get(const Ini *cfg, const char *key,
                                  const char *def)
{
    const IniEntry *entry = ini_find(cfg, key);
    if (entry == NULL)
        return def;
    return entry->value;
}

/* Return the value for key parsed as an integer, or def if the key is
 * missing or the value is not a whole number (e.g. "abc", "12x", "1.5"). */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const IniEntry *entry = ini_find(cfg, key);
    if (entry == NULL)
        return def;

    const char *s = entry->value;
    if (s == NULL || *s == '\0')
        return def;

    errno = 0;
    char *end = NULL;
    long v = strtol(s, &end, 10);

    if (errno == ERANGE || end == s || end == NULL || *end != '\0' ||
        v < INT_MIN || v > INT_MAX)
        return def;

    return (int)v;
}

/* Free a config loaded with ini_load. Safe to call with NULL. */
static inline void ini_free(Ini *cfg)
{
    if (cfg == NULL)
        return;
    for (size_t i = 0; i < cfg->count; i++) {
        free(cfg->entries[i].key);
        free(cfg->entries[i].value);
    }
    free(cfg->entries);
    free(cfg);
}

#endif /* INI_H */
