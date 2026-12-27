#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StrList;

static char *sl_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p != NULL)
        memcpy(p, s, n);
    return p;
}

static inline void sl_init(StrList *l)
{
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

/* guarda uma copia de s; devolve 1 se correu bem, 0 se nao */
static inline int sl_add(StrList *l, const char *s)
{
    char *copy;

    if (l == NULL || s == NULL)
        return 0;

    copy = sl_strdup(s);
    if (copy == NULL)
        return 0;

    if (l->count == l->cap) {
        size_t ncap = (l->cap != 0) ? l->cap * 2 : 4;
        char **n = realloc(l->items, ncap * sizeof *n);
        if (n == NULL) {
            free(copy);
            return 0;
        }
        l->items = n;
        l->cap = ncap;
    }

    l->items[l->count++] = copy;
    return 1;
}

/* devolve a string no indice i (0-based) ou NULL se i nao existe */
static inline const char *sl_get(const StrList *l, size_t i)
{
    if (l == NULL || i >= l->count)
        return NULL;
    return l->items[i];
}

/* remove o item no indice i, mantendo a ordem dos outros; devolve 1 ou 0 */
static inline int sl_remove(StrList *l, size_t i)
{
    if (l == NULL || i >= l->count)
        return 0;

    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - i - 1) * sizeof *l->items);
    l->count--;
    return 1;
}

/* devolve o indice da primeira ocorrencia de s, ou -1 se nao existe */
static inline int sl_find(const StrList *l, const char *s)
{
    size_t i;

    if (l == NULL || s == NULL)
        return -1;

    for (i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (int)i;
    }
    return -1;
}

static inline size_t sl_count(const StrList *l)
{
    return (l != NULL) ? l->count : 0;
}

/* liberta tudo e deixa a lista pronta a usar outra vez (como depois do sl_init) */
static inline void sl_free(StrList *l)
{
    size_t i;

    if (l == NULL)
        return;

    for (i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */
