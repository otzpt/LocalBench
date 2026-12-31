/* Lê linhas "nome valor" do stdin e mostra quantas são, a média e o
 * nome com o maior valor. Com entrada vazia mostra apenas "sem dados".
 */
#define _POSIX_C_SOURCE 200809L  /* getline() */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct entry {
    char *name;        /* cópia dinâmica: qualquer tamanho, sempre terminado */
    long long value;
};

struct list {
    struct entry *items;
    size_t len;
    size_t cap;
};

static char *dupstr(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p != NULL)
        memcpy(p, s, n);
    return p;
}

/* Devolve 0 em sucesso, -1 se faltar memória. */
static int list_push(struct list *l, const char *name, long long value)
{
    if (l->len == l->cap) {
        size_t ncap = l->cap ? l->cap * 2 : 4;
        struct entry *ni = realloc(l->items, ncap * sizeof *ni);
        if (ni == NULL)
            return -1;
        l->items = ni;
        l->cap = ncap;
    }
    struct entry *e = &l->items[l->len];
    e->name = dupstr(name);
    if (e->name == NULL)
        return -1;
    e->value = value;
    l->len++;
    return 0;
}

static void list_free(struct list *l)
{
    for (size_t i = 0; i < l->len; i++)
        free(l->items[i].name);
    free(l->items);
    l->items = NULL;
    l->len = l->cap = 0;
}

int main(void)
{
    struct list l = {0};
    long long sum = 0;
    size_t best = 0;      /* índice, não ponteiro: o realloc pode mover o array */
    int have_best = 0;

    char *line = NULL;
    size_t linecap = 0;
    ssize_t n;

    /* getline aguenta linhas de qualquer tamanho (sem overflow de buffer). */
    while ((n = getline(&line, &linecap, stdin)) != -1) {
        /* remove o final de linha (e \r em ficheiros CRLF) */
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';

        char *p = line;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0')
            continue;                  /* linha em branco */

        char *name = p;
        while (*p != '\0' && *p != ' ' && *p != '\t')
            p++;
        if (*p == '\0')
            continue;                  /* linha sem valor */
        *p++ = '\0';
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0')
            continue;                  /* linha sem valor */

        char *end;
        long long value = strtoll(p, &end, 10);
        while (*end == ' ' || *end == '\t')
            end++;
        if (*end != '\0')
            continue;                  /* valor não é um inteiro válido */

        if (list_push(&l, name, value) != 0) {
            list_free(&l);
            free(line);
            fprintf(stderr, "erro de memoria\n");
            return 1;
        }
        sum += value;
        if (!have_best || value > l.items[best].value) {
            best = l.len - 1;
            have_best = 1;
        }
    }
    free(line);

    if (l.len == 0) {
        printf("sem dados\n");
        list_free(&l);
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%lld)\n", l.items[best].name, l.items[best].value);

    list_free(&l);
    return 0;
}