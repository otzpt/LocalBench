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

static int push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        size_t newcap = l->cap ? l->cap * 2 : 4;
        struct entry *tmp = realloc(l->items, newcap * sizeof *l->items);
        if (!tmp)
            return -1;
        l->items = tmp;
        l->cap = newcap;
    }
    struct entry *e = &l->items[l->len++];
    strncpy(e->name, name, NAME_MAX_LEN - 1);
    e->name[NAME_MAX_LEN - 1] = '\0';
    e->value = value;
    return 0;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        if (push(&l, name, value) != 0) {
            fprintf(stderr, "erro: sem memoria\n");
            free(l.items);
            return 1;
        }
        /* indice, nao ponteiro: o realloc em push pode mover os itens */
        if (l.len == 1 || l.items[l.len - 1].value > l.items[best].value)
            best = l.len - 1;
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
