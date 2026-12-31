/*
 * scores.h -- header-only top-10 high score table.
 *
 * Usage:
 *     #include "scores.h"
 *
 *     Scores s;
 *     hs_init(&s);
 *     hs_add(&s, "some name", 120);   // -> position 1..10, or 0 if not top 10
 *     hs_save(&s, "scores.dat");
 *     hs_load(&s, "scores.dat");
 *
 * All functions are static, so including this header in more than one .c
 * file is safe (each translation unit gets its own private copy).
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HS_MAX_ENTRIES 10
#define HS_NAME_LEN    15   /* max characters kept from a name */

typedef struct {
    char names[HS_MAX_ENTRIES][HS_NAME_LEN + 1];
    int  scores[HS_MAX_ENTRIES];
    int  count;             /* number of valid entries, 0..10 */
} Scores;

/* ---------------------------------------------------------------- */
/* Reset the table (empty).                                          */
static inline void hs_init(Scores *s)
{
    memset(s, 0, sizeof *s);
}

/* ---------------------------------------------------------------- */
/* Copy at most HS_NAME_LEN characters of `name` into `dst` (always
 * NUL-terminated).                                                   */
static inline void hs_copy_name(char *dst, const char *name)
{
    int i = 0;
    if (!name) name = "";
    while (i < HS_NAME_LEN && name[i] != '\0') {
        dst[i] = name[i];
        i++;
    }
    dst[i] = '\0';
}

/* ---------------------------------------------------------------- */
/* Insert a score. Table stays sorted, highest first; on a tie the
 * older entry keeps the higher position.
 * Returns the new position (1..10), or 0 if it did not make the top 10
 * (in that case the table is left unchanged).                          */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int i;

    /* Table full? Only a score strictly higher than the current lowest
     * can enter (ties keep the older entry ahead, so a tie with the
     * lowest would land in position 11 -> reject). */
    if (s->count >= HS_MAX_ENTRIES && score <= s->scores[HS_MAX_ENTRIES - 1])
        return 0;

    /* Find insertion point: first slot whose score is strictly lower,
     * so equal scores keep the older entry in front (stable). */
    for (i = 0; i < s->count; i++) {
        if (s->scores[i] < score)
            break;
    }

    /* Shift existing entries from i downwards one slot. */
    for (int j = s->count - 1; j > i; j--) {
        memcpy(s->names[j], s->names[j - 1], HS_NAME_LEN + 1);
        s->scores[j] = s->scores[j - 1];
    }

    hs_copy_name(s->names[i], name);
    s->scores[i] = score;

    if (s->count < HS_MAX_ENTRIES)
        s->count++;

    return i + 1;   /* position 1..10 */
}

/* ---------------------------------------------------------------- */
static inline int hs_count(const Scores *s)
{
    return s->count;
}

/* ---------------------------------------------------------------- */
/* Name of entry i (0-based). Returns "" for out-of-range i. */
static inline const char *hs_name(const Scores *s, int i)
{
    static const char *empty = "";
    if (i < 0 || i >= s->count)
        return empty;
    return s->names[i];
}

/* ---------------------------------------------------------------- */
/* Score of entry i (0-based). Returns 0 for out-of-range i. */
static inline int hs_score(const Scores *s, int i)
{
    if (i < 0 || i >= s->count)
        return 0;
    return s->scores[i];
}

/* ---------------------------------------------------------------- */
/* Save the table as text: one "name<tab>score" line per entry.
 * Returns 1 on success, 0 on failure. */
static inline int hs_save(const Scores *s, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return 0;

    for (int i = 0; i < s->count; i++) {
        if (fprintf(f, "%s\t%d\n", s->names[i], s->scores[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0)
        return 0;
    return 1;
}

/* ---------------------------------------------------------------- */
/* Load the table from a file written by hs_save.
 * Missing file -> table is emptied, returns 0.
 * Broken/garbage lines are skipped, never crashes.
 * Returns 1 if the file was opened and at least one valid entry parsed,
 * 0 otherwise (table is emptied in every failure case).                */
static inline int hs_load(Scores *s, const char *path)
{
    FILE *f;
    char line[512];
    int loaded = 0;

    hs_init(s);

    f = fopen(path, "r");
    if (!f)
        return 0;

    while (loaded < HS_MAX_ENTRIES && fgets(line, (int)sizeof line, f)) {
        /* Drop a long line's remainder so we don't parse its pieces. */
        if (strchr(line, '\n') == NULL) {
            int c;
            while ((c = fgetc(f)) != EOF && c != '\n')
                ;
        }

        /* Strip trailing newline / CR. */
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0')
            continue;

        /* Format: name<tab>score. Name may contain spaces, not tabs
         * (tabs in names were already replaced on save? we use last tab
         * to split, so trailing tabs inside names are impossible). */
        char *tab = strrchr(line, '\t');
        if (!tab)
            continue;                       /* broken line, skip */

        *tab = '\0';
        char *score_txt = tab + 1;
        if (*score_txt == '\0')
            continue;

        /* Score must be a plain (optionally negative) integer. */
        char *end;
        long v = strtol(score_txt, &end, 10);
        if (end == score_txt || *end != '\0' || v < 0 || v > 2147483647L)
            continue;                        /* broken line, skip */

        char clean[HS_NAME_LEN + 1];
        hs_copy_name(clean, line);            /* truncates to 15 chars */
        /* Replace stray control chars in names with spaces. */
        for (int i = 0; clean[i]; i++)
            if ((unsigned char)clean[i] < 0x20)
                clean[i] = ' ';

        memcpy(s->names[loaded], clean, HS_NAME_LEN + 1);
        s->scores[loaded] = (int)v;
        loaded++;
    }

    fclose(f);

    /* Restore sort order (file should already be sorted; be safe).
     * Stable insertion sort: equal scores keep file order (older first). */
    for (int i = 1; i < loaded; i++) {
        char save_name[HS_NAME_LEN + 1];
        int  save_score = s->scores[i];
        memcpy(save_name, s->names[i], HS_NAME_LEN + 1);

        int j = i;
        while (j > 0 && s->scores[j - 1] < save_score) {
            s->scores[j] = s->scores[j - 1];
            memcpy(s->names[j], s->names[j - 1], HS_NAME_LEN + 1);
            j--;
        }
        s->scores[j] = save_score;
        memcpy(s->names[j], save_name, HS_NAME_LEN + 1);
    }

    s->count = loaded;
    return loaded > 0;
}

#ifdef __cplusplus
}
#endif

#endif /* SCORES_H */
