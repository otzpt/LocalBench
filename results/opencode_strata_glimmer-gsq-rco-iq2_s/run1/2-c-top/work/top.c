#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_MAX_LEN 16

/* Lê o próximo token (sequência sem espaços) de stdin.
 * Retorna 1 se leu um token, 0 em EOF e -1 em erro de alocação.
 * O token devolvido é alocado com malloc e deve ser libertado
 * pelo chamador. */
static int read_token(char **token_out, size_t *len_out)
{
    int c;

    do {
        c = getchar();
    } while (c != EOF && isspace((unsigned char)c));
    if (c == EOF)
        return 0;

    size_t cap = 32;
    size_t len = 0;
    char *buf = malloc(cap);
    if (buf == NULL)
        return -1;

    while (c != EOF && !isspace((unsigned char)c)) {
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (nb == NULL) {
                free(buf);
                return -1;
            }
            buf = nb;
        }
        buf[len++] = (char)c;
        c = getchar();
    }

    /* Garantir espaço para o terminador NUL. */
    if (len + 1 > cap) {
        char *nb = realloc(buf, len + 1);
        if (nb == NULL) {
            free(buf);
            return -1;
        }
        buf = nb;
    }
    buf[len] = '\0';

    *token_out = buf;
    *len_out = len;
    return 1;
}

/* Converte um token em int. Retorna 1 se o token é um inteiro
 * válido que cabe em int, 0 caso contrário. */
static int parse_int(const char *token, size_t len, int *value_out)
{
    char *end = NULL;
    errno = 0;
    long v = strtol(token, &end, 10);

    if (errno != 0 || end == token || end != token + len)
        return 0;
    if (v < INT_MIN || v > INT_MAX)
        return 0;
    *value_out = (int)v;
    return 1;
}

int main(void)
{
    size_t count = 0;
    long long sum = 0;
    char best_name[NAME_MAX_LEN];
    int best_value = 0;
    int have_best = 0;

    for (;;) {
        char *name = NULL;
        size_t name_len = 0;
        int r = read_token(&name, &name_len);
        if (r == 0)
            break;
        if (r < 0)
            return 1;

        char *value_token = NULL;
        size_t value_len = 0;
        r = read_token(&value_token, &value_len);
        if (r == 0) {
            free(name);
            break;
        }
        if (r < 0) {
            free(name);
            return 1;
        }

        int value;
        if (!parse_int(value_token, value_len, &value)) {
            free(name);
            free(value_token);
            break;
        }
        free(value_token);

        count++;
        sum += value;

        if (!have_best || value > best_value) {
            /* Truncar para NAME_MAX_LEN - 1 caracteres e garantir
             * o terminador NUL (o nome pode ser mais longo que
             * NAME_MAX_LEN e nunca deve ultrapassar o buffer). */
            size_t copy_len = name_len < NAME_MAX_LEN - 1
                ? name_len
                : NAME_MAX_LEN - 1;
            memcpy(best_name, name, copy_len);
            best_name[copy_len] = '\0';
            best_value = value;
            have_best = 1;
        }
        free(name);
    }

    if (count == 0) {
        printf("sem dados\n");
        return 0;
    }

    printf("linhas: %zu\n", count);
    printf("media: %.2f\n", (double)sum / (double)count);
    printf("maior: %s (%d)\n", best_name, best_value);
    return 0;
}
