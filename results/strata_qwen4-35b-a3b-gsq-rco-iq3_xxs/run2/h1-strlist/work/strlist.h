/*
 * strlist.h - lista dinamica de strings (so o header)
 *
 * Uso:  #include "strlist.h"  em cada .c que precisar.
 * As funcoes sao static, por isso podes incluir este header
 * em varios ficheiros .c sem conflitos de ligacao.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;   /* array de strings alocadas */
    size_t count;   /* numero de strings na lista */
    size_t cap;     /* capacidade do array */
} StrList;

/* Copia uma string (equivalente a strdup, portavel em C11). */
static char *sl_strdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *c = malloc(n);
    if (c) memcpy(c, s, n);
    return c;
}

/* Inicializa a lista vazia (pronta a usar) */
static void sl_init(StrList *l) {
    l->items = NULL;
    l->count = 0;
    l->cap   = 0;
}

/* Adiciona uma copia de "s". Devolve 1 se correu bem, 0 se falhou
 * (alloc ou s == NULL). */
static int sl_add(StrList *l, const char *s) {
    if (!l || !s) return 0;

    if (l->count == l->cap) {
        size_t nova = l->cap ? l->cap * 2 : 8;
        char **tmp = realloc(l->items, nova * sizeof(char *));
        if (!tmp) return 0;
        l->items = tmp;
        l->cap   = nova;
    }

    l->items[l->count] = sl_strdup(s);
    if (!l->items[l->count]) return 0;

    l->count++;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe. */
static const char *sl_get(const StrList *l, size_t i) {
    if (!l || i >= l->count) return NULL;
    return l->items[i];
}

/* Remove o elemento na posicao i, mantendo a ordem dos restantes.
 * Devolve 1 se removeu, 0 se i nao existe. */
static int sl_remove(StrList *l, size_t i) {
    if (!l || i >= l->count) return 0;

    free(l->items[i]);
    memmove(l->items + i, l->items + i + 1,
            (l->count - i - 1) * sizeof(char *));
    l->count--;
    return 1;
}

/* Devolve o indice da primeira ocorrencia de "s", ou -1 se nao existe. */
static long sl_find(const StrList *l, const char *s) {
    if (!l || !s) return -1;
    for (size_t i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (long)i;
    }
    return -1;
}

/* Numero de elementos na lista. */
static size_t sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* Liberta todas as strings e o array, deixando a lista pronta
 * a usar outra vez (equivalente a sl_init). */
static void sl_free(StrList *l) {
    if (!l) return;
    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */