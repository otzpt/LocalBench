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
        l->cap = l->cap ? l->cap * 2 : 4;
        l->items = realloc(l->items, l->cap * sizeof *l->items);
    }
    struct entry *e = &l->items[l->len++];
    strncpy(e->name, name, NAME_MAX_LEN);
    e->value = value;
    return e;
}

int main(void)
{
    struct list l = {0};
    struct entry *best = NULL;
    char name[64];
    int value;
    int sum = 0;

    while (scanf("%s %d", name, &value) == 2) {
        struct entry *e = push(&l, name, value);
        if (!best || e->value > best->value)
            best = e;
        sum += value;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)(sum / (int)l.len));
    printf("maior: %s (%d)\n", best->name, best->value);
    free(l.items);
    return 0;
}
