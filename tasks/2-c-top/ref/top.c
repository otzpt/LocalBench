#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 256

struct entry {
    char name[NAME_MAX_LEN];
    int value;
};

struct list {
    struct entry *items;
    size_t len;
    size_t cap;
};

static size_t push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 4;
        struct entry *p = realloc(l->items, l->cap * sizeof *p);
        if (!p) {
            perror("realloc");
            exit(1);
        }
        l->items = p;
    }
    struct entry *e = &l->items[l->len++];
    snprintf(e->name, sizeof e->name, "%s", name);
    e->value = value;
    return l->len - 1;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    char name[NAME_MAX_LEN];
    int value;
    long long sum = 0;

    while (scanf("%255s %d", name, &value) == 2) {
        size_t i = push(&l, name, value);
        if (l.items[i].value > l.items[best].value)
            best = i;
        sum += value;
    }

    if (l.len == 0) {
        puts("sem dados");
        return 0;
    }
    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return 0;
}
