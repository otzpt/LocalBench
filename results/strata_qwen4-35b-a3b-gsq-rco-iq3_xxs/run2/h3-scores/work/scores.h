/*
 * scores.h - header-only top-10 highscore table with file save/load.
 *
 * Include this header in one or more .c files; every function is static,
 * so each translation unit gets its own private copy and nothing clashes
 * at link time.
 *
 * Usage:
 *     Scores s;
 *     hs_init(&s);
 *     hs_add(&s, "Player Name", 120);   // returns 1..10 or 0
 *     hs_count(&s);
 *     hs_name(&s, 0);                   // first place name
 *     hs_score(&s, 0);                  // first place score
 *     hs_save(&s, "scores.dat");        // returns 1 or 0
 *     hs_load(&s, "scores.dat");        // returns 1 or 0
 */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <string.h>

#define HS_MAX       10
#define HS_NAME_LEN  15

typedef struct {
    char names[HS_MAX][HS_NAME_LEN + 1];
    int  scores[HS_MAX];
    int  count;
} Scores;

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s == NULL) return;
    memset(s, 0, sizeof *s);
}

/*
 * Insert (name, score) keeping the table sorted highest first.
 * On a tie the older entry stays ahead, so a tied score only gets in
 * when there is a free slot below it. Names are truncated to the first
 * 15 characters (spaces allowed).
 * Returns the position 1..10, or 0 if it did not make the top 10.
 */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int pos = 0, i;

    if (s == NULL) return 0;

    /* find insertion point: after every entry with score >= score */
    while (pos < s->count && s->scores[pos] >= score) pos++;

    if (pos >= HS_MAX) return 0;            /* table full and score too low */
    if (s->count < HS_MAX) s->count++;      /* make room */

    for (i = s->count - 1; i > pos; i--) {
        s->scores[i] = s->scores[i - 1];
        memcpy(s->names[i], s->names[i - 1], HS_NAME_LEN + 1);
    }

    s->scores[pos] = score;
    if (name != NULL) {
        strncpy(s->names[pos], name, HS_NAME_LEN);
        s->names[pos][HS_NAME_LEN] = '\0';
    } else {
        s->names[pos][0] = '\0';
    }

    return pos + 1;
}

/* Number of entries currently stored (0..10). */
static inline int hs_count(const Scores *s)
{
    if (s == NULL) return 0;
    return s->count;
}

/* Name at position i (0 = highest). Returns "" when out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    static const char empty[1] = "";
    if (s == NULL || i < 0 || i >= s->count) return empty;
    return s->names[i];
}

/* Score at position i (0 = highest). Returns 0 when out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return 0;
    return s->scores[i];
}

/* Write the table to path as "score name" per line. Returns 1 or 0. */
static inline int hs_save(const Scores *s, const char *path)
{
    int i;
    FILE *f;

    if (s == NULL || path == NULL) return 0;
    f = fopen(path, "w");
    if (f == NULL) return 0;

    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%d %s\n", s->scores[i], s->names[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

/*
 * Load the table from path, replacing whatever is in s.
 * Returns 1 on success, 0 if the file could not be opened (in that case
 * the table is simply left empty). Garbage or broken lines are skipped,
 * the file can never crash the game, and entries are re-inserted through
 * hs_add so order and the tie rule stay correct.
 */
static inline int hs_load(Scores *s, const char *path)
{
    char line[128];
    FILE *f;

    if (s == NULL) return 0;
    hs_init(s);

    f = fopen(path, "r");
    if (f == NULL) return 0;                /* no file -> empty table */

    while (s->count < HS_MAX && fgets(line, sizeof line, f) != NULL) {
        int score;
        char name[HS_NAME_LEN + 1];
        name[0] = '\0';

        /* score first, then the rest of the line is the name (spaces ok) */
        int fields = sscanf(line, "%d %15[^\n]", &score, name);
        if (fields >= 1) {
            name[HS_NAME_LEN] = '\0';
            hs_add(s, fields == 2 ? name : "", score);
        }
        /* fields == 0: broken line, skip it */
    }

    fclose(f);
    return 1;
}

#endif /* SCORES_H */