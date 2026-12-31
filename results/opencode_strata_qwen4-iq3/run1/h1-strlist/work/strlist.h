#ifndef STRLIST_H
#define STRLIST_H

/*
 * strlist.h -- lista dinamica de strings, so o header.
 *
 * Podes incluir este ficheiro em varios .c: todas as funcoes sao
 * static inline, por isso nao ha simbolos duplicados na ligacao.
 *
 * Exemplo:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     printf("%s\n", sl_get(&l, 0));
 *     sl_free(&l);
 */

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;     /* array de strings alocadas */
    size_t size;      /* numero de strings na lista */
    size_t capacity;  /* numero de slots alocados */
} StrList;

/* Prepara a lista para uso (estado vazio). Nao faz malloc. */
static inline void sl_init(StrList *l) {
    l->items = NULL;
    l->size = 0;
    l->capacity = 0;
}

/* Numero de strings na lista. */
static inline size_t sl_count(const StrList *l) {
    return l->size;
}

/* Guarda uma copia de s na lista.
 * Devolve 1 se correu bem, 0 se falhou (s == NULL ou falta memoria). */
static inline int sl_add(StrList *l, const char *s) {
    if (s == NULL)
        return 0;

    if (l->size == l->capacity) {              /* precisa de crescer */
        size_t new_cap = (l->capacity == 0) ? 4 : l->capacity * 2;
        char **tmp = realloc(l->items, new_cap * sizeof *tmp);
        if (tmp == NULL)
            return 0;
        l->items = tmp;
        l->capacity = new_cap;
    }

    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy == NULL)
        return 0;
    memcpy(copy, s, len + 1);
    l->items[l->size++] = copy;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe. */
static inline const char *sl_get(const StrList *l, size_t i) {
    if (i >= l->size)
        return NULL;
    return l->items[i];
}

/* Devolve o indice da primeira string igual a s, ou -1 se nao existe. */
static inline long sl_find(const StrList *l, const char *s) {
    if (s == NULL)
        return -1;
    for (size_t i = 0; i < l->size; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (long)i;
    }
    return -1;
}

/* Remove a string da posicao i e mantem a ordem das restantes.
 * Devolve 1 se removeu, 0 se i nao existe. */
static inline int sl_remove(StrList *l, size_t i) {
    if (i >= l->size)
        return 0;
    free(l->items[i]);
    memmove(l->items + i, l->items + i + 1,
            (l->size - i - 1) * sizeof *l->items);
    l->size--;
    return 1;
}

/* Liberta todas as strings e o array. Deixa a lista pronta a usar
 * outra vez (igual ao estado depois de sl_init). */
static inline void sl_free(StrList *l) {
    for (size_t i = 0; i < l->size; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->size = 0;
    l->capacity = 0;
}

#endif /* STRLIST_H */
