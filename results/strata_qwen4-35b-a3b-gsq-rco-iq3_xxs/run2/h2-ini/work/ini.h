/*
 * ini.h - tiny header-only INI reader.
 *
 * Reads config files with "key = value" lines.
 * Include this header in every .c file that needs it.
 * No .c file to compile, no global state shared between programs.
 *
 * Usage:
 *     #include "ini.h"
 *
 *     Ini *cfg = ini_load("file.ini");
 *     if (!cfg) { ... }
 *     const char *name = ini_get(cfg, "name", "default");
 *     int count        = ini_get_int(cfg, "count", 5);
 *     ini_free(cfg);
 */

#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Avoid "defined but not used" warnings in .c files that only use
 * some of the functions (compiler-specific, falls back to plain
 * static on other compilers). */
#if defined(__GNUC__) || defined(__clang__)
#define INI_LIB static __attribute__((unused))
#else
#define INI_LIB static
#endif

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

/* Remove leading and trailing whitespace in place, returns pointer
 * into the same buffer. */
INI_LIB char *ini__trim(char *s)
{
    char *end;
    while (*s != '\0' && isspace((unsigned char)*s))
        s++;
    if (*s == '\0')
        return s;
    end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end))
        *end-- = '\0';
    return s;
}

/* Insert or replace a key. If the key already exists its value is
 * overwritten, so the last occurrence wins. */
INI_LIB int ini__set(Ini *cfg, const char *key, const char *value)
{
    IniEntry *e;
    char *k = malloc(strlen(key) + 1);
    char *v = malloc(strlen(value) + 1);
    if (!k || !v) {
        free(k);
        free(v);
        return -1;
    }
    strcpy(k, key);
    strcpy(v, value);

    for (e = cfg->head; e != NULL; e = e->next) {
        if (strcmp(e->key, k) == 0) {
            /* key exists: replace its value */
            free(e->value);
            e->value = v;
            free(k);
            return 0;
        }
    }

    e = malloc(sizeof *e);
    if (!e) {
        free(k);
        free(v);
        return -1;
    }
    e->key = k;
    e->value = v;
    e->next = cfg->head;
    cfg->head = e;
    return 0;
}

/* Read one line (without the newline) into a malloc'd buffer that is
 * grown as needed. Returns NULL at end of file or on error.
 * Self-contained so it works on any C compiler (no getline needed). */
INI_LIB char *ini__getline(FILE *f)
{
    size_t cap = 128, len = 0;
    char *buf = malloc(cap);
    if (!buf)
        return NULL;

    for (;;) {
        int c = fgetc(f);
        if (c == EOF) {
            if (len == 0) {         /* nothing read at all */
                free(buf);
                return NULL;
            }
            break;
        }
        if (c == '\n')
            break;
        if (len + 2 > cap) {
            size_t newcap = cap * 2;
            char *tmp = realloc(buf, newcap);
            if (!tmp) {
                free(buf);
                return NULL;
            }
            buf = tmp;
            cap = newcap;
        }
        buf[len++] = (char)c;
    }
    buf[len] = '\0';
    return buf;
}

/* Load a config file. Returns NULL if the file cannot be opened.
 * Blank lines and lines starting with # are ignored. Lines without
 * an '=' are ignored. The key is everything before the first '='
 * and the value everything after it, so values may contain '='. */
INI_LIB Ini *ini_load(const char *path)
{
    FILE *f;
    Ini *cfg;
    char *line;
    char *eq, *key, *value;

    f = fopen(path, "r");
    if (!f)
        return NULL;

    cfg = malloc(sizeof *cfg);
    if (!cfg) {
        fclose(f);
        return NULL;
    }
    cfg->head = NULL;

    while ((line = ini__getline(f)) != NULL) {
        key = ini__trim(line);
        if (*key == '\0' || *key == '#')
            continue;               /* blank line or comment */

        eq = strchr(key, '=');
        if (!eq)
            continue;               /* no '=', not a key = value line */

        *eq = '\0';
        key = ini__trim(key);
        value = ini__trim(eq + 1);

        if (ini__set(cfg, key, value) != 0)
            break;                  /* out of memory */
        free(line);
    }
    fclose(f);
    return cfg;
}

/* Return the value stored for key, or def if the key is missing. */
INI_LIB const char *ini_get(const Ini *cfg, const char *key,
                            const char *def)
{
    const IniEntry *e;
    if (!cfg)
        return def;
    for (e = cfg->head; e != NULL; e = e->next) {
        if (strcmp(e->key, key) == 0)
            return e->value;
    }
    return def;
}

/* Return the integer stored for key, or def if the key is missing
 * or the value is not a plain integer. */
INI_LIB int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *s = ini_get(cfg, key, NULL);
    char *end;
    long n;

    if (s == NULL || *s == '\0')
        return def;

    n = strtol(s, &end, 10);
    if (*end != '\0')               /* trailing garbage -> default */
        return def;
    return (int)n;
}

/* Free everything ini_load allocated. Safe to call with NULL. */
INI_LIB void ini_free(Ini *cfg)
{
    IniEntry *e, *next;
    if (!cfg)
        return;
    for (e = cfg->head; e != NULL; e = next) {
        next = e->next;
        free(e->key);
        free(e->value);
        free(e);
    }
    free(cfg);
}

#endif /* INI_H */