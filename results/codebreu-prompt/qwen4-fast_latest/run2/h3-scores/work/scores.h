/* scores.h - top-10 high score table, header-only.
 *
 * Include this file in every .c that uses it. Everything is static inline,
 * so multiple translation units can include it without duplicate symbols.
 * Requires C99 or later.
 *
 *   Scores s;
 *   hs_init(&s);                      // start empty
 *   int pos = hs_add(&s, "bob smith", 120);  // 1..10, or 0 if it missed the top 10
 *   hs_save(&s, "scores.dat");         // 1 on success, 0 on failure
 *   hs_load(&s, "scores.dat");         // 1 if loaded, 0 if missing/broken (table left empty)
 *
 * Table is kept sorted highest first. On equal scores the older entry
 * stays ahead of the newer one. Names may contain spaces and are
 * truncated to HS_NAMELEN (15) characters.
 */
#ifndef SCORES_H
#define SCORES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define HS_MAX     10  /* number of slots */
#define HS_NAMELEN 15  /* characters kept per name (buffer is HS_NAMELEN + 1) */

typedef struct {
    char name[HS_MAX][HS_NAMELEN + 1];
    int  score[HS_MAX];
    int  count;
} Scores;

/* Reset the table to empty. */
static inline void hs_init(Scores *s)
{
    if (s)
        memset(s, 0, sizeof *s);
}

/* Insert (name, score), keeping the table sorted highest first.
 * On a tie the older entry stays ahead of the newer one.
 * Names are truncated to HS_NAMELEN characters.
 * Returns the 1-based position (1..HS_MAX), or 0 if the entry did
 * not make the top HS_MAX. */
static inline int hs_add(Scores *s, const char *name, int score)
{
    if (!s || !name)
        return 0;

    size_t len = strlen(name);
    if (len > HS_NAMELEN)
        len = HS_NAMELEN;

    /* first slot whose score is strictly lower than the new one,
       so entries with the same score stay ahead of the newcomer */
    int pos = 0;
    while (pos < s->count && s->score[pos] >= score)
        pos++;

    if (pos >= s->count && s->count >= HS_MAX)
        return 0; /* table full and the entry belongs below the last slot */

    if (s->count < HS_MAX)
        s->count++;
    for (int i = s->count - 1; i > pos; i--) {
        s->score[i] = s->score[i - 1];
        memcpy(s->name[i], s->name[i - 1], HS_NAMELEN + 1);
    }

    memcpy(s->name[pos], name, len);
    s->name[pos][len] = '\0';
    s->score[pos] = score;
    return pos + 1;
}

/* Number of entries currently in the table (0..HS_MAX). */
static inline int hs_count(const Scores *s)
{
    return s ? s->count : 0;
}

/* Name of entry i (0-based). Returns "" if i is out of range. */
static inline const char *hs_name(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count)
        return "";
    return s->name[i];
}

/* Score of entry i (0-based). Returns 0 if i is out of range. */
static inline int hs_score(const Scores *s, int i)
{
    if (!s || i < 0 || i >= s->count)
        return 0;
    return s->score[i];
}

/* Write the table to path as: first line = entry count,
 * then one "name score" line per entry. Returns 1 on success, 0 on failure. */
static inline int hs_save(const Scores *s, const char *path)
{
    if (!s || !path)
        return 0;

    FILE *f = fopen(path, "wb");
    if (!f)
        return 0;

    if (fprintf(f, "%d\n", s->count) < 0) {
        fclose(f);
        return 0;
    }
    for (int i = 0; i < s->count; i++) {
        if (fprintf(f, "%s %d\n", s->name[i], s->score[i]) < 0) {
            fclose(f);
            return 0;
        }
    }
    if (ferror(f)) {
        fclose(f);
        return 0;
    }
    return fclose(f) == 0 ? 1 : 0;
}

/* Parse one "name score" line. Names may contain spaces: everything
 * before the last whitespace-separated token is the name, the final
 * token is the score. Returns 1 on success, 0 if the line is malformed. */
static inline int hs_parse_entry(char *line, char out[HS_NAMELEN + 1], int *score)
{
    size_t len = strlen(line);
    while (len && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        line[--len] = '\0';

    /* last whitespace-delimited token is the score */
    size_t end = len;
    while (end > 0 && (line[end - 1] == ' ' || line[end - 1] == '\t'))
        end--;
    size_t start = end;
    while (start > 0 && line[start - 1] != ' ' && line[start - 1] != '\t')
        start--;
    if (start == end)
        return 0; /* no score token */

    char *ep;
    long v = strtol(&line[start], &ep, 10);
    if (ep != &line[end])
        return 0; /* trailing garbage in the score */
    if (v > INT_MAX)
        v = INT_MAX;
    if (v < INT_MIN)
        v = INT_MIN;

    /* name is everything before the score token, trimmed of whitespace */
    size_t ns = 0, ne = start;
    while (ns < ne && (line[ns] == ' ' || line[ns] == '\t'))
        ns++;
    while (ne > ns && (line[ne - 1] == ' ' || line[ne - 1] == '\t'))
        ne--;
    size_t nlen = ne - ns;
    if (nlen > HS_NAMELEN)
        nlen = HS_NAMELEN;
    memcpy(out, line + ns, nlen);
    out[nlen] = '\0';

    *score = (int)v;
    return 1;
}

/* Read the table from path. Returns 1 if the file was read and every
 * entry parsed, 0 otherwise (missing file, unreadable, or malformed).
 * On 0 the table is left empty. A malformed file never crashes. */
static inline int hs_load(Scores *s, const char *path)
{
    if (!s || !path)
        return 0;
    s->count = 0;

    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;

    char line[512];
    int ok = 1;
    long want = 0;

    /* first line: how many entries follow */
    if (fgets(line, sizeof line, f)) {
        char *ep;
        long n = strtol(line, &ep, 10);
        if (ep == line) {
            ok = 0; /* no digits at all */
        } else {
            if (n < 0)
                n = 0;
            if (n > HS_MAX)
                n = HS_MAX;
            want = n;
        }
    } else {
        ok = 0;
    }

    for (long i = 0; ok && i < want; i++) {
        if (!fgets(line, sizeof line, f)) {
            ok = 0; /* file ended early */
            break;
        }
        if (!hs_parse_entry(line, s->name[s->count], &s->score[s->count])) {
            ok = 0;
            break;
        }
        s->count++;
    }

    fclose(f);
    if (!ok)
        s->count = 0;
    return ok;
}

#endif /* SCORES_H */