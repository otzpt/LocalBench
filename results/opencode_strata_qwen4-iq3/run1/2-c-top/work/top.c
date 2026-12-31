#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define NAME_MAX_LEN 16
#define NAME_BUF 64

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
            free(l->items);
            l->items = NULL;
            l->cap = 0;
            return NULL;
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
    char name[NAME_BUF];
    int value;
    long long sum = 0;
    int have_best = 0;
    char best_name[NAME_MAX_LEN];
    int best_value = 0;

    while (scanf("%63s", name) == 1) {
        /* nomes com 63+ chars: descartar o resto do token para nao perder a linha */
        if (strlen(name) == sizeof name - 1) {
            int c;
            while ((c = getchar()) != EOF && !isspace((unsigned char)c))
                ;
        }
        if (scanf(" %d", &value) != 1)
            break;
        if (!push(&l, name, value)) {
            fprintf(stderr, "erro: sem memoria\n");
            free(l.items);
            return 1;
        }
        sum += value;
        /* guardar copia do melhor: o ponteiro para items e invalidado pelo realloc */
        if (!have_best || value > best_value) {
            strncpy(best_name, name, NAME_MAX_LEN - 1);
            best_name[NAME_MAX_LEN - 1] = '\0';
            best_value = value;
            have_best = 1;
        }
    }

    if (l.len == 0) {
        printf("sem dados\n");
        free(l.items);
        return 0;
    }

    printf("linhas: %zu\n", l.len);
    printf("media: %.2f\n", (double)sum / (double)l.len);
    printf("maior: %s (%d)\n", best_name, best_value);
    free(l.items);
    return 0;
}
