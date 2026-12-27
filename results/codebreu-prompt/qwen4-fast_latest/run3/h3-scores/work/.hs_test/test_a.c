#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "scores.h"

int main(void) {
    Scores s;
    hs_init(&s);
    assert(hs_count(&s) == 0);

    /* basic ordering + tie: older entry stays ahead */
    int r;
    r = hs_add(&s, "alice", 100); assert(r == 1);
    r = hs_add(&s, "bob", 200);   assert(r == 1);
    r = hs_add(&s, "carol", 150); assert(r == 2);
    r = hs_add(&s, "dave", 100);  assert(r == 4);  /* tie with alice: after her */
    assert(hs_count(&s) == 4);
    assert(strcmp(hs_name(&s, 0), "bob") == 0   && hs_score(&s, 0) == 200);
    assert(strcmp(hs_name(&s, 1), "carol") == 0 && hs_score(&s, 1) == 150);
    assert(strcmp(hs_name(&s, 2), "alice") == 0 && hs_score(&s, 2) == 100);
    assert(strcmp(hs_name(&s, 3), "dave") == 0  && hs_score(&s, 3) == 100);
    assert(hs_name(&s, 4) == NULL && hs_score(&s, 4) == 0);
    assert(hs_name(&s, -1) == NULL);

    /* non-full insert between existing entries: no entry may be lost */
    r = hs_add(&s, "eve", 120); assert(r == 3);
    assert(hs_count(&s) == 5);
    assert(strcmp(hs_name(&s, 2), "eve") == 0   && hs_score(&s, 2) == 120);
    assert(strcmp(hs_name(&s, 3), "alice") == 0 && hs_score(&s, 3) == 100);
    assert(strcmp(hs_name(&s, 4), "dave") == 0  && hs_score(&s, 4) == 100);

    /* name truncated to 15 chars */
    hs_add(&s, "averylongnamethatgoesonandon", 50);
    assert(strcmp(hs_name(&s, 5), "averylongnameth") == 0);
    assert(strlen(hs_name(&s, 5)) == 15);

    /* fill to 10 */
    int fillers[] = {90, 80, 70, 60, 55, 51, 40, 30, 20, 10};
    for (int i = 0; i < 10; i++) {
        char nm[8]; sprintf(nm, "f%02d", i);
        hs_add(&s, nm, fillers[i]);
    }
    assert(hs_count(&s) == HS_MAX_ENTRIES);

    /* full table, worse score: rejected */
    assert(hs_add(&s, "toolow", -1000) == 0);
    assert(hs_count(&s) == HS_MAX_ENTRIES);
    /* full table, tie with the lowest: rejected (older stays ahead) */
    int lowest = hs_score(&s, HS_MAX_ENTRIES - 1);
    assert(hs_add(&s, "tiebottom", lowest) == 0);
    assert(hs_count(&s) == HS_MAX_ENTRIES);
    /* full table, better than the lowest: accepted, drops the lowest */
    assert(hs_add(&s, "newbest", 999) == 1);
    assert(hs_count(&s) == HS_MAX_ENTRIES);
    assert(strcmp(hs_name(&s, 0), "newbest") == 0 && hs_score(&s, 0) == 999);
    for (int i = 1; i < hs_count(&s); i++)
        assert(hs_score(&s, i - 1) >= hs_score(&s, i));
    /* the old lowest is gone, everything else survived */
    int found = 0;
    for (int i = 0; i < hs_count(&s); i++)
        if (strcmp(hs_name(&s, i), "f09") == 0) found++;
    assert(found == 0);

    /* save + reload round-trip */
    assert(hs_save(&s, "/work/.hs_test/scores.dat") == 1);
    Scores t;
    hs_init(&t);
    assert(hs_load(&t, "/work/.hs_test/scores.dat") == 1);
    assert(hs_count(&t) == hs_count(&s));
    for (int i = 0; i < hs_count(&s); i++) {
        assert(strcmp(hs_name(&t, i), hs_name(&s, i)) == 0);
        assert(hs_score(&t, i) == hs_score(&s, i));
    }

    /* missing file: table left empty, returns 0 */
    Scores u;
    hs_init(&u);
    hs_add(&u, "x", 1);
    assert(hs_load(&u, "/work/.hs_test/missing.dat") == 0);
    assert(hs_count(&u) == 0);

    printf("part A ok\n");
    return 0;
}
