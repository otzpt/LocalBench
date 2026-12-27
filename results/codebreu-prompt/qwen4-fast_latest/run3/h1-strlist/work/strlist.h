#ifndef STRLIST_H
#define STRLIST_H

/* Lista dinamica de strings. Header-only: incluir em qualquer .c.
 * Todas as funcoes sao static inline, cada unidade de traducao
 * tem a sua copia, sem simbolos duplicados no linker. */

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StrList;

static inline void sl_init(StrList *l) {
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

static inline char *sl__dup(const char *s) {
    size_t n = strlen(s) + 1;
    char *c = malloc(n);
    if (c) memcpy(c, s, n);
    return c;
}

/* Guarda uma copia de text. Devolve 1 se correu bem, 0 se falhou
 * (text NULL ou falta de memoria). */
static inline int sl_add(StrList *l, const char *text) {
    if (!l || !text) return 0;
    char *copy = sl__dup(text);
    if (!copy) return 0;
    if (l->count == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        char **tmp = realloc(l->items, newcap * sizeof *tmp);
        if (!tmp) { free(copy); return 0; }
        l->items = tmp;
        l->cap = newcap;
    }
    l->items[l->count++] = copy;
    return 1;
}

/* Devolve a string no indice i, ou NULL se i nao existe. */
static inline const char *sl_get(const StrList *l, size_t i) {
    if (!l || i >= l->count) return NULL;
    return l->items[i];
}

/* Tira o elemento do indice i, mantendo a ordem dos restantes.
 * Devolve 1 se removeu, 0 se i nao existe. */
static inline int sl_remove(StrList *l, size_t i) {
    if (!l || i >= l->count) return 0;
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - i - 1) * sizeof *l->items);
    l->count--;
    return 1;
}

/* Devolve o indice da primeira ocorrencia de text, ou -1. */
static inline int sl_find(const StrList *l, const char *text) {
    if (!l || !text) return -1;
    for (size_t i = 0; i < l->count; i++)
        if (strcmp(l->items[i], text) == 0) return (int)i;
    return -1;
}

static inline size_t sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* Liberta tudo e deixa a lista pronta a usar outra vez. */
static inline void sl_free(StrList *l) {
    if (!l) return;
    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */
