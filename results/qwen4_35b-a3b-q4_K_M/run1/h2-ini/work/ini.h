/*
 * ini.h - tiny header-only INI reader for `key = value` config files.
 *
 * Usage:
 *     #include "ini.h"
 *
 *     Ini *cfg = ini_load("file.ini");
 *     if (!cfg) { ...file could not be opened... }
 *
 *     const char *name = ini_get(cfg, "name", "world");
 *     int          n    = ini_get_int(cfg, "count", 5);
 *
 *     ini_free(cfg);
 *
 * Rules:
 *   - blank lines and lines whose first non-space char is '#' are ignored
 *   - surrounding whitespace around key and value is stripped
 *   - value may contain '=' (it is split on the FIRST '=' only)
 *   - keys may be any length; a repeated key takes the last value
 */
#ifndef INI_H
#define INI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IniEntry {
    char *key;
    char *value;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *entries; /* singly linked list; later keys appended at the end */
} Ini;

/* --- helpers (static so including this header in several .c files is fine) --- */

static char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* in-place strip of leading/trailing whitespace; returns pointer into s */
static char *ini_trim(char *s)
{
    char *end;
    while (*s && isspace((unsigned char)*s)) s++;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

static void ini_entry_free(IniEntry *e)
{
    while (e) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    }
}

/* Update an existing key in place, or append a new entry. Returns 0 on OOM. */
static int ini_set(Ini *cfg, const char *key, const char *value)
{
    IniEntry *e;
    for (e = cfg->entries; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {   /* repeated key: last one wins */
            char *copy = ini_dup(value);
            if (!copy) return 0;
            free(e->value);
            e->value = copy;
            return 1;
        }
    }
    e = (IniEntry *)malloc(sizeof(IniEntry));
    if (!e) return 0;
    e->key = ini_dup(key);
    e->value = ini_dup(value);
    if (!e->key || !e->value) {
        free(e->key);
        free(e->value);
        free(e);
        return 0;
    }
    e->next = NULL;
    /* append at the end */
    if (!cfg->entries) {
        cfg->entries = e;
    } else {
        IniEntry *t = cfg->entries;
        while (t->next) t = t->next;
        t->next = e;
    }
    return 1;
}

/*
 * Load and parse a config file.
 * Returns a new Ini on success, or NULL if the file cannot be opened.
 * Malformed lines (no '=') are skipped.
 */
static Ini *ini_load(const char *path)
{
    FILE *f;
    Ini *cfg;
    char line[4096];

    f = fopen(path, "r");
    if (!f)
        return NULL;

    cfg = (Ini *)calloc(1, sizeof(Ini));
    if (!cfg) {
        fclose(f);
        return NULL;
    }

    while (fgets(line, sizeof(line), f)) {
        char *p, *k, *v;

        /* strip trailing newline / carriage return */
        p = strchr(line, '\n');
        if (p) *p = '\0';
        p = strchr(line, '\r');
        if (p) *p = '\0';

        k = ini_trim(line);
        if (*k == '\0' || *k == '#')   /* blank line or comment */
            continue;

        p = strchr(k, '=');
        if (!p)                        /* no '=' -> skip malformed line */
            continue;

        *p++ = '\0';                    /* split on the FIRST '=' only */
        k = ini_trim(k);
        v = ini_trim(p);

        if (*k == '\0')
            continue;

        if (!ini_set(cfg, k, v))
            break;   /* out of memory: stop with what we have */
    }

    fclose(f);
    return cfg;
}

/*
 * Get the string value for key, or def if the key is missing.
 * Returns def even when cfg is NULL.
 */
static const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    const IniEntry *e;
    if (!cfg) return def;
    for (e = cfg->entries; e; e = e->next)
        if (strcmp(e->key, key) == 0)
            return e->value;
    return def;
}

/*
 * Get the value for key parsed as a long int, or def if the key is
 * missing or the value is not a valid number.
 * Returns def even when cfg is NULL.
 */
static long ini_get_int(const Ini *cfg, const char *key, long def)
{
    const char *s = ini_get(cfg, key, NULL);
    char *end;
    long n;
    if (!s) return def;
    n = strtol(s, &end, 10);
    if (end == s || (end != s && *end != '\0'))
        return def;   /* no digits, or trailing junk -> not a number */
    return n;
}

/* Free everything allocated by ini_load(). Safe to call with NULL. */
static void ini_free(Ini *cfg)
{
    if (!cfg) return;
    ini_entry_free(cfg->entries);
    free(cfg);
}

#ifdef __cplusplus
}
#endif

#endif /* INI_H */
