#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SIMPLIFICATION: fixed-size names (63 chars + NUL). Fine for this tool;
 * switch to dynamically allocated names if longer ones are needed. */
#define NAME_MAX_LEN 64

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
        struct entry *p = realloc(l->items, newcap * sizeof *p);
        if (!p) {
            fprintf(stderr, "erro: sem memoria\n");
            exit(1);
        }
        l->items = p;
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
    char line[512];
    char name[NAME_MAX_LEN];
    int value;
    long sum = 0;

    /* Line-based parse: a malformed or over-long line (name > 63 chars,
     * line > 511 chars) is skipped without losing the rest of the input. */
    while (fgets(line, sizeof line, stdin)) {
        /* %63s keeps the name inside name[64]. */
        if (sscanf(line, "%63s %d", name, &value) == 2) {
            push(&l, name, value);
            sum += value;
        }
    }

    if (l.len == 0) {
        printf("sem dados\n");
        return 0;
    }

    size_t best = 0;
    for (size_t i = 1; i < l.len; i++)
        if (l.items[i].value > l.items[best].value)
            best = i;

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return 0;
}