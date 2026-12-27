/*
 * scores.h -- header-only top-10 high score table.
 *
 * Include this file in as many .c files as you like; everything is
 * `static`, so there are no duplicate-symbol linker problems.
 * Each .c file that includes it gets its own private copy of the
 * code (that is fine and intended).
 *
 * File format written by hs_save(): one entry per line,
 *     "<score> <name>\n"
 * e.g.
 *     120 alice
 *     95 bob smith
 * Names may contain spaces. On load, malformed lines are skipped.
 */

#ifndef HS_SCORES_H
#define HS_SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX_ENTRIES 10
#define HS_NAME_MAX    15   /* only the first 15 characters are kept */

typedef struct {
    char name[HS_NAME_MAX + 1];
    long score;
} hs_entry;

typedef struct {
    hs_entry entries[HS_MAX_ENTRIES];
    int count;              /* how many slots are filled */
} Scores;

/* Copy at most HS_NAME_MAX characters from src into dst, NUL-terminated. */
static void hs_copy_name(char *dst, const char *src)
{
    int i = 0;
    if (!src) { dst[0] = '\0'; return; }
    while (i < HS_NAME_MAX && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Empty the table. */
static void hs_init(Scores *s)
{
    if (s) s->count = 0;
}

/*
 * Insert (name, score) in the table (highest first).
 * On a tie the older entry stays ahead, so the new one goes behind
 * all entries with the same score.
 * Returns the position 1..10, or 0 if it did not make the top 10.
 */
static int hs_add(Scores *s, const char *name, long score)
{
    int i, j;

    if (!s) return 0;

    /* Find insert position: after every entry with score >= score. */
    i = 0;
    while (i < s->count && s->entries[i].score >= score)
        i++;

    if (i >= HS_MAX_ENTRIES)
        return 0;   /* table is full and this score is too low */

    /* Shift everything from i onwards down by one slot.
     * When the table is already full the lowest entry is dropped. */
    {
        int last = (s->count < HS_MAX_ENTRIES)
                 ? s->count - 1
                 : HS_MAX_ENTRIES - 2;   /* keep index j+1 in range */
        for (j = last; j >= i; j--)
            s->entries[j + 1] = s->entries[j];
    }

    hs_copy_name(s->entries[i].name, name);
    s->entries[i].score = score;
    if (s->count < HS_MAX_ENTRIES)
        s->count++;

    return i + 1;
}

/* Number of entries currently in the table (0..10). */
static int hs_count(const Scores *s)
{
    return (s && s->count > 0) ? s->count : 0;
}

/* Name at index i (0-based). Returns "" if i is out of range. */
static const char *hs_name(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count) return "";
    return s->entries[i].name;
}

/* Score at index i (0-based). Returns 0 if i is out of range. */
static long hs_score(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count) return 0;
    return s->entries[i].score;
}

/*
 * Save the table to file. Returns 1 on success, 0 on failure.
 */
static int hs_save(const Scores *s, const char *path)
{
    FILE *f;
    int i;

    if (!s || !path) return 0;
    f = fopen(path, "w");
    if (!f) return 0;

    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%ld %s\n", s->entries[i].score,
                    s->entries[i].name) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

/*
 * Load the table from file. Returns 1 on success, 0 on failure
 * (e.g. the file does not exist -- in that case the table is left
 * empty). Broken or tampered lines are skipped, never crash.
 */
static int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[128];
    int n = 0;

    if (!s || !path) return 0;
    s->count = 0;   /* start empty regardless */

    f = fopen(path, "r");
    if (!f) return 0;   /* file missing -> empty table */

    while (fgets(line, sizeof line, f)) {
        char *p = line;
        char *end;
        long score;

        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '\n' || *p == '\r') continue;

        score = strtol(p, &end, 10);
        if (end == p) continue;            /* no number at all */
        if (score < 0) continue;           /* bogus score */
        if (*end != ' ' && *end != '\t' &&
            *end != '\n' && *end != '\r' && *end != '\0')
            continue;                      /* e.g. "12abc" -- broken */

        p = end;
        while (*p == ' ' || *p == '\t') p++;
        /* strip trailing newline / carriage return */
        {
            size_t len = strlen(p);
            while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r'))
                p[--len] = '\0';
        }
        if (*p == '\0') continue;          /* no name */

        hs_copy_name(s->entries[n].name, p);
        s->entries[n].score = score;
        n++;
        if (n >= HS_MAX_ENTRIES) break;
    }

    s->count = n;
    fclose(f);
    return 1;
}

#endif /* HS_SCORES_H */