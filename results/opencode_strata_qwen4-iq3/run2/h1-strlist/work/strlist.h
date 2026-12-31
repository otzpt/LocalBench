/*
 * strlist.h - lista dinâmica de strings (biblioteca só com header)
 *
 * Como usar:
 *     #include "strlist.h"
 *
 * Podes incluir esta header em vários ficheiros .c: as funções são
 * static inline, por isso cada ficheiro tem a sua própria cópia e não
 * há erros de símbolos duplicados na ligação.
 *
 * Requer C99 ou superior.
 *
 * Exemplo rápido:
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     printf("%s\n", sl_get(&l, 0));   // imprime: ola
 *     sl_free(&l);
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct StrList {
    char  **items;   /* array de strings guardadas (cada uma alocada à parte) */
    size_t size;     /* número de strings na lista */
    size_t cap;      /* capacidade atual do array interno */
} StrList;

/*
 * Prepara a lista para uso: deixa-a vazia.
 * Chamar uma vez, antes de qualquer outra função.
 */
static inline void sl_init(StrList *l)
{
    if (l == NULL)
        return;
    l->items = NULL;
    l->size  = 0;
    l->cap   = 0;
}

/*
 * Adiciona uma CÓPIA de s ao fim da lista.
 * Devolve 1 se correu bem; 0 se falhou (l ou s é NULL, ou falta de memória).
 */
static inline int sl_add(StrList *l, const char *s)
{
    size_t len;
    char *copia;

    if (l == NULL || s == NULL)
        return 0;

    /* cresce o array quando está cheio (4, 8, 16, ...) */
    if (l->size == l->cap) {
        size_t nova = (l->cap == 0) ? 4 : l->cap * 2;
        char **novo = realloc(l->items, nova * sizeof(char *));
        if (novo == NULL)
            return 0;
        l->items = novo;
        l->cap   = nova;
    }

    len   = strlen(s);
    copia = malloc(len + 1);
    if (copia == NULL)
        return 0;
    memcpy(copia, s, len + 1);   /* guarda a cópia, não o ponteiro original */

    l->items[l->size++] = copia;
    return 1;
}

/*
 * Devolve a string na posição i, ou NULL se i não existe.
 * O ponteiro aponta para dentro da lista: usar, mas não libertar à parte.
 */
static inline char *sl_get(StrList *l, size_t i)
{
    if (l == NULL || i >= l->size)
        return NULL;
    return l->items[i];
}

/*
 * Remove a string da posição i (liberta-a) e desloca as restantes
 * para manter a ordem. Devolve 1 se removeu; 0 se i não existe.
 */
static inline int sl_remove(StrList *l, size_t i)
{
    if (l == NULL || i >= l->size)
        return 0;

    free(l->items[i]);
    if (i + 1 < l->size)
        memmove(&l->items[i], &l->items[i + 1],
                (l->size - i - 1) * sizeof(char *));
    l->size--;
    return 1;
}

/*
 * Devolve o índice da primeira string igual a s (comparação exata),
 * ou -1 se não existe.
 */
static inline int sl_find(const StrList *l, const char *s)
{
    size_t i;

    if (l == NULL || s == NULL)
        return -1;

    for (i = 0; i < l->size; i++)
        if (strcmp(l->items[i], s) == 0)
            return (int)i;

    return -1;
}

/*
 * Devolve o número de strings na lista.
 */
static inline size_t sl_count(const StrList *l)
{
    return (l == NULL) ? 0 : l->size;
}

/*
 * Liberta todas as strings e o array interno.
 * Depois de sl_free a lista volta ao estado inicial (vazia),
 * pronta a ser reutilizada com sl_add.
 */
static inline void sl_free(StrList *l)
{
    size_t i;

    if (l == NULL)
        return;

    for (i = 0; i < l->size; i++)
        free(l->items[i]);
    free(l->items);

    sl_init(l);   /* estado limpo, pronta a usar outra vez */
}

#endif /* STRLIST_H */
