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
        struct entry *tmp = realloc(l->items, cap * sizeof *l->items);
        if (!tmp) {
            fprintf(stderr, "erro: sem memoria\n");
            exit(1);
        }
        l->items = tmp;
        l->cap = cap;
    }
    struct entry *e = &l->items[l->len++];
    strncpy(e->name, name, NAME_MAX_LEN - 1);
    e->name[NAME_MAX_LEN - 1] = '\0';
    e->value = value;
    return e;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        push(&l, name, value);
        sum += value;
    }

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
        return 0;
    }

    for (size_t i = 1; i < l.len; i++)
        if (l.items[i].value > l.items[best].value)
            best = i;

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return 0;
}
