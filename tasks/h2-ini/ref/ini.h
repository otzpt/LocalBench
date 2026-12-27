#ifndef INI_H
#define INI_H
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Ini { char *key, *val; struct Ini *next; } IniItem;
typedef struct { IniItem *head; } IniFile;
#define Ini IniFile
static inline char *ini_trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}
static inline char *ini_dup(const char *s) { size_t n = strlen(s) + 1; char *c = malloc(n); if (c) memcpy(c, s, n); return c; }
static inline void ini_free(Ini *f) {
    if (!f) return;
    while (f->head) { IniItem *i = f->head; f->head = i->next; free(i->key); free(i->val); free(i); }
    free(f);
}
static inline Ini *ini_load(const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) return NULL;
    Ini *f = calloc(1, sizeof *f);
    char *line = NULL; size_t cap = 0, n = 0; int c;
    while (f) {
        c = fgetc(fp);
        if (n + 1 >= cap) { char *l = realloc(line, cap = cap ? cap * 2 : 128); if (!l) { ini_free(f); f = NULL; break; } line = l; }
        if (c != '\n' && c != EOF) { line[n++] = (char)c; continue; }
        line[n] = 0; n = 0;
        char *k = ini_trim(line), *eq = strchr(k, '=');
        if (*k != '#' && eq) {
            *eq = 0;
            IniItem *i = calloc(1, sizeof *i);
            if (i) { i->key = ini_dup(ini_trim(k)); i->val = ini_dup(ini_trim(eq + 1)); i->next = f->head; f->head = i; }
            if (!i || !i->key || !i->val) { ini_free(f); f = NULL; break; }
        }
        if (c == EOF) break;
    }
    free(line); fclose(fp);
    return f;
}
static inline const char *ini_get(const Ini *f, const char *k, const char *def) {
    for (IniItem *i = f ? f->head : NULL; i; i = i->next) if (!strcmp(i->key, k)) return i->val;
    return def;
}
static inline int ini_get_int(const Ini *f, const char *k, int def) {
    const char *v = ini_get(f, k, NULL); char *e;
    if (!v || !*v) return def;
    errno = 0; long n = strtol(v, &e, 10);
    return *e || errno || n < INT_MIN || n > INT_MAX ? def : (int)n;
}
#endif
