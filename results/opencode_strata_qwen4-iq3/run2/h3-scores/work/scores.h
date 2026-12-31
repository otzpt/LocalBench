/*
 * scores.h - top 10 high score table, header-only.
 *
 * Include this in every .c file that needs it. All functions are
 * static inline, so including it in several .c files is safe (no
 * duplicate symbols at link time).
 *
 * Rules:
 *   - Highest score first. On a tie, the older entry stays ahead,
 *     so a new equal score is placed *after* the existing ones.
 *   - Names may contain spaces; only the first 15 characters are kept.
 *   - hs_save/hs_load use a simple text format: one "score name" per line.
 */

#ifndef HS_SCORES_H
#define HS_SCORES_H

#include <stdio.h>
#include <string.h>

#define HS_MAX_ENTRIES 10
#define HS_NAME_LEN    15

typedef struct {
    char name[HS_NAME_LEN + 1]; /* 15 chars + '\0' */
    int  score;
} hs_entry;

typedef struct {
    hs_entry entry[HS_MAX_ENTRIES];
    int count;
} Scores;

/* Reset the table to empty. Call this once on your Scores variable. */
static inline void hs_init(Scores *s)
{
    if (s)
        memset(s, 0, sizeof(*s));
}

/*
 * Add a score. Returns the position 1..10 where the entry was placed,
 * or 0 if it did not make the top 10.
 * Tie rule: entries with the same score keep their order, the older one
 * stays ahead, so an equal score is inserted after them.
 */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int pos, i, last, n;

    if (!s || !name)
        return 0;

    /* first index whose score is strictly lower than the new one */
    pos = 0;
    while (pos < s->count && s->entry[pos].score >= score)
        pos++;

    if (s->count >= HS_MAX_ENTRIES && pos >= HS_MAX_ENTRIES)
        return 0; /* table is full and this score is too low */

    /* shift entries down to make room */
    last = (s->count < HS_MAX_ENTRIES) ? s->count : HS_MAX_ENTRIES - 1;
    for (i = last - 1; i >= pos; i--)
        s->entry[i + 1] = s->entry[i];

    /* copy the name, truncated to HS_NAME_LEN characters */
    n = 0;
    while (n < HS_NAME_LEN && name[n] != '\0') {
        s->entry[pos].name[n] = name[n];
        n++;
    }
    s->entry[pos].name[n] = '\0';
    s->entry[pos].score = score;

    if (s->count < HS_MAX_ENTRIES)
        s->count++;

    return pos + 1;
}

/* Number of entries currently in the table (0..10). */
static inline int hs_count(const Scores *s)
{
    return s ? s->count : 0;
}

/* Name of entry i (0-based). Returns "" if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count)
        return "";
    return s->entry[i].name;
}

/* Score of entry i (0-based). Returns 0 if i is out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count)
        return 0;
    return s->entry[i].score;
}

/*
 * Save the table to a text file. Returns 1 on success, 0 on failure.
 */
static inline int hs_save(const Scores *s, const char *path)
{
    int i;
    FILE *f;

    if (!s || !path)
        return 0;

    f = fopen(path, "w");
    if (!f)
        return 0;

    for (i = 0; i < s->count; i++)
        fprintf(f, "%d %s\n", s->entry[i].score, s->entry[i].name);

    if (fclose(f) != 0)
        return 0;
    return 1;
}

/*
 * Load the table from a text file. Returns 1 if the file was opened
 * and parsed, 0 if it could not be opened (then the table is left
 * empty). Broken or garbage lines are skipped, never fatal.
 * Lines are parsed as "<score> <name>", name truncated to 15 chars.
 */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[128];
    char name[HS_NAME_LEN + 1];
    int n;

    if (!s || !path)
        return 0;

    hs_init(s); /* start empty; stays empty if the file is missing */

    f = fopen(path, "r");
    if (!f)
        return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        char *p = line;
        long v = 0;
        int valid = 0;

        while (*p == ' ' || *p == '\t')
            p++;
        if (*p < '0' || *p > '9')
            continue; /* broken line, skip it */

        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            if (v > 2000000000L)
                v = 2000000000L; /* clamp garbage, no overflow */
            valid = 1;
            p++;
        }
        if (!valid)
            continue;

        while (*p == ' ' || *p == '\t')
            p++;

        /* the rest of the line is the name (may contain spaces) */
        n = 0;
        while (n < HS_NAME_LEN && p[n] != '\0' && p[n] != '\n' && p[n] != '\r') {
            name[n] = p[n];
            n++;
        }
        name[n] = '\0';
        if (n == 0)
            continue; /* score without a name is treated as broken */

        hs_add(s, name, (int)v); /* re-sorts, keeps ties in order, caps at 10 */
    }

    fclose(f);
    return 1;
}

#endif /* HS_SCORES_H */
