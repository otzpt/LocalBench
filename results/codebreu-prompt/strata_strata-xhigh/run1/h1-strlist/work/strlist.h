/* strlist.h - lista dinamica de strings, apenas cabecalho (sem .c).
 *
 * Cada .c que inclua este cabecalho recebe a sua propria copia das
 * funcoes (sao static inline), portanto podes incluir em varios ficheiros
 * sem erros de simbolos duplicados.
 *
 * Exemplo:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "ola");
 *     sl_add(&l, "mundo");
 *     puts(sl_get(&l, 1));
 *     sl_remove(&l, 0);
 *     sl_free(&l);
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* Numero de posicoes reservadas na primeira sl_add. */
#define SL_INIT_CAP 8

typedef struct {
    char **items; /* array de apontadores para strings terminadas em '\0' */
    int count;    /* quantas strings estao guardadas */
    int cap;      /* quantas posicoes estao reservadas */
} StrList;

/* Prepara a lista para uso (vazia).
 * A reserva e feita de forma tardia na primeira sl_add, por isso a lista
 * volta a funcionar depois de um sl_free sem precisar de um novo sl_init.
 * Nota: sl_init nao falha; se a reserva inicial falhar, sl_add devolve 0. */
static inline void sl_init(StrList *l) {
    if (!l) return;
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

/* Guarda uma copia da string. Devolve 1 se correu bem, 0 se o argumento e
 * invalido ou se malloc/realloc falharam (nesse caso a lista nao muda). */
static inline int sl_add(StrList *l, const char *s) {
    size_t want, n;
    char **grown;
    char *copy;

    if (!l || !s) return 0;

    if (l->count == l->cap) {
        want = (size_t)l->cap * 2;
        if (want == 0) want = SL_INIT_CAP;
        if (want > (size_t)INT_MAX) want = (size_t)INT_MAX;
        grown = realloc(l->items, want * sizeof *grown);
        if (!grown) return 0;
        l->items = grown;
        l->cap = (int)want;
    }

    n = strlen(s) + 1;
    copy = malloc(n);
    if (!copy) return 0;
    memcpy(copy, s, n);
    l->items[l->count] = copy;
    l->count++;
    return 1;
}

/* Devolve a string na posicao i, ou NULL se i nao existe (i < 0 ou i >=
 * sl_count). O apontador e o que esta guardado na lista: podes ler e
 * modificar o conteudo, mas nao podes free() nem realocar a string. */
static inline char *sl_get(StrList *l, int i) {
    if (!l || i < 0 || i >= l->count) return NULL;
    return l->items[i];
}

/* Remove a string da posicao i, liberta-a e desloca as outras para manter
 * a ordem. Devolve 1 se removeu, 0 se i nao existe. */
static inline int sl_remove(StrList *l, int i) {
    if (!l || i < 0 || i >= l->count) return 0;
    free(l->items[i]);
    if (i < l->count - 1) {
        memmove(&l->items[i], &l->items[i + 1],
                (size_t)(l->count - i - 1) * sizeof *l->items);
    }
    l->count--;
    return 1;
}

/* Devolve o indice da primeira string igual a s (comparacao strcmp,
 * distinguindo maiusculas de minusculas), ou -1 se nao existe. */
static inline int sl_find(const StrList *l, const char *s) {
    int i;
    if (!l || !s) return -1;
    for (i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], s) == 0) return i;
    }
    return -1;
}

/* Numero de strings na lista (0 se o apontador for NULL). */
static inline int sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* Liberta todas as strings e o array, e deixa a lista pronta a usar outra
 * vez (vazia, sem memoria reservada). */
static inline void sl_free(StrList *l) {
    int i;
    if (!l) return;
    if (l->items) {
        for (i = 0; i < l->count; i++) free(l->items[i]);
        free(l->items);
    }
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */