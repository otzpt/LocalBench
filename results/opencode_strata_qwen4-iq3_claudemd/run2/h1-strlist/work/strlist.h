/* strlist.h -- dynamic list of strings, header-only.
 *
 * Include this in every .c file that uses it. All functions are
 * static inline so including it in multiple translation units does
 * not produce duplicate symbols at link time.
 *
 * Strings are copied on sl_add, so the caller can free or reuse the
 * buffer it passed in.
 */

#ifndef STRLIST_H
#define STRLIST_H

#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;  /* array of pointers to heap-allocated strings */
    size_t count;  /* number of valid strings */
    size_t cap;    /* number of slots allocated in items */
} StrList;

/* Prepares an empty list. Does not free anything, so call sl_free
 * first if the list may already hold strings. */
static inline void sl_init(StrList *l) {
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

/* Copies s into the list. Returns 1 on success, 0 if l or s is NULL
 * or if memory allocation fails (list stays valid in that case). */
static inline int sl_add(StrList *l, const char *s) {
    if (!l || !s) {
        return 0;
    }
    if (l->count == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        char **tmp = realloc(l->items, newcap * sizeof *tmp);
        if (!tmp) {
            return 0;  /* realloc failure keeps the old array intact */
        }
        l->items = tmp;
        l->cap = newcap;
    }
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (!copy) {
        return 0;
    }
    memcpy(copy, s, n);
    l->items[l->count++] = copy;
    return 1;
}

/* Returns the string at index i, or NULL if i does not exist.
 * The string belongs to the list, do not free it. */
static inline const char *sl_get(const StrList *l, size_t i) {
    if (!l || i >= l->count) {
        return NULL;
    }
    return l->items[i];
}

/* Removes the string at index i and shifts the rest down, preserving
 * order. Returns 1 on success, 0 if i does not exist. */
static inline int sl_remove(StrList *l, size_t i) {
    if (!l || i >= l->count) {
        return 0;
    }
    free(l->items[i]);
    memmove(&l->items[i], &l->items[i + 1],
            (l->count - i - 1) * sizeof *l->items);
    l->count--;
    return 1;
}

/* Returns the index of the first exact match of s, or -1 if there
 * is none. Returns -1 if s is NULL. */
static inline int sl_find(const StrList *l, const char *s) {
    if (!l || !s) {
        return -1;
    }
    for (size_t i = 0; i < l->count; i++) {
        if (strcmp(l->items[i], s) == 0) {
            return (int)i;
        }
    }
    return -1;
}

/* Number of strings currently in the list. */
static inline size_t sl_count(const StrList *l) {
    return l ? l->count : 0;
}

/* Frees every string and the array, and leaves the list empty and
 * ready for sl_init to be skipped on reuse (it is already reset). */
static inline void sl_free(StrList *l) {
    if (!l) {
        return;
    }
    for (size_t i = 0; i < l->count; i++) {
        free(l->items[i]);
    }
    free(l->items);
    l->items = NULL;
    l->count = 0;
    l->cap = 0;
}

#endif /* STRLIST_H */
