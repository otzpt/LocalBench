/* scores.h -- top-10 high score table, header-only.
 *
 * Include it in as many .c files as you want. Everything is static
 * inline, so each translation unit gets its own private copy and
 * nothing collides at link time. Needs C99 or newer.
 *
 *   Scores s;
 *   hs_init(&s);
 *   hs_load(&s, "scores.dat");                 // 0 if missing or broken
 *   int pos = hs_add(&s, "player name", 120);  // 1..10, or 0 if it did
 *                                              // not make the top 10
 *   hs_save(&s, "scores.dat");                 // 1 or 0
 *
 * Order: highest score first. On equal scores the older entry stays
 * ahead. Names may contain spaces; only the first 15 characters are
 * kept. File format is one "score name" entry per line.
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <string.h>

#define HS_MAX      10
#define HS_NAME_LEN 15

typedef struct {
    int  count;                            /* 0..HS_MAX entries filled */
    int  scores[HS_MAX];
    char names[HS_MAX][HS_NAME_LEN + 1];
} Scores;

/* Reset the table to empty. */
static inline void hs_init(Scores *s) {
    if (s) memset(s, 0, sizeof *s);
}

/* Number of entries currently in the table (0..HS_MAX). */
static inline int hs_count(const Scores *s) {
    return s ? s->count : 0;
}

/* Name at index i (0-based). Returns "" if i is out of range, never NULL. */
static inline const char *hs_name(const Scores *s, int i) {
    if (!s || i < 0 || i >= s->count) return "";
    return s->names[i];
}

/* Score at index i (0-based). Returns 0 if i is out of range, so check
 * hs_count() first when it matters. */
static inline int hs_score(const Scores *s, int i) {
    if (!s || i < 0 || i >= s->count) return 0;
    return s->scores[i];
}

/* Copy at most HS_NAME_LEN characters. Newlines and carriage returns
 * become spaces, so a saved file always reloads cleanly. */
static inline void hs_copy_name(char *dst, const char *src) {
    int i = 0;
    if (!src) src = "";
    for (; i < HS_NAME_LEN && src[i]; i++) {
        char c = src[i];
        if (c == '\n' || c == '\r') c = ' ';
        dst[i] = c;
    }
    dst[i] = 0;
}

/* Insert score under name, keeping the table sorted. Returns the new
 * position, 1 (best) to 10, or 0 if it did not make the top 10 and the
 * table is left untouched. On equal scores the older entry stays ahead. */
static inline int hs_add(Scores *s, const char *name, int score) {
    if (!s) return 0;
    int pos = s->count;
    for (int i = 0; i < s->count; i++) {
        if (s->scores[i] < score) { pos = i; break; }
    }
    if (pos >= HS_MAX) return 0;           /* would land past 10th place */
    if (s->count < HS_MAX) s->count++;
    for (int i = s->count - 1; i > pos; i--) {
        s->scores[i] = s->scores[i - 1];
        memmove(s->names[i], s->names[i - 1], HS_NAME_LEN + 1);
    }
    s->scores[pos] = score;
    hs_copy_name(s->names[pos], name);
    return pos + 1;
}

/* Parse one "score name" line. Returns 1 on success, 0 if the line is
 * broken. Blank lines are skipped by the caller before this runs. */
static inline int hs_parse_line(const char *line, int *score, char *name) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == 0) return 0;
    int neg = 0;
    if (*p == '-') { neg = 1; p++; }
    if (*p < '0' || *p > '9') return 0;
    long v = 0;
    while (*p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        if (v > 2147483647L) return 0;     /* overflow: treat as broken */
        p++;
    }
    *score = neg ? (int)-v : (int)v;
    if (*p == ' ' || *p == '\t') p++;      /* one separator, then the name */
    int i = 0;
    for (; i < HS_NAME_LEN && *p; i++) name[i] = *p++;
    name[i] = 0;                           /* extra characters are dropped */
    return 1;
}

/* Write the table to path, one "score name" entry per line.
 * Returns 1 on success, 0 on failure. */
static inline int hs_save(const Scores *s, const char *path) {
    if (!s || !path) return 0;
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    for (int i = 0; i < s->count; i++) {
        if (fprintf(f, "%d %s\n", s->scores[i], s->names[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (fclose(f) != 0) return 0;
    return 1;
}

/* Load the table from path. Missing file: table is left untouched,
 * returns 0. Broken file: nothing is committed, returns 0, the game
 * keeps running. More than 10 valid entries: the top 10 are kept.
 * Entries are re-sorted on load, so the table is valid even if the
 * file order is wrong. */
static inline int hs_load(Scores *s, const char *path) {
    if (!s || !path) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    Scores tmp;
    tmp.count = 0;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        size_t len = strlen(line);
        if (len && line[len - 1] == '\n') {
            line[--len] = 0;
        } else if (len == sizeof line - 1) {
            fclose(f);
            return 0;                      /* line longer than buffer: broken */
        }
        if (len && line[len - 1] == '\r') line[--len] = 0;  /* CRLF file */
        const char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == 0) continue;             /* blank line, skip */
        int score;
        char name[HS_NAME_LEN + 1];
        if (!hs_parse_line(line, &score, name)) {
            fclose(f);
            return 0;
        }
        hs_add(&tmp, name, score);         /* extra entries past 10 are dropped */
    }
    if (ferror(f)) {
        fclose(f);
        return 0;
    }
    fclose(f);
    *s = tmp;
    return 1;
}

#endif /* SCORES_H */