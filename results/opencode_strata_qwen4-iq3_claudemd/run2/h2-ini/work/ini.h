/*
 * ini.h - tiny header-only reader for "key = value" config files.
 *
 * Include it in every .c that needs it. All functions are static, so
 * including it in more than one translation unit causes no duplicate
 * symbol errors.
 *
 * File rules:
 *   - blank lines are ignored
 *   - lines whose first non-space character is '#' are ignored
 *   - spaces (and tabs) around the key and the value are stripped
 *   - the key ends at the first '='; the value may contain '='
 *   - if a key repeats, the last value wins
 *   - lines without a '=' are ignored
 */
#ifndef INI_H
#define INI_H

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Keeps -Wall/-Wextra quiet in .c files that include this header but
 * only call part of the API. */
#if defined(__GNUC__) || defined(__clang__)
#  define INI_UNUSED __attribute__((unused))
#else
#  define INI_UNUSED
#endif

typedef struct {
    char **keys;
    char **vals;
    size_t count;
    size_t cap;
} Ini;

/* Strip ASCII whitespace in place; returns the start of the content. */
static INI_UNUSED char *ini_trim(char *s)
{
    while (*s != '\0' && isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1]))
        s[--n] = '\0';
    return s;
}

static INI_UNUSED char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy != NULL)
        memcpy(copy, s, n);
    return copy;
}

static INI_UNUSED int ini_reserve(Ini *cfg, size_t need)
{
    if (need <= cfg->cap)
        return 1;
    size_t cap = cfg->cap != 0 ? cfg->cap : 8;
    while (cap < need)
        cap *= 2;
    char **keys = realloc(cfg->keys, cap * sizeof(*keys));
    if (keys == NULL)
        return 0;
    cfg->keys = keys;
    char **vals = realloc(cfg->vals, cap * sizeof(*vals));
    if (vals == NULL)
        return 0;
    cfg->vals = vals;
    cfg->cap = cap;
    return 1;
}

/* Read one line from f (without the '\n') into a realloc'd buffer.
 * Returns 1 and sets *out to the NUL-terminated line, 0 at end of file,
 * or -1 if memory runs out. Plain C, no getline, so it works with any
 * -std flag. */
static INI_UNUSED int ini_read_line(FILE *f, char **buf, size_t *cap, char **out)
{
    size_t len = 0;
    int c;

    while ((c = fgetc(f)) != EOF) {
        if (c == '\n')
            break;
        if (len + 1 >= *cap) {
            size_t ncap = *cap != 0 ? *cap * 2 : 64;
            char *nb = realloc(*buf, ncap);
            if (nb == NULL)
                return -1;
            *buf = nb;
            *cap = ncap;
        }
        (*buf)[len++] = (char)c;
    }

    if (c == EOF && len == 0)
        return 0; /* real end of file */

    if (*buf == NULL) { /* empty line, nothing allocated yet */
        *buf = malloc(1);
        if (*buf == NULL)
            return -1;
        *cap = 1;
    }
    (*buf)[len] = '\0';
    *out = *buf;
    return 1;
}

static INI_UNUSED void ini_free(Ini *cfg)
{
    if (cfg == NULL)
        return;
    for (size_t i = 0; i < cfg->count; i++) {
        free(cfg->keys[i]);
        free(cfg->vals[i]);
    }
    free(cfg->keys);
    free(cfg->vals);
    free(cfg);
}

/* Returns NULL if the file cannot be opened or memory runs out. */
static INI_UNUSED Ini *ini_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return NULL;

    Ini *cfg = calloc(1, sizeof(*cfg));
    if (cfg == NULL) {
        fclose(f);
        return NULL;
    }

    char *line = NULL;
    size_t linecap = 0;
    char *p;
    int r;

    while ((r = ini_read_line(f, &line, &linecap, &p)) == 1) {
        p = ini_trim(p);
        if (*p == '\0' || *p == '#')
            continue;

        char *eq = strchr(p, '=');
        if (eq == NULL)
            continue; /* not a "key = value" line */
        *eq = '\0';

        char *key = ini_trim(p);
        char *val = ini_trim(eq + 1);
        if (*key == '\0')
            continue;

        size_t i;
        for (i = 0; i < cfg->count; i++) {
            if (strcmp(cfg->keys[i], key) == 0)
                break;
        }

        if (i < cfg->count) {
            /* duplicate key: last one wins */
            char *newval = ini_dup(val);
            if (newval == NULL) {
                ini_free(cfg);
                free(line);
                fclose(f);
                return NULL;
            }
            free(cfg->vals[i]);
            cfg->vals[i] = newval;
        } else {
            if (!ini_reserve(cfg, cfg->count + 1)) {
                ini_free(cfg);
                free(line);
                fclose(f);
                return NULL;
            }
            char *k = ini_dup(key);
            char *v = ini_dup(val);
            if (k == NULL || v == NULL) {
                free(k);
                free(v);
                ini_free(cfg);
                free(line);
                fclose(f);
                return NULL;
            }
            cfg->keys[cfg->count] = k;
            cfg->vals[cfg->count] = v;
            cfg->count++;
        }
    }

    free(line);
    fclose(f);

    if (r < 0) { /* memory ran out mid-file; do not return partial data */
        ini_free(cfg);
        return NULL;
    }
    return cfg;
}

/* Returns the value for key, or def if the key is not present.
 * cfg may be NULL (a load that failed), which returns def. */
static INI_UNUSED const char *ini_get(const Ini *cfg, const char *key,
                                      const char *def)
{
    if (cfg == NULL || key == NULL)
        return def;
    for (size_t i = 0; i < cfg->count; i++) {
        if (strcmp(cfg->keys[i], key) == 0)
            return cfg->vals[i];
    }
    return def;
}

/* Returns the value for key parsed as an int, or def if the key is
 * missing, the text is not a valid integer, or it is out of int range. */
static INI_UNUSED int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *val = ini_get(cfg, key, NULL);
    if (val == NULL)
        return def;

    char *end;
    long n = strtol(val, &end, 10);
    if (end == val || *end != '\0')
        return def;
    if (n < (long)INT_MIN || n > (long)INT_MAX)
        return def;
    return (int)n;
}

#endif /* INI_H */
