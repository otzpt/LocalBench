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

/* Devolve 0 em sucesso, -1 se a realloc falhar. */
static int push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 4;
        struct entry *items = realloc(l->items, cap * sizeof *items);
        if (!items)
            return -1;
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
    return 0;
}

int main(void)
{
    struct list l = {0};
    /* Guardar indice, nao ponteiro: realloc pode mover o buffer. */
    size_t best = 0;
    int have_best = 0;
    char name[64];
    int value;
    long long sum = 0;

    while (scanf("%63s %d", name, &value) == 2) {
        if (push(&l, name, value) != 0) {
            fprintf(stderr, "erro: sem memoria\n");
            free(l.items);
            return 1;
        }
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