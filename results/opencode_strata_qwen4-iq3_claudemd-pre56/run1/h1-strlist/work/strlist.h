/*
 * strlist.h - lista dinamica de strings.
 *
 * Header-only: todas as funcoes sao static inline, por isso podes
 * incluir este ficheiro em varios .c sem conflitos de ligacao.
 *
 * Uso basico:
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
    char **items;   /* array de strings alocadas */
    int count;      /* quantas ha agora */
    int capacity;   /* quantos slots o array aguenta */
} StrList;

/* Prepara a lista para usar. Nao aloca nada; o array so cresce
 * no primeiro sl_add. Chama isto antes de qualquer outra funcao. */
static inline void sl_init(StrList *l) {
    if (!l) return;
    l->items = NULL;
    l->count = 0;
    l->capacity = 0;
}

/* Guarda uma copia de text no fim da lista.
 * Devolve 1 se correu bem, 0 se text/l e NULL ou falta memoria. */
static inline int sl_add(StrList *l, const char *text) {
    if (!l || !text) return 0;
    if (l->count == l->capacity) {
        int newcap = l->capacity ? l->capacity * 2 : 4;
        char **tmp = realloc(l->items, (size_t)newcap * sizeof *tmp);
        if (!tmp) return 0;
        l->items = tmp;
        l->capacity = newcap;
    }
    size_t n = strlen(text) + 1;
    char *copy = malloc(n);
    if (!copy) return 0;
    memcpy(copy, text, n);
    l->items[l->count++] = copy;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe.
 * O ponteiro aponta para dentro da lista: nao dar free nem escrever. */
static inline char *sl_get(const StrList *l, int i) {
    if (!l || i < 0 || i >= l->count) return NULL;
    return l->items[i];
}

/* Remove a string na posicao i e desloca as restantes para baixo,
 * mantendo a ordem. Devolve 1 se removeu, 0 se i nao existe. */
static inline int sl_remove(StrList *l, int i) {
    if (!l || i < 0 || i >= l->count) return 0;
    free(l->items[i]);
    for (int j = i; j < l->count - 1; j++)
        l->items[j] = l->items[j + 1];
    l->count--;
    return 1;
}

/* Devolve o indice da primeira string igual a text (strcmp),
 * ou -1 se nao existe. */
static inline int sl_find(const StrList *l, const char *text) {
    if (!l || !text) return -1;
    for (int i = 0; i < l->count; i++)
        if (strcmp(l->items[i], text) == 0)
            return i;
    return -1;
}

/* Numero de strings na lista. */
static inline int sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* Liberta todas as strings e o array, e deixa a lista vazia
 * (pronta a voltar a usar sem precisar de sl_init de novo). */
static inline void sl_free(StrList *l) {
    if (!l) return;
    for (int i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->capacity = 0;
}

#endif /* STRLIST_H */