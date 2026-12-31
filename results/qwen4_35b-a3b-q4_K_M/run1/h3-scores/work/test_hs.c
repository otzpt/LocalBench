/* Test file — not part of the deliverable, delete after checking. */
#include <stdio.h>
#include <string.h>
#include "scores.h"

extern int ext_count(const Scores *s); /* test multi-TU include */

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL line %d: %s\n", __LINE__, #cond); fails++; } } while (0)

int main(void) {
    Scores s;
    hs_init(&s);
    CHECK(hs_count(&s) == 0);

    /* basic adds */
    CHECK(hs_add(&s, "alice", 100) == 1);
    CHECK(hs_add(&s, "bob", 50) == 2);
    CHECK(hs_add(&s, "carol", 75) == 2);   /* inserted between */
    CHECK(hs_count(&s) == 3);
    CHECK(strcmp(hs_name(&s, 0), "alice") == 0);
    CHECK(hs_score(&s, 0) == 100);
    CHECK(strcmp(hs_name(&s, 1), "carol") == 0);
    CHECK(hs_score(&s, 1) == 75);
    CHECK(strcmp(hs_name(&s, 2), "bob") == 0);
    CHECK(hs_score(&s, 2) == 50);
    CHECK(strcmp(hs_name(&s, 99), "") == 0);
    CHECK(hs_score(&s, 99) == 0);

    /* tie: older stays ahead. Order: alice100, carol75, old_tie75, new_tie75, bob50 */
    CHECK(hs_add(&s, "old_tie", 75) == 3);  /* after carol */
    CHECK(hs_add(&s, "new_tie", 75) == 4);  /* after old_tie */
    CHECK(strcmp(hs_name(&s, 1), "carol") == 0);
    CHECK(strcmp(hs_name(&s, 2), "old_tie") == 0);
    CHECK(strcmp(hs_name(&s, 3), "new_tie") == 0);
    CHECK(strcmp(hs_name(&s, 4), "bob") == 0);

    /* name with spaces + truncation to 15 chars */
    CHECK(hs_add(&s, "a very long name here indeed", 200) == 1);
    CHECK(strcmp(hs_name(&s, 0), "a very long nam") == 0); /* 15 chars */
    CHECK(strlen(hs_name(&s, 0)) == 15);

    /* fill to top 10 with ascending scores: every new one is highest -> pos 1 */
    hs_init(&s);
    for (int i = 0; i < 10; i++) {
        char nm[32]; sprintf(nm, "p%d", i);
        CHECK(hs_add(&s, nm, (i + 1) * 10) == 1);
    }
    CHECK(hs_count(&s) == 10);
    CHECK(hs_score(&s, 0) == 100 && hs_score(&s, 9) == 10);
    CHECK(hs_add(&s, "nope", 5) == 0);       /* below lowest -> 0, unchanged */
    CHECK(hs_count(&s) == 10);
    CHECK(hs_add(&s, "tie_lowest", 10) == 0); /* tie with lowest -> stays out */
    CHECK(hs_count(&s) == 10);
    CHECK(strcmp(hs_name(&s, 9), "p0") == 0);

    /* save/load round trip */
    CHECK(hs_save(&s, "test_scores.dat") == 1);
    Scores s2;
    CHECK(hs_load(&s2, "test_scores.dat") == 1);
    CHECK(hs_count(&s2) == 10);
    for (int i = 0; i < 10; i++) {
        CHECK(strcmp(hs_name(&s2, i), hs_name(&s, i)) == 0);
        CHECK(hs_score(&s2, i) == hs_score(&s, i));
    }

    /* names with spaces survive round trip */
    hs_init(&s);
    hs_add(&s, "big spacey name", 42);
    hs_add(&s, "other name", 7);
    CHECK(hs_save(&s, "test_scores.dat") == 1);
    CHECK(hs_load(&s, "test_scores.dat") == 1);
    CHECK(hs_count(&s) == 2);
    CHECK(strcmp(hs_name(&s, 0), "big spacey name") == 0);
    CHECK(hs_score(&s, 1) == 7);

    /* missing file -> empty, returns 0 */
    hs_init(&s);
    CHECK(hs_load(&s, "definitely_not_here_xyz.dat") == 0);
    CHECK(hs_count(&s) == 0);

    /* full-table behavior: scores 10..100, lowest is 10 */
    hs_init(&s);
    for (int i = 0; i < 10; i++) {
        char nm[32]; sprintf(nm, "q%d", i);
        CHECK(hs_add(&s, nm, (i + 1) * 10) == 1); /* ascending: each is new top */
    }
    CHECK(hs_score(&s, 0) == 100);
    CHECK(hs_score(&s, 9) == 10);
    CHECK(hs_add(&s, "beats_lowest", 95) == 2);  /* slots between 100 and 90 */
    CHECK(hs_add(&s, "new_top", 105) == 1);
    /* table now: 105,100,95,90,...,10 */
    CHECK(hs_add(&s, "tie_old_100", 100) == 3);  /* tie -> behind older 100 */
    CHECK(hs_add(&s, "tie_old_10", 10) == 0);    /* tie with lowest -> out */
    CHECK(hs_count(&s) == 10);
    CHECK(hs_score(&s, 0) == 105);
    CHECK(strcmp(hs_name(&s, 1), "q9") == 0);     /* old 100 still ahead */
    CHECK(strcmp(hs_name(&s, 2), "tie_old_100") == 0);
    FILE *f = fopen("test_broken.dat", "w");
    fputs("good name\t50\n", f);
    fputs("garbage line without separator\n", f);
    fputs("\tnotanumber\n", f);
    fputs("name\t99999999999999999999\n", f);
    fputs("half name\t33\n", f);
    fputs("truncation test name here\t20\n", f);
    fputs("\n", f);
    fputs("weird\t-5\n", f);
    fclose(f);
    hs_init(&s);
    int r = hs_load(&s, "test_broken.dat");
    CHECK(r == 1);
    CHECK(hs_count(&s) == 3);            /* 50, 33, 20 (valid ones) */
    CHECK(hs_score(&s, 0) == 50);
    CHECK(hs_score(&s, 1) == 33);
    CHECK(hs_score(&s, 2) == 20);
    CHECK(strcmp(hs_name(&s, 2), "truncation test") == 0); /* 15 chars */
    CHECK(strlen(hs_name(&s, 2)) == 15);

    /* completely garbage binary file */
    f = fopen("test_garbage.dat", "wb");
    for (int i = 0; i < 200; i++) fputc(i * 7 % 256, f);
    fclose(f);
    hs_init(&s);
    int r2 = hs_load(&s, "test_garbage.dat");
    CHECK(r2 == 0 || r2 == 1);           /* either way: no crash */
    CHECK(hs_count(&s) <= 10);

    /* unsorted file gets sorted on load */
    f = fopen("test_unsorted.dat", "w");
    fputs("low\t5\nfamous name\t500\nmid\t99\n", f);
    fclose(f);
    hs_init(&s);
    CHECK(hs_load(&s, "test_unsorted.dat") == 1);
    CHECK(hs_count(&s) == 3);
    CHECK(strcmp(hs_name(&s, 0), "famous name") == 0);
    CHECK(strcmp(hs_name(&s, 1), "mid") == 0);
    CHECK(strcmp(hs_name(&s, 2), "low") == 0);

    /* save to invalid path -> 0 */
    CHECK(hs_save(&s, "/no/such/dir/file.dat") == 0);

    /* multi-TU include test */
    CHECK(ext_count(&s) == 3);

    remove("test_scores.dat");
    remove("test_broken.dat");
    remove("test_garbage.dat");
    remove("test_unsorted.dat");

    if (fails == 0) printf("ALL TESTS PASSED\n");
    else printf("%d FAILURES\n", fails);
    return fails != 0;
}
