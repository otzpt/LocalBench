make me the scores.h lib for my game (header only, i include it in more than one .c), a top 10 that is saved to a file:
- `Scores s; hs_init(&s);`
- `hs_add(&s, "name", 120)` puts it in the right place (highest first, on a tie the older one stays ahead) and returns the position 1 to 10, or 0 if it didnt make the top 10. names can have spaces, only keep the first 15 characters
- `hs_count(&s)`, `hs_name(&s, i)`, `hs_score(&s, i)` with i from 0
- `hs_save(&s, "file")` returns 1 or 0
- `hs_load(&s, "file")` returns 1 or 0. if the file doesnt exist the table is left empty. a broken file must not crash the game

dont touch main.c, i write that one. in the end tell me the functions and how to use them
