#ifndef STRLIST_H
#define STRLIST_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Lista dinamica de strings.
 * Todas as funcoes sao `static inline`, por isso este header pode ser
 * incluido em varios ficheiros .c sem criar simbolos duplicados. */

typedef struct {
    char **items;   /* cada elemento e uma copia alocada com malloc */
    size_t count;   /* numero de elementos */
    size_t capacity;/* capacidade alocada do array `items` */
} StrList;

/* Inicializa a lista (vazia). */
static inline void sl_init(StrList *l)
{
    if (l == NULL) {
        return;
    }
    l->items = NULL;
    l->count = 0;
    l->capacity = 0;
}

/* Numero de elementos na lista. */
static inline size_t sl_count(const StrList *l)
{
    if (l == NULL) {
        return 0;
    }
    return l->count;
}

/* Adiciona uma copia de `text` ao fim da lista.
 * Devolve 1 em caso de sucesso, 0 em caso de falha (NULL ou falta de memoria). */
static inline int sl_add(StrList *l, const char *text)
{
    if (l == NULL || text == NULL) {
        return 0;
    }

    if (l->count == l->capacity) {
        size_t new_capacity = l->capacity == 0 ? 4 : l->capacity * 2;
        char **new_items = realloc(l->items, new_capacity * sizeof(char *));
        if (new_items == NULL) {
            return 0;
        }
        l->items = new_items;
        l->capacity = new_capacity;
    }

    size_t len = strlen(text);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return 0;
    }
    memcpy(copy, text, len + 1);
    l->items[l->count++] = copy;
    return 1;
}

/* Devolve a string no indice `index`, ou NULL se o indice nao existe. */
static inline char *sl_get(const StrList *l, size_t index)
{
    if (l == NULL || index >= l->count) {
        return NULL;
    }
    return l->items[index];
}

/* Remove o elemento no indice `index`, deslocando os seguintes para a esquerda,
 * mantendo a ordem. Devolve 1 se removeu, 0 se o indice nao existe. */
static inline int sl_remove(StrList *l, size_t index)
{
    if (l == NULL || index >= l->count) {
        return 0;
    }

    free(l->items[index]);
    for (size_t i = index + 1; i < l->count; i++) {
        l->items[i - 1] = l->items[i];
    }
    l->count--;
    return 1;
}

/* Devolve o indice da primeira string igual a `text`, ou -1 se nao existe. */
static inline int sl_find(const StrList *l, const char *text)
{
    if (l == NULL || text == NULL) {
        return -1;
    }
    for (size_t i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], text) == 0) {
            return (int)i;
        }
    }
    return -1;
}

/* Liberta todas as strings e o array, deixando a lista vazia e pronta
 * para ser usada outra vez (sem precisar de novo sl_init). */
static inline void sl_free(StrList *l)
{
    if (l == NULL) {
        return;
    }
    for (size_t i = 0; i < l->count; i++) {
        free(l->items[i]);
    }
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->capacity = 0;
}

#endif /* STRLIST_H */
