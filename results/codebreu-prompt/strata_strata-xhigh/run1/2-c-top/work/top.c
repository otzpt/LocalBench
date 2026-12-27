#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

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

/* Reads one whitespace-delimited token into out, keeping at most outsz - 1
 * characters. A token longer than that does not overflow: the excess is
 * discarded. Returns 0 at end of input. */
static int read_token(FILE *f, char *out, size_t outsz)
{
    int c;
    size_t n = 0;

    do {
        c = fgetc(f);
    } while (c != EOF && isspace((unsigned char)c));
    if (c == EOF)
        return 0;

    while (c != EOF && !isspace((unsigned char)c)) {
        if (n + 1 < outsz)
            out[n++] = (char)c;
        c = fgetc(f);
    }
    out[n] = '\0';
    return 1;
}

/* Copies name with a guaranteed NUL terminator. Returns 0 on allocation
 * failure. */
static int push(struct list *l, const char *name, int value)
{
    if (l->len == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 4;
        struct entry *items = realloc(l->items, cap * sizeof *items);
        if (!items)
            return 0;
        l->items = items;
        l->cap = cap;
    }
    struct entry *e = &l->items[l->len++];
    strncpy(e->name, name, NAME_MAX_LEN - 1);
    e->name[NAME_MAX_LEN - 1] = '\0';
    e->value = value;
    return 1;
}

int main(void)
{
    struct list l = {0};
    /* Index, not pointer: realloc may move the array and leave a pointer to
     * the old block dangling once the list grows past its capacity. */
    size_t best = SIZE_MAX;
    char name[NAME_MAX_LEN];
    int value;
    long long sum = 0;

    for (;;) {
        if (!read_token(stdin, name, sizeof name))
            break;
        if (scanf("%d", &value) != 1) {
            fprintf(stderr, "erro: linha mal formada em '%s', a ler parou aqui\n", name);
            break;
        }
        if (!push(&l, name, value)) {
            fprintf(stderr, "erro: sem memoria\n");
            free(l.items);
            return 1;
        }
        if (best == SIZE_MAX || l.items[l.len - 1].value > l.items[best].value)
            best = l.len - 1;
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
