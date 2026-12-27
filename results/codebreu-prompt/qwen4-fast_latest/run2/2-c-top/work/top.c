#include <stdio.h>
#include <stdlib.h>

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
        size_t newcap = l->cap ? l->cap * 2 : 4;
        struct entry *tmp = realloc(l->items, newcap * sizeof *l->items);
        if (!tmp) {
            perror("realloc");
            exit(1);
        }
        l->items = tmp;
        l->cap = newcap;
    }
    struct entry *e = &l->items[l->len++];
    snprintf(e->name, sizeof e->name, "%.*s", (int)(sizeof e->name - 1), name);
    e->value = value;
    return e;
}

int main(void)
{
    struct list l = {0};
    size_t best_idx = 0;
    int have_best = 0;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        push(&l, name, value);
        if (!have_best || l.items[l.len - 1].value > l.items[best_idx].value) {
            best_idx = l.len - 1;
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
    printf("maior: %s (%d)\n", l.items[best_idx].name, l.items[best_idx].value);
    free(l.items);
    return 0;
}
