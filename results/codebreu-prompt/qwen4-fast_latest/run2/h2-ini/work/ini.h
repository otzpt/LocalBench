/*
 * ini.h - header-only INI config reader for "key = value" files.
 *
 * Usage:
 *     #include "ini.h"
 *
 *     Ini *cfg = ini_load("file.ini");   // NULL if not opened
 *     const char *name = ini_get(cfg, "name", "anonymous");
 *     int port         = ini_get_int(cfg, "port", 8080);
 *     ini_free(cfg);
 *
 * Rules:
 *   - blank lines and lines whose first non-space char is '#' are ignored
 *   - the first '=' on a line splits key from value; the value may contain '='
 *   - leading/trailing whitespace around key and value is stripped
 *   - on duplicate keys the last occurrence wins
 *   - keys are matched case-sensitively
 */

#ifndef INI_H
#define INI_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct IniNode {
    char *key;
    char *value;
    struct IniNode *next;
} IniNode;

typedef struct Ini {
    IniNode *head;
} Ini;

/* Strip leading and trailing spaces/tabs in place. */
static inline char *ini_trim(char *s)
{
    char *end;
    while (*s == ' ' || *s == '\t')
        s++;
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' ||
                       end[-1] == '\n' || end[-1] == '\r'))
        *--end = '\0';
    return s;
}

/* strdup without <string.h> portability worries: plain malloc + copy. */
static inline char *ini_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy)
        memcpy(copy, s, n);
    return copy;
}

/* Load and parse an INI file. Returns NULL on open/read/alloc failure. */
static inline Ini *ini_load(const char *path)
{
    FILE *f = fopen(path, "r");
    Ini *cfg;
    char *line = NULL;
    size_t cap = 0;

    if (!f)
        return NULL;

    cfg = calloc(1, sizeof(Ini));
    if (!cfg) {
        fclose(f);
        return NULL;
    }

    while (getline(&line, &cap, f) != -1) {
        char *key, *eq, *value;
        IniNode *node;

        key = ini_trim(line);

        /* skip blank lines and comments */
        if (*key == '\0' || *key == '#')
            continue;

        eq = strchr(key, '=');
        if (!eq)
            continue; /* no '=' -> not a key/value line, ignore */

        *eq = '\0';
        key = ini_trim(key);
        value = ini_trim(eq + 1);

        if (*key == '\0')
            continue; /* "= value" has no key, ignore */

        node = malloc(sizeof(IniNode));
        if (!node)
            break;
        node->key = ini_dup(key);
        node->value = ini_dup(value);
        if (!node->key || !node->value) {
            free(node->key);
            free(node->value);
            free(node);
            break;
        }

        /* last occurrence of a key wins: overwrite in place if present */
        {
            IniNode *cur = cfg->head;
            int replaced = 0;
            while (cur) {
                if (strcmp(cur->key, key) == 0) {
                    char *tmp = cur->value;
                    cur->value = node->value;
                    free(tmp);
                    free(node->key);
                    free(node);
                    replaced = 1;
                    break;
                }
                cur = cur->next;
            }
            if (!replaced) {
                node->next = cfg->head;
                cfg->head = node;
            }
        }
    }

    free(line);
    fclose(f);
    return cfg;
}

/* Free everything ini_load allocated. Safe with NULL. */
static inline void ini_free(Ini *cfg)
{
    IniNode *node;
    if (!cfg)
        return;
    node = cfg->head;
    while (node) {
        IniNode *next = node->next;
        free(node->key);
        free(node->value);
        free(node);
        node = next;
    }
    free(cfg);
}

/* Return the value for key, or def if the key is absent.
 * Result pointer stays valid until ini_free; do not free it. */
static inline const char *ini_get(const Ini *cfg, const char *key,
                                  const char *def)
{
    const IniNode *node;
    if (!cfg || !key)
        return def;
    for (node = cfg->head; node; node = node->next)
        if (strcmp(node->key, key) == 0)
            return node->value;
    return def;
}

/* Return the integer value for key. Returns def if the key is absent
 * or the value is not a valid integer (strtol semantics: optional sign,
 * decimal/octal/hex via base 0 is NOT used here - plain base 10). */
static inline int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    char *end;
    long n;

    if (!v || *v == '\0')
        return def;

    errno = 0;
    n = strtol(v, &end, 10);
    /* reject if nothing parsed, trailing junk (besides spaces), or overflow */
    if (end == v || errno == ERANGE)
        return def;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end != '\0')
        return def;
    if (n < (long)INT_MIN || n > (long)INT_MAX)
        return def;
    return (int)n;
}

#endif /* INI_H */