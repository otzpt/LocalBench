/* scores.h -- fixed top-10 high score table, header only.
 *
 * Include this file in every .c file that needs it. Everything here is
 * `static inline` and all state lives in the Scores struct, so including it
 * in several translation units links cleanly (no duplicate symbols, no
 * globals, no malloc, no hidden shared state).
 *
 * If more than one .c file must share one table, keep the single Scores
 * variable in one .c file and declare it `extern Scores scores;` in the
 * others. Two .c files that each own their own Scores get two independent
 * tables -- that is intentional.
 *
 * Requires C99 or newer (static inline).
 *
 * Quick start:
 *
 *     #include "scores.h"
 *
 *     Scores s;
 *     hs_init(&s);
 *     hs_load(&s, "scores.dat");
 *     int pos = hs_add(&s, "Ada Lovelace", 120);
 *     hs_save(&s, "scores.dat");
 */

#ifndef SCORES_H
#define SCORES_H

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX_ENTRIES 10                  /* slots in the table */
#define HS_NAME_MAX    15                  /* characters kept from a name */
#define HS_LINE_MAX    128                 /* max bytes read per saved line */

typedef struct {
    char name[HS_MAX_ENTRIES][HS_NAME_MAX + 1];
    int  score[HS_MAX_ENTRIES];
    int  count;                            /* entries in use: 0..HS_MAX_ENTRIES */
} Scores;

/* Copy src into dst keeping at most HS_NAME_MAX characters, dropping control
 * characters (including \n and \r). That keeps a name from ever breaking the
 * text format used by hs_save/hs_load, and keeps UTF-8 names intact. */
static inline void hs_clean(char *dst, size_t dstsz, const char *src)
{
    size_t i = 0;

    if (dst == NULL || dstsz == 0)
        return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (; src[i] != '\0' && i < dstsz - 1; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c >= 0x20 && c != 0x7F)
            dst[i] = (char)c;
    }
    dst[i] = '\0';
}

/* Empty out the table. */
static inline void hs_init(Scores *s)
{
    if (s == NULL)
        return;
    memset(s, 0, sizeof *s);
}

/* Insert score under name, highest first. Ties keep the older entry ahead,
 * so a new score equal to an existing one goes behind it. Returns the new
 * position (1..HS_MAX_ENTRIES), or 0 when the score did not make the table.
 * A NULL name or NULL table also returns 0. */
static inline int hs_add(Scores *s, const char *name, int score)
{
    char clean[HS_NAME_MAX + 1];
    int i, pos;

    if (s == NULL || name == NULL)
        return 0;

    hs_clean(clean, sizeof clean, name);

    /* Table is full: only beat the last slot to get in (ties stay with the
     * older entry that already holds it). */
    if (s->count >= HS_MAX_ENTRIES && score <= s->score[HS_MAX_ENTRIES - 1])
        return 0;

    pos = (s->count < HS_MAX_ENTRIES) ? s->count : HS_MAX_ENTRIES - 1;

    /* Shift everything strictly lower down one slot; stop at the first score
     * that is equal or higher so older entries stay ahead on a tie. */
    for (i = pos; i > 0 && s->score[i - 1] < score; i--) {
        s->score[i] = s->score[i - 1];
        memcpy(s->name[i], s->name[i - 1], HS_NAME_MAX + 1);
    }

    memcpy(s->name[i], clean, HS_NAME_MAX + 1);
    s->score[i] = score;

    if (s->count < HS_MAX_ENTRIES)
        s->count++;

    return i + 1;
}

/* Number of entries currently in the table (0..HS_MAX_ENTRIES). */
static inline int hs_count(const Scores *s)
{
    return (s == NULL) ? 0 : s->count;
}

/* Name at position i (0 based, 0 = best). Returns "" when i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    static const char blank[1] = "";

    if (s == NULL || i < 0 || i >= s->count)
        return blank;
    return s->name[i];
}

/* Score at position i (0 based). Returns 0 when i is out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count)
        return 0;
    return s->score[i];
}

/* Write the table to file as text, one "score name" per line, best first.
 * Returns 1 on success, 0 if the file could not be written. Existing content
 * is replaced; if the write fails part way through the file may be truncated,
 * so keep a backup if that matters. */
static inline int hs_save(const Scores *s, const char *file)
{
    FILE *f;
    int i;

    if (s == NULL || file == NULL)
        return 0;

    f = fopen(file, "w");
    if (f == NULL)
        return 0;

    if (fputs("scores-v1\n", f) == EOF) {
        fclose(f);
        return 0;
    }
    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%d %s\n", s->score[i], s->name[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0)
        return 0;
    return 1;
}

/* Read one line from f, dropping the trailing '\n' and any bytes past cap-1.
 * Returns 1 when a line was read (EOF counts if it had content), 0 at end.
 * Overlong lines are consumed and truncated instead of overflowing. */
static inline int hs_getline(FILE *f, char *buf, size_t cap)
{
    size_t n = 0;
    int c;

    if (buf == NULL || cap == 0)
        return 0;

    while ((c = fgetc(f)) != EOF) {
        if (c == '\n')
            break;
        if (n + 1 < cap)
            buf[n++] = (char)c;
    }
    buf[n] = '\0';
    return (c != EOF) || n > 0;
}

/* Fill the table from file. The table is emptied first, so when the file is
 * missing or unreadable it is left empty (and 0 is returned). Otherwise 1 is
 * returned once the file has been opened and read -- even if it turns out to
 * be empty, or full of junk, since junk lines are skipped one by one and can
 * never crash the game. Scores outside int range are clamped, and more than
 * HS_MAX_ENTRIES lines are simply cut off at the top 10. */
static inline int hs_load(Scores *s, const char *file)
{
    FILE *f;
    char line[HS_LINE_MAX];

    if (s == NULL || file == NULL)
        return 0;

    hs_init(s);

    f = fopen(file, "rb");
    if (f == NULL)
        return 0;

    while (hs_getline(f, line, sizeof line)) {
        char *p = line, *end;
        long v;

        while (*p == ' ' || *p == '\t')
            p++;
        /* strtol handles the sign itself, so only check for a digit after it */
        {
            char *q = (*p == '-') ? p + 1 : p;
            if (!isdigit((unsigned char)*q))
                continue;                   /* blank line, header, or junk */
        }

        v = strtol(p, &end, 10);
        if (v > INT_MAX)
            v = INT_MAX;
        else if (v < INT_MIN)
            v = INT_MIN;

        while (*end == ' ' || *end == '\t')
            end++;
        hs_add(s, end, (int)v);
    }

    fclose(f);
    return 1;
}

#endif /* SCORES_H */