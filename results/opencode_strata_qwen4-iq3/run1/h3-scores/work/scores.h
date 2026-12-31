/*
 * scores.h -- tiny persistent top-10 high score table.
 *
 * Header-only: #include "scores.h" in every .c file that needs it.
 * All functions are static inline, so including it in several .c files
 * causes no duplicate-symbol problems (C99 or later).
 *
 * Example:
 *
 *     Scores s;
 *     hs_init(&s);
 *     hs_load(&s, "scores.dat");            // ignore file if missing
 *     int pos = hs_add(&s, "Alice", 1200);  // 1..10, or 0 if not top 10
 *     hs_save(&s, "scores.dat");            // 1 = ok, 0 = failed
 *     for (int i = 0; i < hs_count(&s); i++)
 *         printf("%2d. %-15s %ld\n", i + 1, hs_name(&s, i), hs_score(&s, i));
 */

#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HS_MAX_SCORES 10          /* table capacity                        */
#define HS_NAME_MAX   15          /* names are truncated to this many chars */

typedef struct {
    char names[HS_MAX_SCORES][HS_NAME_MAX + 1];
    long scores[HS_MAX_SCORES];
    int  count;                   /* entries stored, 0 .. HS_MAX_SCORES    */
} Scores;

#define HS_FILE_TAG "HIGHSCORES v1"   /* first line of the save file */

/* ---------------------------------------------------------------------- */
/* internals                                                               */
/* ---------------------------------------------------------------------- */

/* Copy at most HS_NAME_MAX chars into dst. Newlines/tabs become spaces so a
 * name can never break the one-entry-per-line save file. NULL -> "". */
static inline void hs_copy_name(char dst[HS_NAME_MAX + 1], const char *src)
{
    int i = 0;
    if (src != NULL) {
        for (; i < HS_NAME_MAX && src[i] != '\0'; i++) {
            char c = src[i];
            if (c == '\n' || c == '\r' || c == '\t') c = ' ';
            dst[i] = c;
        }
    }
    dst[i] = '\0';
}

/* Insert score/name keeping the list sorted, highest first. On equal scores
 * the older entry stays ahead (the new one goes behind all equal ones).
 * Returns the 1-based position, or 0 if the score did not make the table. */
static inline int hs_insert(Scores *s, const char *name, long score)
{
    if (s == NULL) return 0;

    int pos = -1;
    int limit = (s->count < HS_MAX_SCORES) ? s->count : HS_MAX_SCORES;

    for (int i = 0; i < limit; i++) {
        if (s->scores[i] < score) { pos = i; break; }
    }
    if (pos < 0) {
        if (s->count >= HS_MAX_SCORES) return 0;  /* full and too low */
        pos = s->count;                           /* room left: goes last */
    }
    if (s->count < HS_MAX_SCORES) s->count++;

    for (int i = s->count - 1; i > pos; i--) {    /* shift down */
        s->scores[i] = s->scores[i - 1];
        hs_copy_name(s->names[i], s->names[i - 1]);
    }
    s->scores[pos] = score;
    hs_copy_name(s->names[pos], name);
    return pos + 1;
}

/* ---------------------------------------------------------------------- */
/* public API                                                              */
/* ---------------------------------------------------------------------- */

/* Reset the table to empty. Call once before using a Scores. */
static inline void hs_init(Scores *s)
{
    if (s == NULL) return;
    s->count = 0;
    memset(s->names, 0, sizeof s->names);
    memset(s->scores, 0, sizeof s->scores);
}

/* Add a score. Name may contain spaces; only the first HS_NAME_MAX (15)
 * characters are kept. Returns the position 1..10, or 0 if it did not
 * make the top 10. */
static inline int hs_add(Scores *s, const char *name, long score)
{
    char clean[HS_NAME_MAX + 1];
    hs_copy_name(clean, name);
    return hs_insert(s, clean, score);
}

/* Number of entries currently stored (0..10). */
static inline int hs_count(const Scores *s)
{
    return (s != NULL && s->count > 0) ? s->count : 0;
}

/* Name at index i (0-based). Returns "" if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return "";
    return s->names[i];
}

/* Score at index i (0-based). Returns 0 if i is out of range. */
static inline long hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count) return 0;
    return s->scores[i];
}

/* Write the table to path. Returns 1 on success, 0 on failure. */
static inline int hs_save(const Scores *s, const char *path)
{
    if (s == NULL || path == NULL) return 0;

    FILE *f = fopen(path, "w");
    if (f == NULL) return 0;

    int ok = 1;
    if (fprintf(f, HS_FILE_TAG "\n") < 0) ok = 0;

    int n = (s->count < HS_MAX_SCORES) ? s->count : HS_MAX_SCORES;
    for (int i = 0; ok && i < n; i++) {
        if (fprintf(f, "%s %ld\n", s->names[i], s->scores[i]) < 0) ok = 0;
    }
    if (fclose(f) != 0) ok = 0;

    return ok ? 1 : 0;
}

/* Read the table from path, replacing whatever is currently stored.
 * Returns 1 on success, 0 on failure.
 *  - missing/unreadable file  -> 0, table stays empty
 *  - broken file              -> 0, entries parsed before the broken part
 *                                are kept (it can never crash the game)
 * The file is written by hs_save, so its exact format is:
 *     HIGHSCORES v1
 *     <name> <score>          (one per line, name may contain spaces)
 */
static inline int hs_load(Scores *s, const char *path)
{
    if (s == NULL || path == NULL) return 0;

    s->count = 0;                     /* load replaces the table */
    FILE *f = fopen(path, "r");
    if (f == NULL) return 0;          /* file missing: table stays empty */

    char line[64];
    int complete = 1;

    /* first line must be the file tag */
    if (fgets(line, sizeof line, f) == NULL) {
        complete = 0;                 /* empty file */
    } else {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (strcmp(line, HS_FILE_TAG) != 0) complete = 0;
    }

    while (complete) {
        if (s->count >= HS_MAX_SCORES) break;       /* top 10 done */
        if (fgets(line, sizeof line, f) == NULL) break;  /* EOF */

        size_t len = strlen(line);
        if (len == sizeof line - 1) { complete = 0; break; }  /* line too long */
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0) continue;                     /* skip blank lines */

        /* score is the part after the last space; the rest is the name,
         * which may legally contain spaces */
        char *sp = strrchr(line, ' ');
        if (sp == NULL) { complete = 0; break; }    /* no score on the line */
        *sp = '\0';

        char *end;
        long value = strtol(sp + 1, &end, 10);
        if (end == sp + 1 || *end != '\0') { complete = 0; break; }  /* bad score */

        hs_insert(s, line, value);   /* keeps sort order + tie rule */
    }

    fclose(f);
    return complete;
}

#endif /* SCORES_H */
