#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 16

struct entry {
    char name[NAME_MAX_LEN];
    int value;
};

struct list {
    struct entry *items;
    size_t len;
    size_t cap;
};

static struct entry *push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 4;
        struct entry *items = realloc(l->items, cap * sizeof *items);
        if (!items) {
            perror("realloc");
            exit(1);
        }
        l->items = items;
        l->cap = cap;
    }
    struct entry *e = &l->items[l->len++];
    size_t n = strlen(name);
    if (n >= NAME_MAX_LEN)
        n = NAME_MAX_LEN - 1;
    memcpy(e->name, name, n);
    e->name[n] = '\0';
    e->value = value;
    return e;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    int have_best = 0;
    char name[64];
    int value;
    long long sum = 0;

    /* %63s: bounded read. Names of 16..63 chars are truncated to 15 on
     * store; a name longer than 63 chars breaks the scan (SIMPLIFICATION:
     * fine for line-based "name value" input, upgrade path is getline plus
     * manual token split). best is an index, not a pointer: realloc moves
     * the array, so a pointer into it dangles after every growth. */
    while (scanf("%63s %d", name, &value) == 2) {
        push(&l, name, value);
        if (!have_best || l.items[l.len - 1].value > l.items[best].value) {
            best = l.len - 1;
            have_best = 1;
        }
        sum += value;
    }

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return 0;
}
