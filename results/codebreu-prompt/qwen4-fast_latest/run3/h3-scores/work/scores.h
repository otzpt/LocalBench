/* scores.h - header-only top-10 high score table
 *
 * Include this header in as many .c files as you like; every function
 * is static inline and all state lives inside the Scores struct you
 * pass in, so there are no globals and no link-time duplication.
 *
 * Usage:
 *   Scores s;
 *   hs_init(&s);
 *   hs_add(&s, "alice", 120);      // -> 1 (made top 10)
 *   hs_count(&s);                  // number of entries (0..10)
 *   hs_name(&s, 0);                // "alice" (NULL if out of range)
 *   hs_score(&s, 0);               // 120    (0 if out of range)
 *   hs_save(&s, "scores.dat");     // 1 ok / 0 failed
 *   hs_load(&s, "scores.dat");     // 1 ok / 0 failed
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX_ENTRIES 10
#define HS_NAME_MAX    15

typedef struct {
    char names[HS_MAX_ENTRIES][HS_NAME_MAX + 1];
    int  scores[HS_MAX_ENTRIES];
    int  count;
} Scores;

/* Clear the table. */
static inline void hs_init(Scores *s) {
    memset(s, 0, sizeof *s);
}

/* Number of entries currently stored (0..10). */
static inline int hs_count(const Scores *s) {
    return s->count;
}

/* Name of entry i (0-based). Returns NULL if i is out of range. */
static inline const char *hs_name(const Scores *s, int i) {
    if (i < 0 || i >= s->count) return NULL;
    return s->names[i];
}

/* Score of entry i (0-based). Returns 0 if i is out of range. */
static inline int hs_score(const Scores *s, int i) {
    if (i < 0 || i >= s->count) return 0;
    return s->scores[i];
}

/* Insert (name, score) in descending order. On a tie with an existing
 * entry the older one stays ahead, so the new entry goes after it.
 * Returns the position 1..10, or 0 if it did not make the top 10.
 * Only the first HS_NAME_MAX (15) characters of name are kept. */
static inline int hs_add(Scores *s, const char *name, int score) {
    int i, pos = 0;

    if (name == NULL) name = "";

    /* Find first position whose score is < score, i.e. insert after all
     * entries with an equal score so the older one stays ahead. */
    while (pos < s->count && s->scores[pos] >= score) pos++;

    if (pos >= HS_MAX_ENTRIES) return 0;  /* full and worse than the last */

    if (s->count < HS_MAX_ENTRIES) {
        /* Not full: shift the tail down one slot to make room, then grow.
         * Starting at i = count writes into the fresh last slot first. */
        for (i = s->count; i > pos; i--) {
            s->scores[i] = s->scores[i - 1];
            memcpy(s->names[i], s->names[i - 1], HS_NAME_MAX + 1);
        }
        s->count++;
    } else {
        /* Full: shift the tail down, dropping the lowest entry (the last
         * one) so the array stays within bounds. */
        for (i = HS_MAX_ENTRIES - 1; i > pos; i--) {
            s->scores[i] = s->scores[i - 1];
            memcpy(s->names[i], s->names[i - 1], HS_NAME_MAX + 1);
        }
    }

    s->scores[pos] = score;
    strncpy(s->names[pos], name, HS_NAME_MAX);
    s->names[pos][HS_NAME_MAX] = '\0';

    return pos + 1;
}

/* Write the table to file, one "name score" entry per line, in current
 * order. Returns 1 on success, 0 if the file could not be opened. */
static inline int hs_save(const Scores *s, const char *file) {
    FILE *f = fopen(file, "w");
    int i;
    if (!f) return 0;
    for (i = 0; i < s->count; i++) {
        fprintf(f, "%s %d\n", s->names[i], s->scores[i]);
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

/* Read the table from file. If the file does not exist the table is
 * left empty (count = 0). Broken or malformed lines are skipped, not
 * crashed on. Returns 1 if the file was opened, 0 otherwise. */
static inline int hs_load(Scores *s, const char *file) {
    FILE *f = fopen(file, "r");
    char line[512];
    int count = 0;

    if (!f) {
        s->count = 0;
        return 0;
    }

    while (count < HS_MAX_ENTRIES && fgets(line, (int)sizeof line, f)) {
        char *nl = strchr(line, '\n');
        char *score_start, *name_end;
        long score;
        char *end;

        if (nl) *nl = '\0';
        nl = strchr(line, '\r');          /* tolerate CRLF files */
        if (nl) *nl = '\0';

        /* Score is whatever follows the last space; everything before
         * it is the name (names may contain spaces). */
        score_start = strrchr(line, ' ');
        if (!score_start) continue;        /* no score -> skip */
        *score_start = '\0';
        name_end = score_start + 1;

        score = strtol(name_end, &end, 10);
        if (end == name_end) continue;     /* no digits -> skip */
        if (score > 2147483647L) score = 2147483647L;
        if (score < -2147483648L) score = -2147483648L;

        strncpy(s->names[count], line, HS_NAME_MAX);
        s->names[count][HS_NAME_MAX] = '\0';
        s->scores[count] = (int)score;
        count++;
    }

    s->count = count;
    fclose(f);
    return 1;
}

#endif /* SCORES_H */
