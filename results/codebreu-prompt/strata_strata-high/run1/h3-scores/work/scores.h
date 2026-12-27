/* scores.h - header-only top-10 high score table.
 *
 * Usage:
 *     #include "scores.h"
 *
 *     Scores s;
 *     hs_init(&s);
 *     hs_add(&s, "Steve", 120);      // -> position 1..10, or 0 if not in top 10
 *     hs_save(&s, "scores.dat");     // -> 1 on success, 0 on failure
 *     hs_load(&s, "scores.dat");     // -> 1 if file read, 0 if missing
 *
 * Every function is static inline, so this header can be included from any
 * number of .c files without linker conflicts.
 *
 * File format: one "name score" entry per line. Names may contain spaces;
 * the score is always the last token on the line.
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX_ENTRIES 10
#define HS_NAME_MAX    15

typedef struct {
    char name[HS_MAX_ENTRIES][HS_NAME_MAX + 1];
    long score[HS_MAX_ENTRIES];
    int  count;
} Scores;

/* Copy up to HS_NAME_MAX characters, always NUL-terminated. */
static inline void hs_copy_name(char *dst, const char *src)
{
    int i = 0;
    if (src == NULL) src = "";
    while (i < HS_NAME_MAX && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s == NULL) return;
    memset(s, 0, sizeof *s);
}

/* Insert "name" with "score". Highest score first; on a tie the older
 * (already stored) entry keeps its spot, so the new one goes after it.
 * Names longer than HS_NAME_MAX characters are truncated.
 * Returns the new position, 1..10, or 0 if it did not make the top 10. */
static inline int hs_add(Scores *s, const char *name, long score)
{
    int i;
    if (s == NULL) return 0;

    /* First slot whose score is strictly lower than the new one. */
    for (i = 0; i < s->count && s->score[i] >= score; i++) { }
    if (i >= HS_MAX_ENTRIES) return 0;

    if (i < s->count) {
        int j;
        int start = s->count - 1;
        if (start + 1 >= HS_MAX_ENTRIES)
            start = HS_MAX_ENTRIES - 2; /* table full: last entry is dropped */
        for (j = start; j >= i; j--) {
            s->score[j + 1] = s->score[j];
            memcpy(s->name[j + 1], s->name[j], HS_NAME_MAX + 1);
        }
    }

    hs_copy_name(s->name[i], name);
    s->score[i] = score;
    if (s->count < HS_MAX_ENTRIES) s->count++;
    return i + 1;
}

/* Number of entries currently stored (0..10). */
static inline int hs_count(const Scores *s)
{
    return (s == NULL) ? 0 : s->count;
}

/* Name at index i (0-based). Returns "" if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return "";
    return s->name[i];
}

/* Score at index i (0-based). Returns 0 if i is out of range. */
static inline long hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return 0;
    return s->score[i];
}

/* Write the table to "path" as "name score\n" lines.
 * Returns 1 on success, 0 on failure (bad path, disk full, ...). */
static inline int hs_save(const Scores *s, const char *path)
{
    int i;
    FILE *f;
    if (s == NULL || path == NULL) return 0;

    f = fopen(path, "w");
    if (f == NULL) return 0;

    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%s %ld\n", s->name[i], s->score[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    return 1;
}

/* Load the table from "path".
 * - Missing file: table is left empty, returns 0.
 * - Broken/corrupt lines (garbage text, missing score, ...) are skipped,
 *   so a damaged file never crashes.
 * Returns 1 if the file was opened and read, 0 otherwise.
 * Entries are read in file order; ties keep the earlier entry ahead,
 * matching hs_add's ordering. */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[256];
    if (s == NULL || path == NULL) return 0;

    hs_init(s);
    f = fopen(path, "r");
    if (f == NULL) return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        size_t len = strlen(line);
        char *score_token;
        char *end;
        long score;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;

        score_token = strrchr(line, ' ');   /* score is the last token */
        if (score_token == NULL) continue;  /* no score: skip line */
        *score_token = '\0';

        score = strtol(score_token + 1, &end, 10);
        if (end == score_token + 1 || *end != '\0') continue; /* not a number */

        hs_add(s, line, score);
    }

    fclose(f);
    return 1;
}

#endif /* SCORES_H */