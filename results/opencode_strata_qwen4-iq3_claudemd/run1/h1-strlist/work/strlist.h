/*
 * strlist.h - lista dinamica de strings. Header-only: cada .c que a
 * inclua tem as suas proprias copias das funcoes (static inline), por
 * isso se podes incluir em varios ficheiros sem conflitos.
 *
 * Uso:
 *   StrList l;
 *   sl_init(&l);
 *   sl_add(&l, "ola");
 *   ...
 *   sl_free(&l);
 *
 * Indices sao size_t. sl_find devolve int porque precisa do -1.
 * Nenhuma funcao e thread-safe.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;  /* ponteiros para as copias guardadas */
    size_t count;  /* strings guardadas agora */
    size_t cap;    /* espaco reservado em items */
} StrList;

/* Copia uma string. Devolve NULL se falta memoria. */
static inline char *sl_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy != NULL)
        memcpy(copy, s, n);
    return copy;
}

/* Prepara a lista para uso. obrigatorio antes de qualquer outra funcao. */
static inline void sl_init(StrList *l)
{
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

/* Guarda uma copia de s. Devolve 1 se correu bem, 0 se falhou
 * (s == NULL ou falta memoria). Se falhar, a lista nao e alterada. */
static inline int sl_add(StrList *l, const char *s)
{
    if (s == NULL)
        return 0;
    if (l->count == l->cap) {
        size_t newcap = (l->cap == 0) ? 4 : l->cap * 2;
        char **grown = realloc(l->items, newcap * sizeof(char *));
        if (grown == NULL)
            return 0;  /* realloc falhou: a lista continua como estava */
        l->items = grown;
        l->cap = newcap;
    }
    char *copy = sl_dup(s);
    if (copy == NULL)
        return 0;
    l->items[l->count] = copy;
    l->count++;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe.
 * A string pertence a lista: nao a faças free. */
static inline char *sl_get(StrList *l, size_t i)
{
    if (i >= l->count)
        return NULL;
    return l->items[i];
}

/* Remove a string na posicao i e mantém a ordem das outras.
 * Devolve 1 se removeu, 0 se i nao existe. */
static inline int sl_remove(StrList *l, size_t i)
{
    if (i >= l->count)
        return 0;
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - i - 1) * sizeof(char *));
    l->count--;
    return 1;
}

/* Devolve o indice da primeira ocorrencia de s, ou -1 se nao existe. */
static inline int sl_find(StrList *l, const char *s)
{
    if (s == NULL)
        return -1;
    for (size_t i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], s) == 0)
            return (int)i;
    }
    return -1;
}

/* Numero de strings guardadas. */
static inline size_t sl_count(const StrList *l)
{
    return l->count;
}

/* Liberta tudo e deixa a lista vazia e pronta a usar outra vez
 * (sem precisar de sl_init de novo). Seguro chamar duas vezes. */
static inline void sl_free(StrList *l)
{
    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */
