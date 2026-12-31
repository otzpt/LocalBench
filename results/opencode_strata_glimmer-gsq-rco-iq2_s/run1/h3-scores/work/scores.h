#ifndef SCORES_H
#define SCORES_H

/*
 * High-score table (top 10), header-only.
 *
 * Include this file in as many .c files as you like: all functions are
 * static inline, so every translation unit gets its own copy and there
 * are no duplicate-symbol / missing-link errors.
 *
 * Entries are kept highest-first. On a tie the older entry stays ahead
 * of the new one. Names may contain spaces; only the first 15
 * characters are kept.
 *
 * File format (one entry per line, written by hs_save):
 *     <score>\t<name>\n
 * The tab delimiter makes names with spaces unambiguous. hs_load
 * validates the file and never crashes on a missing or broken file:
 * on failure it returns 0 and leaves the table empty.
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HS_MAX_ENTRIES 10
#define HS_NAME_MAX 15

typedef struct {
    char name[HS_NAME_MAX + 1]; /* NUL-terminated, at most 15 chars */
    int score;
} HS_Entry;

typedef struct {
    HS_Entry entries[HS_MAX_ENTRIES];
    int count; /* 0..HS_MAX_ENTRIES */
} Scores;

/* Reset the table to empty. Safe to call on NULL (no-op). */
static inline void hs_init(Scores *s)
{
    int i;
    if (s == NULL) {
        return;
    }
    for (i = 0; i < HS_MAX_ENTRIES; i++) {
        s->entries[i].name[0] = '\0';
        s->entries[i].score = 0;
    }
    s->count = 0;
}

/* Number of entries in the table (0..10). Returns 0 for NULL. */
static inline int hs_count(const Scores *s)
{
    if (s == NULL) {
        return 0;
    }
    if (s->count < 0) {
        return 0;
    }
    if (s->count > HS_MAX_ENTRIES) {
        return HS_MAX_ENTRIES;
    }
    return s->count;
}

/* Name of entry i (0-based), or NULL if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count || i >= HS_MAX_ENTRIES) {
        return NULL;
    }
    return s->entries[i].name;
}

/* Score of entry i (0-based), or -1 if i is out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (s == NULL || i < 0 || i >= s->count || i >= HS_MAX_ENTRIES) {
        return -1;
    }
    return s->entries[i].score;
}

/*
 * Insert (name, score) in sorted order (highest first; on a tie the
 * older entry stays ahead). Returns the 1-based position (1..10)
 * if the entry made the top 10, or 0 if it did not (or on NULL).
 * Only the first 15 characters of name are kept. A NULL name is
 * treated as an empty name.
 */
static inline int hs_add(Scores *s, const char *name, int score)
{
    int pos;
    int i;
    size_t len;

    if (s == NULL) {
        return 0;
    }
    if (name == NULL) {
        name = "";
    }

    /* First slot whose score is strictly lower than the new score.
     * Entries with score >= new score (including ties) stay ahead. */
    pos = 0;
    while (pos < s->count && pos < HS_MAX_ENTRIES &&
           s->entries[pos].score >= score) {
        pos++;
    }
    if (pos >= HS_MAX_ENTRIES) {
        return 0; /* full and no slot freed: did not make the top 10 */
    }

    /* Shift entries at/after pos one slot down (dropping the last
     * one when the table is already full). */
    {
        int last = s->count < HS_MAX_ENTRIES ? s->count - 1 : HS_MAX_ENTRIES - 1;
        for (i = last; i >= pos; i--) {
            s->entries[i + 1] = s->entries[i];
        }
    }

    len = strlen(name);
    if (len > HS_NAME_MAX) {
        len = HS_NAME_MAX;
    }
    memcpy(s->entries[pos].name, name, len);
    s->entries[pos].name[len] = '\0';
    s->entries[pos].score = score;

    if (s->count < HS_MAX_ENTRIES) {
        s->count++;
    }
    return pos + 1; /* 1-based position */
}

/*
 * Save the table to filename. Returns 1 on success, 0 on failure
 * (NULL arguments, file cannot be opened, or a write error).
 */
static inline int hs_save(const Scores *s, const char *filename)
{
    FILE *f;
    int i;
    int n;
    int ok = 1;

    if (s == NULL || filename == NULL) {
        return 0;
    }
    n = s->count;
    if (n < 0) {
        n = 0;
    }
    if (n > HS_MAX_ENTRIES) {
        n = HS_MAX_ENTRIES;
    }

    f = fopen(filename, "w");
    if (f == NULL) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (fprintf(f, "%d\t%s\n", s->entries[i].score, s->entries[i].name) < 0) {
            ok = 0;
            break;
        }
    }
    if (fclose(f) != 0) {
        ok = 0;
    }
    return ok;
}

/*
 * Load the table from filename. Returns 1 on success, 0 on failure.
 * If the file does not exist (or is broken) the table is left empty
 * and 0 is returned; it never crashes on malformed content.
 * A file is valid only if every non-empty line is "<score>\t<name>",
 * there are at most 10 entries, and scores are non-increasing
 * (highest first). Names are truncated to 15 characters.
 */
static inline int hs_load(Scores *s, const char *filename)
{
    FILE *f;
    Scores tmp;
    char line[256];
    int loaded = 0;
    int ok = 1;

    if (s == NULL || filename == NULL) {
        return 0;
    }
    hs_init(&tmp);

    f = fopen(filename, "r");
    if (f == NULL) {
        hs_init(s); /* missing file: leave the table empty */
        return 0;
    }

    while (fgets(line, sizeof(line), f) != NULL) {
        char *tab;
        char *end;
        long value;
        size_t len;
        int score;

        /* Detect a line too long for the buffer (no newline reached). */
        if (strchr(line, '\n') == NULL && strlen(line) == sizeof(line) - 1) {
            ok = 0;
            break;
        }
        /* Strip trailing newline / CRLF. */
        len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (line[0] == '\0') {
            continue; /* skip blank lines */
        }

        tab = strchr(line, '\t');
        if (tab == NULL) {
            ok = 0;
            break;
        }
        *tab = '\0'; /* line is now the score, tab+1 is the name */

        errno = 0;
        end = NULL;
        value = strtol(line, &end, 10);
        if (end == NULL || end == line || *end != '\0' || errno == ERANGE ||
            value < INT_MIN || value > INT_MAX) {
            ok = 0;
            break;
        }
        score = (int)value;

        if (loaded >= HS_MAX_ENTRIES) {
            ok = 0;
            break;
        }
        if (loaded > 0 && score > tmp.entries[loaded - 1].score) {
            ok = 0; /* not highest-first: broken file */
            break;
        }

        len = strlen(tab + 1);
        if (len > HS_NAME_MAX) {
            len = HS_NAME_MAX;
        }
        memcpy(tmp.entries[loaded].name, tab + 1, len);
        tmp.entries[loaded].name[len] = '\0';
        tmp.entries[loaded].score = score;
        loaded++;
    }

    if (ferror(f)) {
        ok = 0;
    }
    if (fclose(f) != 0) {
        ok = 0;
    }

    if (!ok) {
        hs_init(s); /* broken file: leave the table empty */
        return 0;
    }
    tmp.count = loaded;
    *s = tmp;
    return 1;
}

#ifdef __cplusplus
}
#endif

#endif /* SCORES_H */
