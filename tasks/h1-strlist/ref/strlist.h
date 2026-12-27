#ifndef STRLIST_H
#define STRLIST_H
#include <stdlib.h>
#include <string.h>
typedef struct { char **v; int n, cap; } StrList;
static inline void sl_init(StrList *l) { l->v = NULL; l->n = l->cap = 0; }
static inline int sl_add(StrList *l, const char *s) {
    if (!s) return 0;
    size_t len = strlen(s) + 1;
    char *c = malloc(len);
    if (!c) return 0;
    memcpy(c, s, len);
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 8;
        char **v = realloc(l->v, (size_t)cap * sizeof *v);
        if (!v) { free(c); return 0; }
        l->v = v; l->cap = cap;
    }
    l->v[l->n++] = c;
    return 1;
}
static inline const char *sl_get(const StrList *l, int i) { return i < 0 || i >= l->n ? NULL : l->v[i]; }
static inline int sl_remove(StrList *l, int i) {
    if (i < 0 || i >= l->n) return 0;
    free(l->v[i]);
    memmove(l->v + i, l->v + i + 1, (size_t)(l->n - i - 1) * sizeof *l->v);
    l->n--;
    return 1;
}
static inline int sl_find(const StrList *l, const char *s) {
    for (int i = 0; s && i < l->n; i++) if (!strcmp(l->v[i], s)) return i;
    return -1;
}
static inline int sl_count(const StrList *l) { return l->n; }
static inline void sl_free(StrList *l) { for (int i = 0; i < l->n; i++) free(l->v[i]); free(l->v); sl_init(l); }
#endif
