#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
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
    struct entry *e = &l->items[l->len];
    e->name = strdup(name);
    if (!e->name) {
        fprintf(stderr, "erro: sem memoria\n");
        exit(1);
    }
    e->value = value;
    l->len++;
    return e;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    char *line = NULL;
    size_t linecap = 0;
    long long sum = 0;

    while (getline(&line, &linecap, stdin) != -1) {
        char *p = line;
        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            continue;
        char *start = p;
        while (*p && !isspace((unsigned char)*p))
            p++;
        char term = *p;
        *p = '\0';
        char *q = (term == '\0') ? p : p + 1;
        while (*q && isspace((unsigned char)*q))
            q++;
        char *end;
        long v = strtol(q, &end, 10);
        /* no restore of *p: getline rewrites the buffer from offset 0 */
        if (end == q || v < INT_MIN || v > INT_MAX)
            continue;
        push(&l, start, (int)v);
        if (l.items[l.len - 1].value > l.items[best].value)
            best = l.len - 1;
        sum += v;
    }
    free(line);

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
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