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

static size_t push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        struct entry *tmp = realloc(l->items, newcap * sizeof *l->items);
        if (!tmp) {
            perror("realloc");
            exit(1);
        }
        l->items = tmp;
        l->cap = newcap;
    }
    size_t idx = l->len++;
    struct entry *e = &l->items[idx];
    strncpy(e->name, name, NAME_MAX_LEN - 1);
    e->name[NAME_MAX_LEN - 1] = '\0';
    e->value = value;
    return idx;
}

int main(void)
{
    struct list l = {0};
    size_t best = (size_t)-1;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        size_t idx = push(&l, name, value);
        if (best == (size_t)-1 || l.items[idx].value > l.items[best].value)
            best = idx;
        sum += value;
    }

    if (l.len == 0) {
        printf("sem dados\n");
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return 0;
}
