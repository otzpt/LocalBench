/*
 * strlist.h - lista dinamica de strings (header-only)
 *
 * Uso:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     ...
 *     sl_free(&l);
 *
 * As funciones son static para que se poida incluir este
 * ficheiro en varios .c sen problemas de simbolos duplicados.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;   /* punteiros as copias das strings */
    int size;       /* cantas hai */
    int cap;        /* capacidade reservada */
} StrList;

/* Inicializa a lista baleira. Despois de sl_free tamen queda
   lista para usar outra vez. */
static void sl_init(StrList *l)
{
    l->items = NULL;
    l->size  = 0;
    l->cap   = 0;
}

/* Engade unha copia de 's' ao final. Devolve 1 se ok, 0 se fallo. */
static int sl_add(StrList *l, const char *s)
{
    char *copia;

    if (l == NULL || s == NULL)
        return 0;

    if (l->size == l->cap) {
        int nova = (l->cap == 0) ? 4 : l->cap * 2;
        char **novo = (char **) realloc(l->items, nova * sizeof(char *));
        if (novo == NULL)
            return 0;
        l->items = novo;
        l->cap = nova;
    }

    copia = (char *) malloc(strlen(s) + 1);
    if (copia == NULL)
        return 0;

    strcpy(copia, s);
    l->items[l->size] = copia;
    l->size++;
    return 1;
}

/* Devolve a string na posicion i, ou NULL se i non existe. */
static char *sl_get(StrList *l, int i)
{
    if (l == NULL || i < 0 || i >= l->size)
        return NULL;
    return l->items[i];
}

/* Borra o elemento i e move os seguintes para manter a orde.
   Devolve 1 se ok, 0 se i non existe. */
static int sl_remove(StrList *l, int i)
{
    if (l == NULL || i < 0 || i >= l->size)
        return 0;

    free(l->items[i]);

    /* desprazar o resto unha posicion arrea */
    memmove(&l->items[i], &l->items[i + 1],
            (l->size - i - 1) * sizeof(char *));
    l->size--;
    return 1;
}

/* Devolve o indice da primeira ocorrencia de 's', ou -1. */
static int sl_find(StrList *l, const char *s)
{
    int i;

    if (l == NULL || s == NULL)
        return -1;

    for (i = 0; i < l->size; i++) {
        if (strcmp(l->items[i], s) == 0)
            return i;
    }
    return -1;
}

/* Numero de elementos actuais. */
static int sl_count(StrList *l)
{
    if (l == NULL)
        return 0;
    return l->size;
}

/* Liberta todas as strings e a memoria da lista.
   Deixa a lista baleira e pronta para volver usar. */
static void sl_free(StrList *l)
{
    int i;

    if (l == NULL)
        return;

    for (i = 0; i < l->size; i++)
        free(l->items[i]);

    free(l->items);
    sl_init(l);
}

#endif /* STRLIST_H */
