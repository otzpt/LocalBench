/*
 * scores.h -- top-10 high score table, header-only.
 *
 * Include this header in every .c file that uses it. Everything here has
 * internal linkage and there are no globals, so including it in more than
 * one translation unit is safe (no duplicate-symbol problems at link time).
 *
 * Quick start:
 *
 *   #include "scores.h"
 *
 *   Scores scores;
 *   hs_init(&scores);
 *   hs_load(&scores, "scores.dat");               // 1 ok, 0 no file/read error
 *
 *   int pos = hs_add(&scores, "Some Name", 120);  // 1..10, or 0 if it missed
 *
 *   for (int i = 0; i < hs_count(&scores); i++)
 *       printf("%d. %s %lld\n", i + 1, hs_name(&scores, i), hs_score(&scores, i));
 *
 *   hs_save(&scores, "scores.dat");                // 1 ok, 0 failed
 *
 * Rules:
 *   - The table holds at most HS_MAX (10) entries, highest score first.
 *   - On a tie, the older entry stays ahead of the new one.
 *   - Names are truncated to HS_NAME_MAX (15) bytes. Names may contain
 *     spaces; control characters (tab, newline, ...) are replaced with
 *     spaces so they cannot break the save file format.
 *   - Save format: one "name<TAB>score" line per entry, in table order.
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX 10         /* entries kept in the table */
#define HS_NAME_MAX 15    /* max name length, in bytes */

typedef struct {
    char name[HS_NAME_MAX + 1];
    long long score;
} HsEntry;

typedef struct {
    HsEntry e[HS_MAX];
    int count;            /* current number of entries, 0..HS_MAX */
} Scores;

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s)
        memset(s, 0, sizeof *s);
}

/* Copy at most HS_NAME_MAX bytes of src into dst, NUL-terminated.
 * Control characters become spaces so names can't corrupt the save file. */
static inline void hs_set_name(char dst[HS_NAME_MAX + 1], const char *src)
{
    size_t i = 0;
    if (src) {
        for (; i < HS_NAME_MAX && src[i] != '\0'; i++) {
            unsigned char c = (unsigned char)src[i];
            dst[i] = (c < 0x20u || c == 0x7Fu) ? ' ' : (char)c;
        }
    }
    dst[i] = '\0';
}

/*
 * Insert a score, highest first; on a tie the older entry stays ahead.
 * Returns the 1-based position (1..HS_MAX) if the entry made the top
 * HS_MAX, or 0 if it did not (table was full and everything in it was
 * >= score). Names may contain spaces; only the first HS_NAME_MAX bytes
 * are kept.
 */
static inline int hs_add(Scores *s, const char *name, long long score)
{
    int n, pos, last, i;

    if (!s)
        return 0;
    n = s->count;
    for (pos = 0; pos < n && s->e[pos].score >= score; pos++)
        ;
    if (pos >= HS_MAX)
        return 0;

    /* Shift lower entries down one slot; when full, the last one falls off. */
    last = (n < HS_MAX) ? n - 1 : HS_MAX - 2;
    for (i = last; i >= pos; i--)
        s->e[i + 1] = s->e[i];

    hs_set_name(s->e[pos].name, name);
    s->e[pos].score = score;
    if (n < HS_MAX)
        s->count = n + 1;
    return pos + 1;
}

/* Number of entries currently in the table (0..HS_MAX). */
static inline int hs_count(const Scores *s)
{
    return s ? s->count : 0;
}

/* True when i is a valid 0-based entry index. The HS_MAX comparison is
 * compile-time provable, which keeps -Warray-bounds quiet for callers
 * that pass a constant out-of-range index. */
static inline int hs_valid(const Scores *s, int i)
{
    return s != NULL && i >= 0
        && (unsigned)i < (unsigned)HS_MAX
        && (unsigned)i < (unsigned)s->count;
}

/* Name of entry i (0-based). Returns "" for an out-of-range index. */
static inline const char *hs_name(const Scores *s, int i)
{
    return hs_valid(s, i) ? s->e[i].name : "";
}

/* Score of entry i (0-based). Returns 0 for an out-of-range index. */
static inline long long hs_score(const Scores *s, int i)
{
    return hs_valid(s, i) ? s->e[i].score : 0;
}

/*
 * Write the table to path as "name<TAB>score" lines, table order.
 * Returns 1 on success, 0 on failure (bad path, disk full, ...).
 */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *f;
    int n, i, ok;

    if (!s || !path)
        return 0;
    f = fopen(path, "w");
    if (!f)
        return 0;
    n = s->count;
    if (n > HS_MAX)
        n = HS_MAX;
    for (i = 0; i < n; i++)
        fprintf(f, "%s\t%lld\n", s->e[i].name, s->e[i].score);
    ok = (ferror(f) == 0);
    if (fclose(f) != 0)
        ok = 0;
    return ok;
}

/*
 * Read the table from path. Returns 1 if the file was opened and read,
 * 0 otherwise (missing file, unreadable). The table is cleared first,
 * so a failed load leaves it empty. Lines that are not "name<TAB>score"
 * are skipped, so a broken file cannot crash the game. At most HS_MAX
 * entries are kept, highest score first, ties resolved oldest-first.
 */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[512];
    char *tab, *end;
    long long sc;
    int ok;

    if (!s)
        return 0;
    s->count = 0;                       /* failed load => empty table */
    if (!path)
        return 0;
    f = fopen(path, "r");
    if (!f)
        return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        if (s->count >= HS_MAX)
            break;
        tab = strchr(line, '\t');
        if (!tab)
            continue;                     /* garbage line, skip */
        *tab = '\0';
        sc = strtoll(tab + 1, &end, 10);
        if (end == tab + 1)
            continue;                      /* no number, skip */
        hs_add(s, line, sc);
    }
    ok = (ferror(f) == 0);
    fclose(f);
    return ok;
}

#endif /* SCORES_H */