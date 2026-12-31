/*
 * strlist.h - lista dinamica de strings (so o header)
 *
 * Todas as funcoes sao static inline, podes incluir este header
 * em varios .c sem problemas de simbolos duplicados.
 *
 *   #include "strlist.h"
 *
 *   StrList l;
 *   sl_init(&l);
 *   sl_add(&l, "ola");
 *   ...
 *   sl_free(&l);
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;   /* array de strings apontadas (copianlas) */
    size_t len;     /* quantas ha agora                       */
    size_t cap;     /* capacidade do array                      */
} StrList;

/* Capacidade inicial (so para dimensionar o primeiro malloc) */
#define SL_INIT_CAP 8

/*
 * sl_init - prepara a lista para uso (podes chamar varias vezes).
 * Depois de sl_free, volta a estar "pronta a usar" sem precisar de init
 * extra, mas chamar sl_init nunca faz mal.
 */
static inline void sl_init(StrList *l) {
    if (!l) return;
    l->items = NULL;
    l->len   = 0;
    l->cap   = 0;
}

/*
 * sl_add - adiciona uma copia da string ao fim da lista.
 * Devolve 1 se correu bem, 0 se s == NULL ou falta memoria.
 */
static inline int sl_add(StrList *l, const char *s) {
    if (!l || !s) return 0;

    if (l->len == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : SL_INIT_CAP;
        char **tmp = realloc(l->items, newcap * sizeof *tmp);
        if (!tmp) return 0;
        l->items = tmp;
        l->cap   = newcap;
    }

    /* guarda uma copia propria da string */
    char *copy = malloc(strlen(s) + 1);
    if (!copy) return 0;
    strcpy(copy, s);

    l->items[l->len++] = copy;
    return 1;
}

/*
 * sl_get - devolve a string na posicao i (apontador interno, const).
 * Devolve NULL se i >= sl_count(&l).
 * Nao modifies a string devolvida; se a quiseres editar, faz a tua copia.
 */
static inline const char *sl_get(const StrList *l, size_t i) {
    if (!l || i >= l->len) return NULL;
    return l->items[i];
}

/*
 * sl_remove - remove o item na posicao i, mantendo a ordem dos outros.
 * Devolve 1 se removeu, 0 se i nao existe.
 */
static inline int sl_remove(StrList *l, size_t i) {
    if (!l || i >= l->len) return 0;

    free(l->items[i]);

    /* desloca o resto uma posicao para a esquerda */
    for (size_t j = i; j + 1 < l->len; j++)
        l->items[j] = l->items[j + 1];

    l->len--;

    /* se ficou muito vazia, devolve memoria ao sistema */
    if (l->cap > SL_INIT_CAP && l->len * 4 <= l->cap) {
        size_t newcap = l->cap / 2;
        char **tmp = realloc(l->items, newcap * sizeof *tmp);
        if (tmp) {
            l->items = tmp;
            l->cap   = newcap;
        }
    }
    return 1;
}

/*
 * sl_find - devolve o indice da primeira ocorrencia de s, ou -1.
 * Compara com strcmp (diferenca maiusculas/minusculas).
 */
static inline long sl_find(const StrList *l, const char *s) {
    if (!l || !s) return -1;
    for (size_t i = 0; i < l->len; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (long)i;
    }
    return -1;
}

/*
 * sl_count - quantos items ha na lista.
 */
static inline size_t sl_count(const StrList *l) {
    return l ? l->len : 0;
}

/*
 * sl_free - liberta todas as strings e o array, e deixa a lista
 * pronta a usar outra vez (como se sl_init tivesse sido chamado).
 */
static inline void sl_free(StrList *l) {
    if (!l) return;
    for (size_t i = 0; i < l->len; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->len   = 0;
    l->cap   = 0;
}

#endif /* STRLIST_H */
