/*
 * strlist.h - lista dinamica de strings (header-only)
 *
 * Uso tipico:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     sl_add(&l, "mundo");
 *     char *s = sl_get(&l, 0);      // "ola"
 *     long idx = sl_find(&l, "mundo"); // 1
 *     sl_remove(&l, 0);
 *     sl_free(&l);
 *
 * Notas:
 *  - sl_add guarda uma copia da string (malloc), podes alterar o original depois.
 *  - sl_get devolve ponteiro interno; nao faças free a isso.
 *  - Todas as funcoes toleram l == NULL sem rebentar.
 */
#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char  **items;  /* array de ponteiros para strings */
    size_t len;     /* quantas strings estao guardadas */
    size_t cap;     /* quantos slots estao alocados */
} StrList;

/* Prepara a lista para uso. Devolve 1 (ou 0 se l for NULL). */
static inline int sl_init(StrList *l) {
    if (!l) return 0;
    l->items = NULL;
    l->len   = 0;
    l->cap   = 0;
    return 1;
}

/* Guarda uma copia de s. Devolve 1 se correu bem, 0 se falhou
 * (l == NULL, s == NULL, ou falta de memoria). Em caso de falha
 * a lista fica intacta. */
static inline int sl_add(StrList *l, const char *s) {
    if (!l || !s) return 0;

    if (l->len == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        char **tmp = realloc(l->items, newcap * sizeof(char *));
        if (!tmp) return 0;
        l->items = tmp;
        l->cap   = newcap;
    }

    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (!copy) return 0;
    memcpy(copy, s, n);

    l->items[l->len++] = copy;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe. */
static inline char *sl_get(StrList *l, size_t i) {
    if (!l || i >= l->len) return NULL;
    return l->items[i];
}

/* Remove a string na posicao i, mantendo a ordem das restantes.
 * Devolve 1 se removeu, 0 se i nao existe (ou l == NULL). */
static inline int sl_remove(StrList *l, size_t i) {
    if (!l || i >= l->len) return 0;
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->len - i - 1) * sizeof(char *));
    l->len--;
    return 1;
}

/* Devolve o indice da primeira ocorrencia de s, ou -1 se nao existe. */
static inline long sl_find(StrList *l, const char *s) {
    if (!l || !s) return -1;
    for (size_t i = 0; i < l->len; i++) {
        if (strcmp(l->items[i], s) == 0) return (long)i;
    }
    return -1;
}

/* Devolve o numero de strings guardadas (0 se l == NULL). */
static inline size_t sl_count(StrList *l) {
    return l ? l->len : 0;
}

/* Liberta todas as strings e o array, e deixa a lista pronta a
 * reutilizar (equivalente a um sl_init). */
static inline void sl_free(StrList *l) {
    if (!l) return;
    for (size_t i = 0; i < l->len; i++) free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->len   = 0;
    l->cap   = 0;
}

#endif /* STRLIST_H */