/*
 * strlist.h -- lista dinamica de strings (header-only).
 *
 * Uso:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     sl_add(&l, "mundo");
 *     sl_free(&l);
 *
 * Todas as funcoes sao "static inline", por isso o header pode ser incluido
 * em varios .c sem erros de simbolos duplicados na ligacao.
 * Requer C99 ou superior.
 *
 * Sem memoria extra para os dados: cada string e uma copia propria (malloc),
 * guardada num array de ponteiros que cresce por duplicacao.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;   /* array de strings (copia de malloc) */
    size_t size;    /* quantas strings estao na lista     */
    size_t cap;     /* quantos slots estao reservados     */
} StrList;

/* ------------------------------------------------------------------ */
/* internos                                                            */
/* ------------------------------------------------------------------ */

static inline char *sl_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *c = malloc(n);
    if (!c)
        return NULL;
    memcpy(c, s, n);   /* incluido o '\0' final */
    return c;
}

/* duplica a capacidade; 1 se correu bem, 0 se o realloc falhou */
static inline int sl_grow(StrList *l)
{
    size_t newcap = l->cap ? l->cap * 2 : 8;
    char **new_items = realloc(l->items, newcap * sizeof *new_items);
    if (!new_items)
        return 0;                 /* l nao e tocado: fica como estava */
    l->items = new_items;
    l->cap = newcap;
    return 1;
}

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */

/* Prepara a lista para uso (vazia, sem alocacao).
 * Devolve 1 se correu bem, 0 se nao. */
static inline int sl_init(StrList *l)
{
    if (!l)
        return 0;
    l->items = NULL;
    l->size = 0;
    l->cap = 0;
    return 1;
}

/* Copia "s" para o fim da lista.
 * Devolve 1 se correu bem, 0 se s == NULL ou se o malloc falhou.
 * A lista e a copia sao independentes: podes alterar/free o texto original.
 * Funciona tambem logo depois de sl_free (aloca a capacidade de novo). */
static inline int sl_add(StrList *l, const char *s)
{
    char *copy;

    if (!l || !s)
        return 0;
    if (!l->items && !sl_grow(l))     /* lista nunca inicializada */
        return 0;
    if (l->size == l->cap && !sl_grow(l))
        return 0;

    copy = sl_dup(s);
    if (!copy)
        return 0;

    l->items[l->size] = copy;
    l->size++;
    return 1;
}

/* Ponteiro para a string na posicao i, ou NULL se i nao existe.
 * O ponteiro e da lista: le, mas nao bebas nem frees. */
static inline char *sl_get(const StrList *l, size_t i)
{
    if (!l || i >= l->size)
        return NULL;
    return l->items[i];
}

/* Remove a string na posicao i, libertando-a.
 * Os outros mantem a ordem (os que vem depois descem uma posicao).
 * Devolve 1 se removeu, 0 se i nao existe ou a lista e NULL. */
static inline int sl_remove(StrList *l, size_t i)
{
    if (!l || i >= l->size)
        return 0;

    free(l->items[i]);
    if (i + 1 < l->size)
        memmove(&l->items[i], &l->items[i + 1],
                (l->size - i - 1) * sizeof *l->items);
    l->size--;
    return 1;
}

/* Indice da primeira ocorrencia de s, ou -1 se nao existe.
 * Compara com strcmp (distingue maiusculas/minusculas). */
static inline int sl_find(const StrList *l, const char *s)
{
    size_t i;

    if (!l || !s)
        return -1;
    for (i = 0; i < l->size; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (int)i;
    }
    return -1;
}

/* Numero de strings na lista (0 se a lista e NULL). */
static inline size_t sl_count(const StrList *l)
{
    return l ? l->size : 0;
}

/* Liberta todas as strings e o array.
 * Deixa a lista a zeros: pronto para sl_init/sl_add de novo.
 * Depois disto, os ponteiros de sl_get/sl_find ficam invalidos. */
static inline void sl_free(StrList *l)
{
    size_t i;

    if (!l)
        return;
    for (i = 0; i < l->size; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->size = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */
