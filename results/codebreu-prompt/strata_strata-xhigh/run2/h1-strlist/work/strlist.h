/*
 * strlist.h - lista dinamica de strings.
 *
 * Header-only: todas as funcoes sao static inline, por isso podes
 * fazer #include "strlist.h" em varios ficheiros .c sem erros de ligacao.
 *
 * Exemplo:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     sl_add(&l, "mundo");
 *     sl_free(&l);
 */
#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

/* capacidade inicial; a partir dai o buffer dobra de tamanho */
#define SL_START_CAP 8

typedef struct {
    char  **data;  /* blocos de texto alocados individualmente */
    size_t size;   /* numero de strings na lista */
    size_t cap;    /* numero de ponteiros que data aguenta */
} StrList;

/*
 * Arranca ou reinicia a lista. Nao faz malloc, nao pode falhar.
 * Serve tambem para reutilizar um StrList depois de sl_free().
 */
static inline void sl_init(StrList *l)
{
    if (!l) return;
    l->data = NULL;
    l->size = 0;
    l->cap  = 0;
}

/*
 * Dobra a capacidade de data. Devolve 1 se correu bem, 0 se nao ha memoria.
 * Uso interno; so precisas dela se quiseres pre-reservar espaco.
 */
static inline int sl_grow(StrList *l)
{
    if (!l) return 0;
    size_t cap = l->cap ? l->cap * 2 : SL_START_CAP;
    char **data = realloc(l->data, cap * sizeof *data);
    if (!data) return 0;
    l->data = data;
    l->cap  = cap;
    return 1;
}

/*
 * Anexa uma copia de text ao fim da lista.
 * Devolve 1 se correu bem, 0 se text ou l for NULL, ou se faltar memoria.
 * Em caso de falha a lista fica inalterada.
 */
static inline int sl_add(StrList *l, const char *text)
{
    if (!l || !text) return 0;

    if (l->size == l->cap && !sl_grow(l)) return 0;

    size_t n = strlen(text) + 1;
    char *copy = malloc(n);
    if (!copy) return 0;
    memcpy(copy, text, n);

    l->data[l->size++] = copy;
    return 1;
}

/*
 * Devolve o texto no indice i, ou NULL se i nao existe.
 * O ponteiro e da lista: le, mas nao bebas nem metas free() nele.
 * O conteudo e mutavel; podes escrever dentro dele (ex.: strcat).
 */
static inline char *sl_get(StrList *l, size_t i)
{
    if (!l || i >= l->size) return NULL;
    return l->data[i];
}

/*
 * Remove o elemento no indice i e desloca os restantes para manter a ordem.
 * Devolve 1 se removeu, 0 se i nao existe (ou l for NULL).
 */
static inline int sl_remove(StrList *l, size_t i)
{
    if (!l || i >= l->size) return 0;

    free(l->data[i]);
    memmove(&l->data[i], &l->data[i + 1],
            (l->size - i - 1) * sizeof *l->data);
    l->size--;
    return 1;
}

/*
 * Devolve o indice da primeira ocorrencia de text, ou -1 se nao existe.
 * Comparacao exata (case sensitive); so guarda uma copia da chave pedida,
 * nao a modifica.
 */
static inline int sl_find(StrList *l, const char *text)
{
    if (!l || !text) return -1;
    for (size_t i = 0; i < l->size; i++)
        if (strcmp(l->data[i], text) == 0)
            return (int)i;
    return -1;
}

/* Numero de elementos na lista. Devolve 0 se a lista e NULL. */
static inline size_t sl_count(StrList *l)
{
    return l ? l->size : 0;
}

/*
 * Liberta todos os textos e o buffer de ponteiros, e deixa a lista
 * pronta a usar outra vez (equivalente a sl_init).
 * Depois disto, sl_get devolve NULL e sl_add volta a funcionar.
 */
static inline void sl_free(StrList *l)
{
    if (!l) return;
    for (size_t i = 0; i < l->size; i++)
        free(l->data[i]);
    free(l->data);
    sl_init(l);
}

#endif /* STRLIST_H */