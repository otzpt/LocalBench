#ifndef SCORES_H
#define SCORES_H
#include <stdio.h>
#include <string.h>
typedef struct { char name[10][16]; int score[10]; int n; } Scores;
static inline void hs_init(Scores *s) { memset(s, 0, sizeof *s); }
static inline int hs_add(Scores *s, const char *name, int score) {
    int p = 0;
    while (p < s->n && s->score[p] >= score) p++;
    if (p == 10) return 0;
    if (s->n < 10) s->n++;
    for (int i = s->n - 1; i > p; i--) { memcpy(s->name[i], s->name[i - 1], 16); s->score[i] = s->score[i - 1]; }
    memset(s->name[p], 0, 16);
    for (int i = 0; i < 15 && name[i]; i++) s->name[p][i] = name[i];
    s->score[p] = score;
    return p + 1;
}
static inline int hs_count(const Scores *s) { return s->n; }
static inline const char *hs_name(const Scores *s, int i) { return i < 0 || i >= s->n ? "" : s->name[i]; }
static inline int hs_score(const Scores *s, int i) { return i < 0 || i >= s->n ? 0 : s->score[i]; }
static inline int hs_save(const Scores *s, const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    for (int i = 0; i < s->n; i++) fprintf(f, "%d %s\n", s->score[i], s->name[i]);
    int bad = ferror(f);
    return !fclose(f) && !bad;
}
static inline int hs_load(Scores *s, const char *path) {
    hs_init(s);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[256]; int v, at;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = 0;
        if (sscanf(line, "%d%n", &v, &at) == 1 && line[at] == ' ') hs_add(s, line + at + 1, v);
    }
    fclose(f);
    return 1;
}
#endif
