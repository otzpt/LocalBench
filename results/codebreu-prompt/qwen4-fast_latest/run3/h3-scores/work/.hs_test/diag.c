#include <stdio.h>
#include "scores.h"
int main(void) {
    Scores s;
    hs_init(&s);
    printf("alice=%d bob=%d carol=%d dave=%d\n",
           hs_add(&s, "alice", 100),
           hs_add(&s, "bob", 200),
           hs_add(&s, "carol", 150),
           hs_add(&s, "dave", 100));
    for (int i = 0; i < hs_count(&s); i++)
        printf("  [%d] %s %d\n", i, hs_name(&s, i), hs_score(&s, i));
    return 0;
}
