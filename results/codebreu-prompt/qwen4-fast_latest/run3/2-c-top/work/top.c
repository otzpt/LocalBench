#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

struct entry {
    char *name;
    int value;
};

struct list {
    struct entry *items;
    size_t len;
    size_t cap;
};

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
           c == '\v' || c == '\f';
}

static struct entry *push(struct list *l, const char *name, size_t namelen,
                          int value)
{
    if (l->len == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 4;
        struct entry *items = realloc(l->items, cap * sizeof *items);
        if (!items) {
            fprintf(stderr, "sem memoria\n");
            exit(1);
        }
        l->items = items;
        l->cap = cap;
    }
    struct entry *e = &l->items[l->len++];
    e->name = malloc(namelen + 1);
    if (!e->name) {
        fprintf(stderr, "sem memoria\n");
        exit(1);
    }
    memcpy(e->name, name, namelen);
    e->name[namelen] = '\0';
    e->value = value;
    return e;
}

int main(void)
{
    struct list l = {0};
    long long sum = 0;
    size_t best = 0; /* index; only valid when l.len > 0 */
    char *line = NULL;
    size_t linecap = 0;

    while (getline(&line, &linecap, stdin) != -1) {
        char *p = line;
        while (is_space(*p))
            p++;
        if (!*p)
            continue; /* linha em branco */
        char *start = p;
        while (*p && !is_space(*p))
            p++;
        size_t namelen = (size_t)(p - start);
        while (*p && is_space(*p))
            p++;
        if (!*p)
            continue; /* sem valor */
        char *end;
        long v = strtol(p, &end, 10);
        if (end == p || v < INT_MIN || v > INT_MAX)
            continue; /* valor invalido */
        size_t idx = l.len;
        push(&l, start, namelen, (int)v);
        if (idx == 0 || l.items[idx].value > l.items[best].value)
            best = idx;
        sum += v;
    }
    free(line);

    if (l.len == 0) {
        printf("sem dados\n");
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", l.items[best].name, l.items[best].value);

    for (size_t i = 0; i < l.len; i++)
        free(l.items[i].name);
    free(l.items);
    return 0;
}
