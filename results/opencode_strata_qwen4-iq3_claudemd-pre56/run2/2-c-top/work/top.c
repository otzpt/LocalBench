#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 16
#define NAME_SCAN_LEN 63 /* largest token scanf will store into name[64] */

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
            fprintf(stderr, "erro: sem memoria\n");
            exit(1);
        }
        l->items = tmp;
        l->cap = newcap;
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
    /* index, not pointer: realloc can move the array and invalidate pointers */
    size_t best_i = 0;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        push(&l, name, value);
        if (l.len == 1 || l.items[l.len - 1].value > l.items[best_i].value)
            best_i = l.len - 1;
        sum += value;
    }

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best_i].name, l.items[best_i].value);
    free(l.items);
    return 0;
}