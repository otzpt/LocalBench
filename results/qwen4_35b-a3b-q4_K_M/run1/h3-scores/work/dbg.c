#include <stdio.h>
#include <string.h>
#include "scores.h"

int main(void) {
    Scores s;
    hs_init(&s);
    printf("add alice 100 -> %d\n", hs_add(&s, "alice", 100));
    printf("add bob 50 -> %d\n", hs_add(&s, "bob", 50));
    printf("add carol 75 -> %d\n", hs_add(&s, "carol", 75));
    printf("count=%d\n", hs_count(&s));
    for (int i = 0; i < hs_count(&s); i++)
        printf("  [%d] %s = %d\n", i, hs_name(&s, i), hs_score(&s, i));
    return 0;
}