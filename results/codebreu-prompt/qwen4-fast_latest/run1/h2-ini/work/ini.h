/*
 * ini.h - minimal header-only INI reader for `key = value` lines.
 *
 * Usage:
 *     #include "ini.h"
 *
 *     Ini *cfg = ini_load("file.ini");          // NULL if the file can't be opened
 *     const char *name = ini_get(cfg, "name", "anon");
 *     int port = ini_get_int(cfg, "port", 8080);
 *     ini_free(cfg);
 *
 * Rules:
 *   - blank lines and lines starting with '#' are ignored
 *   - whitespace around keys and values is ignored
 *   - a value may contain '=' (everything after the first '=' is the value)
 *   - if a key is repeated, the last occurrence wins
 *   - all functions are static, so the header can be included in
 *     multiple .c files without linker errors
 */
#ifndef INI_H
#define INI_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Suppress -Wunused-function in translation units that don't use
 * every function (gcc/clang). */
#if defined(__GNUC__)
#  define INI_STATIC static __attribute__((unused))
#else
#  define INI_STATIC static
#endif

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct {
    IniEntry *head;
} Ini;

INI_STATIC void ini_free(Ini *cfg);

INI_STATIC char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p)
        memcpy(p, s, n);
    return p;
}

/* Copy n bytes of s, dropping leading/trailing whitespace. */
INI_STATIC char *ini_trim_dup(const char *s, size_t n)
{
    while (n > 0 && isspace((unsigned char)*s)) {
        s++;
        n--;
    }
    while (n > 0 && isspace((unsigned char)s[n - 1]))
        n--;
    char *out = malloc(n + 1);
    if (!out)
        return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

/* Store key/value; if the key already exists, replace its value. */
INI_STATIC void ini_set(Ini *cfg, const char *key, const char *value)
{
    for (IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *v = ini_dup(value);
            if (!v)
                return;
            free(e->value);
            e->value = v;
            return;
        }
    }
    IniEntry *e = malloc(sizeof *e);
    if (!e)
        return;
    e->key = ini_dup(key);
    e->value = ini_dup(value);
    e->next = NULL;
    if (!e->key || !e->value) {
        free(e->key);
        free(e->value);
        free(e);
        return;
    }
    IniEntry **tail = &cfg->head;
    while (*tail)
        tail = &(*tail)->next;
    *tail = e;
}

/* Parse one line; ignores blanks, '#' comments and lines without '='. */
INI_STATIC void ini_parse_line(Ini *cfg, const char *line)
{
    const char *p = line;
    while (*p && isspace((unsigned char)*p))
        p++;
    if (*p == '\0' || *p == '#')
        return;

    const char *eq = strchr(p, '=');
    char *key, *value;
    if (eq) {
        key = ini_trim_dup(p, (size_t)(eq - p));
        value = ini_trim_dup(eq + 1, strlen(eq + 1));
    } else {
        /* line without '=': treat as a key with an empty value */
        key = ini_trim_dup(p, strlen(p));
        value = ini_dup("");
    }
    if (key && value)
        ini_set(cfg, key, value);
    free(key);
    free(value);
}

/* Load and parse a file. Returns NULL if it can't be opened or read. */
INI_STATIC Ini *ini_load(const char *path)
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

    size_t cap = 256, len;
    char *line = malloc(cap);
    if (!line) {
        fclose(f);
        free(cfg);
        return NULL;
    }

    int c, eof = 0;
    while (!eof) {
        len = 0;
        while ((c = fgetc(f)) != EOF) {
            if (c == '\n')
                break;
            if (len + 1 >= cap) {
                char *tmp = realloc(line, cap * 2);
                if (!tmp) {
                    eof = 1;
                    break;
                }
                line = tmp;
                cap *= 2;
            }
            line[len++] = (char)c;
        }
        if (c == EOF)
            eof = 1;
        line[len] = '\0';
        if (len > 0)
            ini_parse_line(cfg, line);
    }

    int err = ferror(f);
    free(line);
    fclose(f);
    if (err) {
        ini_free(cfg);
        return NULL;
    }
    return cfg;
}

/* Look up key; returns value or def if the key is absent or cfg is NULL. */
INI_STATIC const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    if (!cfg)
        return def;
    for (const IniEntry *e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->value;
    return def;
}

/* Look up key as an int. Returns def if the key is absent, empty,
 * not a valid integer, or out of int range, or if cfg is NULL. */
INI_STATIC int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v)
        return def;

    const char *p = v;
    while (isspace((unsigned char)*p))
        p++;
    if (*p == '+' || *p == '-')
        p++;
    if (!*p)
        return def;
    for (const char *q = p; *q; q++)
        if (!isdigit((unsigned char)*q))
            return def;

    errno = 0;
    long n = strtol(v, NULL, 10);
    if (errno == ERANGE || n < (long)INT_MIN || n > (long)INT_MAX)
        return def;
    return (int)n;
}

/* Free everything. Safe to call with NULL. */
INI_STATIC void ini_free(Ini *cfg)
{
    if (!cfg)
        return;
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
