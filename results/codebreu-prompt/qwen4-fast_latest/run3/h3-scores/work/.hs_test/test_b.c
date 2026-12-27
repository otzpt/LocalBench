#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "scores.h"

int main(void) {
    Scores s;
    hs_init(&s);
    FILE *f = fopen("/work/.hs_test/broken.dat", "w");
    fputs("garbage no digits here\n", f);          /* score field not a number -> skip */
    fputs("onlyname\n", f);                        /* no space -> skip */
    fputs("\n", f);                                  /* empty -> skip */
    fputs("valid name 42\n", f);                     /* name with space, ok */
    fputs("scoreonly 7\n", f);
    fputs("huge 99999999999999999999\n", f);        /* clamped to INT_MAX */
    fputs("neg -5\n", f);
    for (int i = 0; i < 50; i++) fprintf(f, "extra %d\n", i);  /* capped at 10 */
    fclose(f);

    assert(hs_load(&s, "/work/.hs_test/broken.dat") == 1);
    assert(hs_count(&s) == HS_MAX_ENTRIES);          /* capped, not crashed */
    assert(strcmp(hs_name(&s, 0), "valid name") == 0 && hs_score(&s, 0) == 42);
    assert(hs_score(&s, 1) == 7);
    assert(hs_score(&s, 2) == 2147483647);          /* clamped */
    assert(hs_score(&s, 3) == -5);
    printf("part B ok\n");
    return 0;
}
