#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 63

struct entry {
    char name[NAME_MAX_LEN + 1];
    long long value;
};

struct list {
    struct entry *items;
    size_t len;
    size_t cap;
};

static struct entry *push(struct list *l, const char *name, long long value)
{
    if (l->len == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 4;
        struct entry *items = realloc(l->items, cap * sizeof *items);
        if (!items) {
            free(l->items);
            fputs("erro: sem memoria\n", stderr);
            exit(EXIT_FAILURE);
        }
        l->items = items;
        l->cap = cap;
    }
    struct entry *e = &l->items[l->len++];
    snprintf(e->name, sizeof e->name, "%s", name);
    e->value = value;
    return e;
}

/*
 * Le uma linha "nome valor". O ultimo token e o valor e tudo o que vier antes
 * e o nome. Devolve 0 (linha ignorada) se a linha nao tem os dois: vazia, sem
 * valor, ou com um valor que nao e um inteiro.
 */
static int parse_line(char *line, char *name, size_t namesz, long long *value)
{
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' ||
                       line[len - 1] == ' '  || line[len - 1] == '\t'))
        line[--len] = '\0';
    if (len == 0)
        return 0;

    size_t i = len;
    while (i > 0 && line[i - 1] != ' ' && line[i - 1] != '\t')
        i--;
    if (i == 0)
        return 0;              /* so um token: falta o valor */
    line[i - 1] = '\0';        /* corta no separador */

    size_t nlen = i - 1;
    while (nlen > 0 && (line[nlen - 1] == ' ' || line[nlen - 1] == '\t'))
        line[--nlen] = '\0';
    if (nlen == 0)
        return 0;              /* so o valor, sem nome */

    char *num = line + i;
    char *end;
    errno = 0;
    long long v = strtoll(num, &end, 10);
    if (end == num || *end != '\0' || errno == ERANGE)
        return 0;

    snprintf(name, namesz, "%s", line);
    *value = v;
    return 1;
}

int main(void)
{
    struct list l = {0};
    size_t best = 0;
    long long sum = 0;
    char *line = NULL;
    size_t linecap = 0;
    ssize_t n;

    while ((n = getline(&line, &linecap, stdin)) != -1) {
        char name[NAME_MAX_LEN + 1];
        long long value;
        if (!parse_line(line, name, sizeof name, &value))
            continue;
        push(&l, name, value);
        if (l.len == 1 || l.items[l.len - 1].value > l.items[best].value)
            best = l.len - 1;
        sum += value;
    }
    free(line);

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
        return EXIT_SUCCESS;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%lld)\n", l.items[best].name, l.items[best].value);
    free(l.items);
    return EXIT_SUCCESS;
}
