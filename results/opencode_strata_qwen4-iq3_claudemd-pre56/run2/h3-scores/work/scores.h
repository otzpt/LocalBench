/* scores.h -- top-10 high score table, header-only.
 *
 * Include it in every .c file that uses it. All functions are static
 * inline, so including this in multiple translation units is safe.
 * Requires C99 or newer.
 *
 * Usage:
 *   Scores s;
 *   hs_init(&s);                          // empty table
 *   int pos = hs_add(&s, "player name", 120);  // 1..10, or 0 if it did not make the top 10
 *   hs_save(&s, "scores.dat");            // 1 ok, 0 failed
 *   hs_load(&s, "scores.dat");            // 1 ok, 0 failed (missing file leaves the table empty)
 *
 * Order: highest score first. On a tie the older entry stays ahead.
 * Names: up to 15 characters are kept, spaces are fine. Control
 * characters (bytes < 32) are replaced with spaces so the save file
 * always stays one entry per line.
 */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <string.h>

#define HS_MAX      10
#define HS_NAME_LEN 15

typedef struct {
    char names[HS_MAX][HS_NAME_LEN + 1];
    int  scores[HS_MAX];
    int  count;
} Scores;

static inline void hs_init(Scores *s)
{
    if (s == NULL) return;
    s->count = 0;
    for (int i = 0; i < HS_MAX; i++) {
        s->names[i][0] = '\0';
        s->scores[i] = 0;
    }
}

/* Insert score. Returns the position 1..10, or 0 if the table is full
 * and the score does not beat (or tie) the lowest entry. Ties go behind
 * the existing entry, so an older equal score keeps its place. */
static inline int hs_add(Scores *s, const char *name, int score)
{
    if (s == NULL || name == NULL) return 0;

    /* first position whose score is lower than the new one */
    int i = 0;
    while (i < s->count && s->scores[i] >= score) i++;
    if (i >= HS_MAX) return 0;

    if (s->count == HS_MAX) {
        /* full: shift down from i, the old last entry is dropped */
        for (int j = HS_MAX - 1; j > i; j--) {
            s->scores[j] = s->scores[j - 1];
            memcpy(s->names[j], s->names[j - 1], HS_NAME_LEN + 1);
        }
    } else {
        for (int j = s->count; j > i; j--) {
            s->scores[j] = s->scores[j - 1];
            memcpy(s->names[j], s->names[j - 1], HS_NAME_LEN + 1);
        }
        s->count++;
    }

    s->scores[i] = score;

    int n = 0;
    while (n < HS_NAME_LEN && name[n] != '\0') {
        unsigned char c = (unsigned char)name[n];
        s->names[i][n] = (c < 32) ? ' ' : (char)c;
        n++;
    }
    s->names[i][n] = '\0';

    return i + 1;
}

static inline int hs_count(const Scores *s)
{
    return (s != NULL) ? s->count : 0;
}

/* Name at index i (0-based), or NULL if out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return NULL;
    return s->names[i];
}

/* Score at index i (0-based), or 0 if out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return 0;
    return s->scores[i];
}

/* Writes the table to path, one "score name" line per entry.
 * Returns 1 on success, 0 on failure (bad path, disk full, ...). */
static inline int hs_save(const Scores *s, const char *path)
{
    if (s == NULL || path == NULL) return 0;
    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;
    for (int i = 0; i < s->count; i++) {
        if (fprintf(f, "%d %s\n", s->scores[i], s->names[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

/* Reads the table from path. Returns 1 if the file was read (bad lines
 * are skipped), 0 if it could not be opened or read; on 0 the table is
 * untouched, so a missing file leaves it empty. A broken file never
 * crashes: unparseable lines are ignored. */
static inline int hs_load(Scores *s, const char *path)
{
    if (s == NULL || path == NULL) return 0;
    FILE *f = fopen(path, "r");
    if (f == NULL) return 0;

    hs_init(s);

    char line[64]; /* a valid line is at most 11 + 1 + 15 + 1 chars */
    while (fgets(line, sizeof line, f) != NULL) {
        int score = 0;
        char name[HS_NAME_LEN + 1];
        name[0] = '\0';
        if (sscanf(line, "%d %15[^\n]", &score, name) < 1) continue;
        hs_add(s, name, score);
    }

    int ok = !ferror(f);
    fclose(f);
    return ok ? 1 : 0;
}

#endif /* SCORES_H */
