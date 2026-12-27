/* ini.h -- tiny header-only reader for "key = value" config files.
 *
 * Every function is static, so you can #include "ini.h" in as many .c
 * files as you like; no separate compilation unit is needed.
 *
 *   Ini *cfg = ini_load("file.ini");        // NULL if the file can't be opened
 *   const char *host = ini_get(cfg, "host", "localhost");
 *   int port = ini_get_int(cfg, "port", 8080);
 *   ini_free(cfg);
 *
 * Rules:
 *   - blank lines and comment lines (starting with '#') are ignored
 *   - whitespace around the key and the value is ignored
 *   - a value may contain '=' (everything after the first '=' is the value)
 *   - a repeated key: the last one wins
 *   - lines without a '=' are skipped
 *   - ini_get() pointers stay valid until ini_free()
 */

#ifndef INI_H
#define INI_H

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define INI_UNUSED __attribute__((unused))
#else
#define INI_UNUSED
#endif

typedef struct IniEntry {
    char *key;
    char *val;
    struct IniEntry *next;
} IniEntry;

typedef struct Ini {
    IniEntry *head;
} Ini;

static void ini_free(Ini *cfg); /* used by ini_load on failure */

/* Trim [s, e) in place (NUL-terminate) and return the new start. */
static INI_UNUSED char *ini_trim(char *s, char *e)
{
    while (s < e && isspace((unsigned char)*s)) s++;
    while (e > s && isspace((unsigned char)*(e - 1))) e--;
    *e = '\0';
    return s;
}

static INI_UNUSED char *ini_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

/* Insert or overwrite (last wins). Returns 0 on allocation failure. */
static INI_UNUSED int ini_set(Ini *cfg, const char *key, const char *val)
{
    for (IniEntry *e = cfg->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *copy = ini_strdup(val);
            if (!copy) return 0;
            free(e->val);
            e->val = copy;
            return 1;
        }
    }
    IniEntry *e = malloc(sizeof *e);
    if (!e) return 0;
    e->key = ini_strdup(key);
    e->val = ini_strdup(val);
    e->next = NULL;
    if (!e->key || !e->val) {
        free(e->key);
        free(e->val);
        free(e);
        return 0;
    }
    if (!cfg->head) {
        cfg->head = e;
    } else {
        IniEntry *tail = cfg->head;
        while (tail->next) tail = tail->next;
        tail->next = e;
    }
    return 1;
}

/* Read one line (without the trailing '\n') into *bufp, growing *capp as
 * needed. Returns the buffer, or NULL at EOF. The caller owns *bufp. */
static INI_UNUSED char *ini_readline(FILE *f, char **bufp, size_t *capp)
{
    size_t len = 0;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') break;
        if (len + 2 > *capp) {                  /* room for a char and the NUL */
            size_t ncap = *capp ? *capp * 2 : 128;
            char *nb = realloc(*bufp, ncap);
            if (!nb) return NULL;
            *bufp = nb;
            *capp = ncap;
        }
        (*bufp)[len++] = (char)c;
    }
    if (c == EOF && len == 0) return NULL;      /* clean EOF */
    if (len + 1 > *capp) {                      /* room for the NUL */
        char *nb = realloc(*bufp, len + 1);
        if (!nb) return NULL;
        *bufp = nb;
        *capp = len + 1;
    }
    (*bufp)[len] = '\0';
    return *bufp;
}

/* Load a config file. Returns NULL if the file can't be opened or read. */
static INI_UNUSED Ini *ini_load(const char *path)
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
    int ok = 1;

    while (ini_readline(f, &line, &cap) != NULL) {
        char *eq = strchr(line, '=');
        if (!eq) continue;                      /* not a "key = value" line */

        char *vend = line + strlen(line);       /* before ini_trim NUL-writes */
        char *key = ini_trim(line, eq);
        if (*key == '\0' || *key == '#') continue;
        char *val = ini_trim(eq + 1, vend);

        if (!ini_set(cfg, key, val)) {
            ok = 0;
            break;
        }
    }

    int bad = ferror(f);
    free(line);
    fclose(f);
    if (!ok || bad) {
        ini_free(cfg);
        return NULL;
    }
    return cfg;
}

/* Returns the value for key, or def if the key is not present.
 * NULL cfg or NULL key also return def. */
static INI_UNUSED const char *ini_get(const Ini *cfg, const char *key, const char *def)
{
    if (!cfg || !key) return def;
    for (const IniEntry *e = cfg->head; e; e = e->next)
        if (strcmp(e->key, key) == 0) return e->val;
    return def;
}

/* Returns the value for key parsed as int, or def if the key is missing,
 * the value is empty, not a number, or out of int range. */
static INI_UNUSED int ini_get_int(const Ini *cfg, const char *key, int def)
{
    const char *v = ini_get(cfg, key, NULL);
    if (!v) return def;
    char *end;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < INT_MIN || n > INT_MAX) return def;
    return (int)n;
}

/* Frees everything. NULL is ignored. */
static INI_UNUSED void ini_free(Ini *cfg)
{
    if (!cfg) return;
    IniEntry *e = cfg->head;
    while (e) {
        IniEntry *next = e->next;
        free(e->key);
        free(e->val);
        free(e);
        e = next;
    }
    free(cfg);
}

#endif /* INI_H */