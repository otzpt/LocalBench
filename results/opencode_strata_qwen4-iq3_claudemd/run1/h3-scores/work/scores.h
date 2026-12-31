/* scores.h - top 10 high score table, header only.
 *
 * Include this in as many .c files as you want. Every function and type
 * is self-contained (static inline), so nothing collides at link time.
 *
 * Usage:
 *
 *   #include "scores.h"
 *
 *   Scores s;
 *   hs_init(&s);
 *   hs_load(&s, "scores.dat");          // 1 = loaded, 0 = nothing loaded
 *   int pos = hs_add(&s, "Player One", 120);   // 1..10, or 0 if not top 10
 *   hs_save(&s, "scores.dat");          // 1 = saved, 0 = failed
 *   for (int i = 0; i < hs_count(&s); i++)
 *       printf("%d. %s %lld\n", i + 1, hs_name(&s, i), hs_score(&s, i));
 *
 * File format: one entry per line, "<score> <name>". Names may contain
 * spaces. Control characters in a name (newline, tab, ...) are replaced
 * with spaces when added, so the file format stays sound.
 */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX      10
#define HS_NAME_MAX 15

typedef struct {
    long long score;
    char name[HS_NAME_MAX + 1];
} hs_entry;

typedef struct {
    int count;
    hs_entry e[HS_MAX];
} Scores;

/* Copy at most HS_NAME_MAX characters, turning control characters into
 * spaces so they cannot break the save file format. */
static inline void hs_copy_name(char *dst, const char *src)
{
    int i;
    for (i = 0; i < HS_NAME_MAX && src[i] != '\0'; i++) {
        unsigned char c = (unsigned char)src[i];
        dst[i] = (c < 0x20u) ? ' ' : (char)c;
    }
    dst[i] = '\0';
}

/* Reset the table to empty. Call this before hs_add / hs_load. */
static inline void hs_init(Scores *s)
{
    if (s != NULL) {
        s->count = 0;
        memset(s->e, 0, sizeof s->e);
    }
}

/* Insert a score. Returns the position 1..10, or 0 if it did not make
 * the top 10. Highest score first; on a tie the older entry stays
 * ahead of the new one. */
static inline int hs_add(Scores *s, const char *name, long long score)
{
    int pos, i;

    if (s == NULL || name == NULL)
        return 0;

    /* Find the first entry with a strictly lower score. Everything
     * before pos has a score >= the new one, so ties keep their order
     * (older entries stay ahead). */
    pos = 0;
    while (pos < s->count && s->e[pos].score >= score)
        pos++;

    if (pos >= HS_MAX)
        return 0;                /* would land below the whole table */

    if (s->count < HS_MAX) {
        for (i = s->count; i > pos; i--)
            s->e[i] = s->e[i - 1];
    } else {
        for (i = HS_MAX - 1; i > pos; i--)
            s->e[i] = s->e[i - 1];   /* last entry is pushed out */
    }

    s->e[pos].score = score;
    hs_copy_name(s->e[pos].name, name);

    if (s->count < HS_MAX)
        s->count++;

    return pos + 1;
}

/* Number of entries currently in the table (0..10). */
static inline int hs_count(const Scores *s)
{
    return (s != NULL) ? s->count : 0;
}

/* Name at index i (0-based). Returns NULL if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count || i >= HS_MAX)
        return NULL;
    return s->e[i].name;
}

/* Score at index i (0-based). Returns 0 if i is out of range. */
static inline long long hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count || i >= HS_MAX)
        return 0;
    return s->e[i].score;
}

/* Write the table to path, highest first. 1 = ok, 0 = failed. */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *f;
    int i;

    if (s == NULL || path == NULL)
        return 0;

    f = fopen(path, "w");
    if (f == NULL)
        return 0;

    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%lld %s\n", s->e[i].score, s->e[i].name) < 0) {
            fclose(f);
            return 0;
        }
    }

    return (fclose(f) == 0) ? 1 : 0;
}

/* Read the table from path. 1 = at least one entry loaded, 0 = nothing
 * loaded. A missing file leaves the table empty. Broken or garbage
 * lines are skipped, never crash: only lines of the form
 * "<score> <name>" are accepted. The table is empty after a failed
 * load, so load into a fresh table. */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[512];

    if (s == NULL || path == NULL)
        return 0;

    s->count = 0;

    f = fopen(path, "r");
    if (f == NULL)
        return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        size_t len = strlen(line);
        char *p, *end;
        long long score;

        /* Drop the tail of a line longer than the buffer, otherwise
         * the leftover would be parsed as its own entry. */
        if (len > 0 && line[len - 1] != '\n') {
            int c;
            while ((c = fgetc(f)) != EOF && c != '\n')
                ;
        }

        p = line;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0' || *p == '\n' || *p == '\r')
            continue;                    /* blank line */

        score = strtoll(p, &end, 10);
        if (end == p)
            continue;                    /* no score at the start, skip */

        p = end;
        while (*p == ' ' || *p == '\t')
            p++;

        len = strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r'))
            p[--len] = '\0';

        if (len == 0)
            continue;                    /* score without a name, skip */

        hs_add(s, p, score);
    }

    fclose(f);
    return (s->count > 0) ? 1 : 0;
}

#endif /* SCORES_H */
