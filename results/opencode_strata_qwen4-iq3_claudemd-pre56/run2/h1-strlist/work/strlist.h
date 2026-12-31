/*
 * strlist.h - dynamic list of strings, header only.
 *
 * Usage:
 *     #include "strlist.h"
 *
 *     StrList l;
 *     sl_init(&l);
 *     sl_add(&l, "hello");            returns 1 or 0
 *     const char *s = sl_get(&l, 0);  string or NULL
 *     int i = sl_find(&l, "hello");   index or -1
 *     sl_remove(&l, 0);               returns 1 or 0
 *     sl_free(&l);                    frees all, list ready again
 *
 * All functions are static, so this header can be included in several
 * .c files without duplicate symbol errors at link time.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Silence -Wunused-function in .c files that do not use every function. */
#if defined(__GNUC__) || defined(__clang__)
#define SL_MAYBE_UNUSED __attribute__((unused))
#else
#define SL_MAYBE_UNUSED
#endif

typedef struct {
    char **items;  /* array of strings */
    size_t count;  /* strings in use */
    size_t cap;    /* allocated slots */
} StrList;

/* strdup without POSIX feature macros. */
static SL_MAYBE_UNUSED char *sl_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy != NULL)
        memcpy(copy, s, n);
    return copy;
}

/* Reset the list. Cannot fail. */
static SL_MAYBE_UNUSED void sl_init(StrList *l)
{
    if (l != NULL) {
        l->items = NULL;
        l->count = 0;
        l->cap = 0;
    }
}

/* Store a copy of text. Returns 1 on success, 0 on failure (bad
 * pointer or no memory). The list is unchanged on failure. */
static SL_MAYBE_UNUSED int sl_add(StrList *l, const char *text)
{
    if (l == NULL || text == NULL)
        return 0;

    char *copy = sl_strdup(text);
    if (copy == NULL)
        return 0;

    if (l->count == l->cap) {
        size_t newcap = (l->cap != 0) ? l->cap * 2 : 4;
        char **grown = realloc(l->items, newcap * sizeof(char *));
        if (grown == NULL) {
            free(copy);
            return 0;
        }
        l->items = grown;
        l->cap = newcap;
    }

    l->items[l->count] = copy;
    l->count++;
    return 1;
}

/* String at index i, or NULL if i is out of range. */
static SL_MAYBE_UNUSED const char *sl_get(const StrList *l, int i)
{
    if (l == NULL || i < 0 || (size_t)i >= l->count)
        return NULL;
    return l->items[i];
}

/* Remove the string at index i and shift the rest down, keeping
 * order. Returns 1 on success, 0 if i is out of range. */
static SL_MAYBE_UNUSED int sl_remove(StrList *l, int i)
{
    if (l == NULL || i < 0 || (size_t)i >= l->count)
        return 0;

    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - (size_t)i - 1) * sizeof(char *));
    l->count--;
    return 1;
}

/* Index of the first equal string, or -1. */
static SL_MAYBE_UNUSED int sl_find(const StrList *l, const char *text)
{
    if (l == NULL || text == NULL)
        return -1;

    for (size_t i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], text) == 0)
            return (int)i;
    }
    return -1;
}

/* Number of strings. */
static SL_MAYBE_UNUSED size_t sl_count(const StrList *l)
{
    return (l != NULL) ? l->count : 0;
}

/* Free every string and the array. The list is empty afterwards and
 * can be used again (sl_add works directly, or call sl_init again).
 * Safe to call twice and with NULL. */
static SL_MAYBE_UNUSED void sl_free(StrList *l)
{
    if (l == NULL)
        return;

    for (size_t i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);

    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */
