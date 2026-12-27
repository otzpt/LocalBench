/* strlist.h - lista dinamica de strings, so header (C99 ou superior)
 *
 * Uso tipico:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     ...
 *     sl_free(&l);
 */
#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;   /* array de strings guardadas (cada uma e uma copia) */
    size_t count;   /* nr de elementos em uso */
    size_t cap;     /* capacidade alocada */
} StrList;

/* inicializa/reinicia a lista (podes chama-la varias vezes) */
static inline void sl_init(StrList *l) {
    if (!l) return;
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

/* guarda uma copia de s; devolve 1 se correu bem, 0 se nao */
static inline int sl_add(StrList *l, const char *s) {
    if (!l || !s) return 0;

    if (l->count == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        char **tmp = realloc(l->items, newcap * sizeof *tmp);
        if (!tmp) return 0;
        l->items = tmp;
        l->cap = newcap;
    }

    size_t len = strlen(s) + 1;
    char *copy = malloc(len);
    if (!copy) return 0;
    memcpy(copy, s, len);

    l->items[l->count++] = copy;
    return 1;
}

/* devolve a string no indice i, ou NULL se i nao existe.
 * a string pertenece a lista: nao a bebas libertar, e invalidada por
 * sl_remove/sl_free em indices seguintes. */
static inline const char *sl_get(const StrList *l, size_t i) {
    if (!l || !l->items || i >= l->count) return NULL;
    return l->items[i];
}

/* remove o elemento i mantendo a ordem dos outros; devolve 1 ou 0 */
static inline int sl_remove(StrList *l, size_t i) {
    if (!l || !l->items || i >= l->count) return 0;

    free(l->items[i]);
    /* desloca os elementos seguintes uma posicao para tras */
    for (size_t j = i; j + 1 < l->count; j++)
        l->items[j] = l->items[j + 1];
    l->count--;
    return 1;
}

/* devolve o indice da primeira ocorrencia de s, ou -1 se nao existe */
static inline long sl_find(const StrList *l, const char *s) {
    if (!l || !s || !l->items) return -1;
    for (size_t i = 0; i < l->count; i++)
        if (strcmp(l->items[i], s) == 0)
            return (long)i;
    return -1;
}

/* nr de elementos actuales */
static inline size_t sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* liberta tudo e deixa a lista pronta a usar outra vez */
static inline void sl_free(StrList *l) {
    if (!l) return;
    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */