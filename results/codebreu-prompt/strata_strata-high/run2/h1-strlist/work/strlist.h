#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StrList;

static inline void sl_init(StrList *l)
{
    if (!l) return;
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

static inline int sl_add(StrList *l, const char *s)
{
    if (!l || !s) return 0;

    if (l->count == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        char **newitems = realloc(l->items, newcap * sizeof(char *));
        if (!newitems) return 0;
        l->items = newitems;
        l->cap = newcap;
    }

    char *copy = malloc(strlen(s) + 1);
    if (!copy) return 0;
    memcpy(copy, s, strlen(s) + 1);

    l->items[l->count++] = copy;
    return 1;
}

static inline char *sl_get(StrList *l, size_t i)
{
    if (!l || i >= l->count) return NULL;
    return l->items[i];
}

static inline int sl_remove(StrList *l, size_t i)
{
    if (!l || i >= l->count) return 0;
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - i - 1) * sizeof(char *));
    l->count--;
    return 1;
}

static inline long sl_find(StrList *l, const char *s)
{
    if (!l || !s) return -1;
    for (size_t i = 0; i < l->count; i++)
        if (strcmp(l->items[i], s) == 0)
            return (long)i;
    return -1;
}

static inline size_t sl_count(const StrList *l)
{
    return l ? l->count : 0;
}

static inline void sl_free(StrList *l)
{
    if (!l) return;
    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */