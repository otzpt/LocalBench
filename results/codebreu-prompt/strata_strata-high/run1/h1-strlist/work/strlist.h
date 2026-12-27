/* strlist.h - lista dinâmica de strings (só header)
 *
 * Uso:
 *   #include "strlist.h"
 *   StrList l;
 *   sl_init(&l);
 *   sl_add(&l, "ola");
 *   ...
 *   sl_free(&l);
 *
 * As funções são static inline: cada ficheiro .c que inclua este header
 * tem a sua própria cópia, sem símbolos duplicados na ligação.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;
    size_t size;
    size_t cap;
} StrList;

/* Cria um duplicado malloc'd de s. NULL se falhar. */
static inline char *sl_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *c = (char *)malloc(n);
    if (c != NULL) memcpy(c, s, n);
    return c;
}

/* Prepara a lista para uso. Não faz malloc. */
static inline void sl_init(StrList *l)
{
    if (l == NULL) return;
    l->items = NULL;
    l->size = 0;
    l->cap = 0;
}

/* Guarda uma cópia de s no fim. 1 ok, 0 se args inválidos ou falta de memória. */
static inline int sl_add(StrList *l, const char *s)
{
    char *copy;
    char **grown;
    size_t newcap;

    if (l == NULL || s == NULL) return 0;

    copy = sl_strdup(s);
    if (copy == NULL) return 0;

    if (l->size == l->cap) {
        newcap = (l->cap != 0) ? l->cap * 2 : 8;
        grown = (char **)realloc(l->items, newcap * sizeof(char *));
        if (grown == NULL) { free(copy); return 0; }
        l->items = grown;
        l->cap = newcap;
    }

    l->items[l->size] = copy;
    l->size++;
    return 1;
}

/* String no índice i, ou NULL se i não existe. */
static inline char *sl_get(StrList *l, size_t i)
{
    if (l == NULL || i >= l->size) return NULL;
    return l->items[i];
}

/* Remove o índice i e desloca os restantes para manter a ordem. 1 ok, 0 se i não existe. */
static inline int sl_remove(StrList *l, size_t i)
{
    if (l == NULL || i >= l->size) return 0;
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1], (l->size - i - 1) * sizeof(char *));
    l->size--;
    return 1;
}

/* Índice da primeira string igual a s, ou -1. */
static inline int sl_find(StrList *l, const char *s)
{
    size_t i;
    if (l == NULL || s == NULL) return -1;
    for (i = 0; i < l->size; i++) {
        if (strcmp(l->items[i], s) == 0) return (int)i;
    }
    return -1;
}

/* Número de strings na lista. */
static inline size_t sl_count(const StrList *l)
{
    return (l == NULL) ? 0 : l->size;
}

/* Liberta as strings e o array, e deixa a lista vazia e pronta a reutilizar. */
static inline void sl_free(StrList *l)
{
    size_t i;
    if (l == NULL) return;
    for (i = 0; i < l->size; i++) free(l->items[i]);
    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */