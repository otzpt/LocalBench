/*
 * scores.h - header-only top-10 high score table.
 *
 * Include in one or more .c files; all functions are static inline,
 * state lives in the Scores struct, so no linker symbols are exported.
 *
 * File format (saved by hs_save): one entry per line, "<score> <name>\n".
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

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s) memset(s, 0, sizeof *s);
}

/*
 * Add a score. Sorted highest first; on a tie the older entry stays ahead,
 * so a new score only overtakes entries strictly lower than itself.
 * Names are truncated to HS_NAME_LEN (15) characters.
 * Returns the new position 1..10, or 0 if it did not make the top 10.
 */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int pos, i, n;
    char dst[HS_NAME_LEN + 1];

    if (!s) return 0;
    if (s->count >= HS_MAX && score <= s->scores[HS_MAX - 1]) return 0;

    /* insertion point: after all entries with score >= ours (ties keep older first) */
    pos = 0;
    while (pos < s->count && s->scores[pos] >= score) pos++;

    /* shift lower entries down; when the table is full the last entry is dropped */
    {
        int last = (s->count < HS_MAX) ? s->count : HS_MAX - 1;
        for (i = last; i > pos; i--) {
            s->scores[i] = s->scores[i - 1];
            memcpy(s->names[i], s->names[i - 1], HS_NAME_LEN + 1);
        }
    }

    s->scores[pos] = score;
    if (s->count < HS_MAX) s->count++;

    /* copy name, keeping at most HS_NAME_LEN characters */
    n = 0;
    if (name) {
        while (name[n] && n < HS_NAME_LEN) { dst[n] = name[n]; n++; }
    }
    dst[n] = '\0';
    memcpy(s->names[pos], dst, HS_NAME_LEN + 1);

    return pos + 1;
}

/* Number of entries currently in the table (0..HS_MAX). */
static inline int hs_count(const Scores *s)
{
    return s ? s->count : 0;
}

/* Name at index i (0-based), or NULL if out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count) return NULL;
    return s->names[i];
}

/* Score at index i (0-based), or -1 if out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count) return -1;
    return s->scores[i];
}

/* Write the table to a file. Returns 1 on success, 0 on failure. */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *fp;
    int i, ok;

    if (!s || !path) return 0;
    fp = fopen(path, "w");
    if (!fp) return 0;

    ok = 1;
    for (i = 0; i < s->count; i++) {
        if (fprintf(fp, "%d %s\n", s->scores[i], s->names[i]) < 0) { ok = 0; break; }
    }
    if (fflush(fp) != 0) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    return ok;
}

/*
 * Load the table from a file. Returns 1 if the file was opened (even if
 * empty or partially readable), 0 if it could not be opened - in that case
 * the table is left untouched. Malformed lines are skipped; the file can
 * never crash the caller.
 */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *fp;
    char line[128];
    char nm[HS_NAME_LEN + 1];
    int sc, ret;

    if (!s || !path) return 0;
    fp = fopen(path, "r");
    if (!fp) return 0;

    s->count = 0;
    while (s->count < HS_MAX && fgets(line, sizeof line, fp)) {
        nm[0] = '\0';
        ret = sscanf(line, "%d %15[^\n]", &sc, nm);
        if (ret < 1) continue;              /* garbage line: skip */
        if (ret < 2) nm[0] = '\0';          /* score without name */
        hs_add(s, nm, sc);                  /* re-sorts and truncates the name */
    }
    fclose(fp);
    return 1;
}

#endif /* SCORES_H */