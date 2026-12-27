/* ===========================================================================
scores.h -- top 10 high score table, saved to a file.

Header only. Every function is static inline, so this file can be included from
any number of .c files: each translation unit gets its own private copy and
there are no duplicate-symbol link errors.

    #include "scores.h"

    Scores s;
    hs_init(&s);                      -- start with an empty table
    hs_load(&s, "scores.dat");        -- 1 = file read, 0 = missing
    rank = hs_add(&s, "Ada Lovelace", 1200);
    hs_save(&s, "scores.dat");        -- 1 = written, 0 = failed

Scores are 'long', so print them with %ld.

File format -- plain text, one entry per line, highest first:

    # lines starting with '#' are ignored, blank lines are ignored
    1200 Ada Lovelace

Names may contain spaces; only the first 15 characters are kept and control
characters are turned into spaces, so a name can never break the layout.
=============================================================================== */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>   /* FILE, fopen, fprintf */
#include <stdlib.h>  /* strtol */
#include <string.h>  /* memset, memcpy, strlen */

#define HS_SLOTS   10          /* how many entries the table holds */
#define HS_NAME    15          /* characters kept from each name */

typedef struct {
    char name[HS_SLOTS][HS_NAME + 1];
    long score[HS_SLOTS];
    int  count;                /* entries in use, 0..HS_SLOTS */
} Scores;

/* Copy up to HS_NAME characters, NUL terminated. Control characters (newline,
 * tab, ...) become spaces so a stored name always stays on one line. */
static inline void hs_copy_name(char *dst, const char *src)
{
    int i = 0;

    if (dst == NULL)
        return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (; i < HS_NAME; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '\0')
            break;
        dst[i] = (c < 0x20 || c == 0x7F) ? ' ' : (char)c;
    }
    dst[i] = '\0';
}

/* Insert one entry, highest score first. On a tie the older entry keeps its
 * place, so a new score equal to the lowest one of a full table is rejected.
 * Returns the 1-based rank (1..HS_SLOTS), or 0 when the entry was not stored. */
static inline int hs_add(Scores *s, const char *name, long score)
{
    int i, k, top;

    if (s == NULL || name == NULL)
        return 0;

    for (i = 0; i < s->count && s->score[i] >= score; i++)
        ;                       /* skip everything at least as high, ties too */

    if (i >= HS_SLOTS)
        return 0;               /* table full and this score does not beat the last */

    /* move everything from slot i down by one; on a full table the last entry
     * is the one that falls off, so never write past HS_SLOTS - 1 */
    top = s->count;
    if (top > HS_SLOTS - 1)
        top = HS_SLOTS - 1;
    for (k = top; k > i; k--) {
        s->score[k] = s->score[k - 1];
        memcpy(s->name[k], s->name[k - 1], HS_NAME + 1);
    }

    if (s->count < HS_SLOTS)
        s->count++;             /* there was room: the table grows by one */

    hs_copy_name(s->name[i], name);
    s->score[i] = score;
    return i + 1;
}

/* Reset the table to empty. Also usable as hs_init(&s) right after declaring s. */
static inline void hs_init(Scores *s)
{
    if (s == NULL)
        return;
    memset(s, 0, sizeof *s);
}

/* Number of entries currently stored (0..HS_SLOTS). */
static inline int hs_count(const Scores *s)
{
    if (s == NULL || s->count <= 0)
        return 0;
    return s->count;
}

/* Name at index i (0-based). Returns "" when i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    static const char blank[] = "";

    if (s == NULL || i < 0 || i >= s->count)
        return blank;
    return s->name[i];
}

/* Score at index i (0-based). Returns 0 when i is out of range. */
static inline long hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count)
        return 0;
    return s->score[i];
}

/* Write the table to path. 1 on success, 0 on failure (bad path, disk full...). */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *f;
    int i;

    if (s == NULL || path == NULL)
        return 0;

    f = fopen(path, "w");
    if (f == NULL)
        return 0;

    if (fputs("# high scores v1\n", f) < 0) {
        fclose(f);
        return 0;
    }
    for (i = 0; i < s->count; i++) {
        if (fprintf(f, "%ld %s\n", s->score[i], s->name[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fflush(f) != 0 || fclose(f) != 0)
        return 0;
    return 1;
}

/* Read the table from path. 1 when the file was read, 0 when it could not be
 * opened or read -- in that case the table is left exactly as it was, so a
 * missing file simply leaves it empty (after hs_init). A file with garbage,
 * truncated lines or bad numbers is skipped line by line, never a crash. */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[256];

    if (s == NULL || path == NULL)
        return 0;

    f = fopen(path, "r");
    if (f == NULL)
        return 0;               /* no file: nothing to load, table untouched */

    hs_init(s);
    while (fgets(line, sizeof line, f) != NULL) {
        char *end;
        char *name;
        long score;

        if (line[0] == '\0' || line[0] == '\n' || line[0] == '\r' || line[0] == '#')
            continue;

        score = strtol(line, &end, 10);
        if (end == line)
            continue;           /* does not start with a number: broken line */
        while (*end == ' ' || *end == '\t')
            end++;
        if (*end == '\0')
            continue;           /* a score without a name */

        name = end;
        while (strlen(name) > 0 &&
               (name[strlen(name) - 1] == '\n' || name[strlen(name) - 1] == '\r'))
            name[strlen(name) - 1] = '\0';
        if (name[0] == '\0')
            continue;

        (void)hs_add(s, name, score);   /* 0 just means: did not make the top 10 */
    }

    fclose(f);
    return 1;
}

#endif /* SCORES_H */