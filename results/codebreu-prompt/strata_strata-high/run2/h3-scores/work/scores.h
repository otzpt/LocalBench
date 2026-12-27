/*
 * scores.h -- header-only top-10 high score table.
 *
 * Include in one .c file per module that needs it. All functions are
 * `static inline`, so every translation unit gets its own copy, the
 * linker will not complain about multiple definitions, and unused
 * functions do not trigger -Wunused-function warnings.
 *
 * Usage:
 *   Scores s;
 *   hs_init(&s);
 *   hs_add(&s, "Player One", 120);   // returns 1..10, or 0 if not top 10
 *   hs_count(&s);
 *   hs_name(&s, 0), hs_score(&s, 0);
 *   hs_save(&s, "scores.dat");       // returns 1 on success, 0 on failure
 *   hs_load(&s, "scores.dat");       // returns 1 on success, 0 on failure
 */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX       10  /* table capacity                        */
#define HS_NAME_MAX  15  /* kept characters per name               */
#define HS_LINE_MAX  64  /* max bytes read per line when loading   */

typedef struct {
    char names[HS_MAX][HS_NAME_MAX + 1];
    int  scores[HS_MAX];
    int  count;
} Scores;

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    s->count = 0;
}

/*
 * Add a score. Highest first; on a tie the older entry stays ahead,
 * so the new entry is inserted after every existing entry with an
 * equal score. Returns the new position 1..10, or 0 if the score did
 * not make the top 10. Only the first HS_NAME_MAX characters of the
 * name are kept; spaces are allowed.
 */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int i;

    /* find insertion index: after all entries with score >= ours */
    for (i = 0; i < s->count && s->scores[i] >= score; i++)
        ;

    if (i >= HS_MAX)
        return 0; /* would fall off the end of the table */

    /* shift lower entries down */
    if (s->count > i) {
        memmove(&s->names[i + 1], &s->names[i],
                (size_t)(s->count - i) * sizeof(s->names[0]));
        memmove(&s->scores[i + 1], &s->scores[i],
                (size_t)(s->count - i) * sizeof(s->scores[0]));
    }

    /* insert the new entry */
    strncpy(s->names[i], name, HS_NAME_MAX);
    s->names[i][HS_NAME_MAX] = '\0';
    s->scores[i] = score;
    if (s->count < HS_MAX)
        s->count++;

    return i + 1;
}

/* Number of entries currently in the table (0..HS_MAX). */
static inline int hs_count(const Scores *s)
{
    return s->count;
}

/* Name of entry i (0-based). Returns "" if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    static const char empty[1] = "";
    if (i < 0 || i >= s->count)
        return empty;
    return s->names[i];
}

/* Score of entry i (0-based). Returns 0 if i is out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (i < 0 || i >= s->count)
        return 0;
    return s->scores[i];
}

/*
 * Save the table to `path`. Format: one line per entry,
 * "<score> <name>\n". Returns 1 on success, 0 on failure.
 */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *f = fopen(path, "w");
    int i;

    if (!f)
        return 0;

    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%d %s\n", s->scores[i], s->names[i]) < 0) {
            fclose(f);
            return 0;
        }
    }

    if (fclose(f) != 0)
        return 0;
    return 1;
}

/*
 * Load the table from `path`, replacing whatever was in it.
 * If the file does not exist the table is left empty and 0 is returned.
 * A broken/garbled file is tolerated: parsing is defensive, bad lines are
 * skipped, and the call never crashes. Returns 1 on success, 0 on failure.
 */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[HS_LINE_MAX];
    char *end;

    hs_init(s);

    f = fopen(path, "r");
    if (!f)
        return 0; /* file missing or unreadable -> empty table */

    while (s->count < HS_MAX && fgets(line, sizeof(line), f)) {
        long score;
        char *p;

        score = strtol(line, &end, 10);
        if (end == line)
            continue;              /* no score at the start: bad line */
        if (score < 0)
            score = 0;

        p = end;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0' || *p == '\n' || *p == '\r')
            continue;              /* no name part: bad line */

        /* strip the trailing newline */
        {
            size_t len = strlen(p);
            while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r'))
                p[--len] = '\0';
        }

        strncpy(s->names[s->count], p, HS_NAME_MAX);
        s->names[s->count][HS_NAME_MAX] = '\0';
        s->scores[s->count] = (int)score;
        s->count++;
    }

    fclose(f);
    return 1;
}

#endif /* SCORES_H */