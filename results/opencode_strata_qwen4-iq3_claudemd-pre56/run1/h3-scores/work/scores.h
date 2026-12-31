/*
 * scores.h -- top-10 high score table.
 *
 * Header-only: #include "scores.h" in every .c file that needs it.
 * All functions are static inline, so including it in more than one
 * translation unit is safe (no linker duplicates, no global state;
 * everything lives in the Scores struct you pass around).
 *
 * File format written by hs_save / read by hs_load, one entry per line:
 *     <score> <name>
 * The score comes first, so names may contain spaces.
 *
 * Example:
 *     Scores s;
 *     hs_init(&s);
 *     hs_load(&s, "scores.dat");
 *     int pos = hs_add(&s, "player name", 120);  // 1..10, or 0
 *     hs_save(&s, "scores.dat");
 */
#ifndef SCORES_H
#define SCORES_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX   10   /* table size */
#define HS_NAME  15   /* characters kept from a name */

typedef struct {
    char name[HS_MAX][HS_NAME + 1];
    long score[HS_MAX];
    int  count;       /* valid entries, 0..HS_MAX */
} Scores;

/* Insert one entry, table stays sorted highest first; on a tie the
 * older entry stays ahead. Returns the 1-based position (1..HS_MAX),
 * or 0 when the entry does not make the table. Shared by hs_add and
 * hs_load. */
static inline int hs_insert(Scores *s, const char *name, long score)
{
    char nm[HS_NAME + 1];
    size_t n = 0;
    int i;

    if (name == NULL)
        name = "";
    while (n < HS_NAME && name[n] != '\0' && name[n] != '\n' && name[n] != '\r')
        n++;
    memcpy(nm, name, n);
    nm[n] = '\0';

    /* Full table: only a score strictly above the current last place
     * gets in, so a tie keeps the older entry ahead. */
    if (s->count >= HS_MAX && score <= s->score[HS_MAX - 1])
        return 0;

    i = (s->count < HS_MAX) ? s->count : HS_MAX - 1;
    while (i > 0 && s->score[i - 1] < score) {
        s->score[i] = s->score[i - 1];
        memcpy(s->name[i], s->name[i - 1], HS_NAME + 1);
        i--;
    }
    s->score[i] = score;
    memcpy(s->name[i], nm, HS_NAME + 1);
    if (s->count < HS_MAX)
        s->count++;
    return i + 1;
}

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s == NULL)
        return;
    s->count = 0;
    memset(s->name, 0, sizeof s->name);
    memset(s->score, 0, sizeof s->score);
}

/* Number of entries currently in the table (0..10). */
static inline int hs_count(const Scores *s)
{
    return (s == NULL) ? 0 : s->count;
}

/* Name at index i (0-based). Returns "" when i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count)
        return "";
    return s->name[i];
}

/* Score at index i (0-based). Returns 0 when i is out of range. */
static inline long hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count)
        return 0;
    return s->score[i];
}

/* Add a score. Returns the position it landed in (1..10), or 0 when
 * it did not make the top 10. Names are truncated to HS_NAME chars. */
static inline int hs_add(Scores *s, const char *name, long score)
{
    if (s == NULL)
        return 0;
    return hs_insert(s, name, score);
}

/* Write the table to path as "<score> <name>" lines.
 * Returns 1 on success, 0 on failure. */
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
        if (fprintf(f, "%ld %s\n", s->score[i], s->name[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0)
        return 0;
    return 1;
}

/* Load the table from path. The table is cleared first, so a missing
 * or broken file leaves it empty (or with only the valid lines found).
 * Malformed lines are skipped, never crash.
 * Returns 1 when at least one entry was loaded, 0 otherwise. */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[256];
    int loaded = 0;

    if (s == NULL || path == NULL)
        return 0;
    hs_init(s);
    f = fopen(path, "r");
    if (f == NULL)
        return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        char *end;
        long score;

        errno = 0;
        score = strtol(line, &end, 10);
        if (end == line || errno == ERANGE)
            continue;               /* no number, or out of range */
        if (*end != ' ')
            continue;               /* score must be followed by a space */
        if (end[1] == '\0' || end[1] == '\n' || end[1] == '\r')
            continue;               /* empty name */
        if (hs_insert(s, end + 1, score))
            loaded++;
    }
    fclose(f);
    return loaded > 0;
}

#endif /* SCORES_H */
