/* Second translation unit — proves the header compiles in multiple .c files. */
#include "scores.h"

int ext_count(const Scores *s)
{
    return hs_count(s);
}
