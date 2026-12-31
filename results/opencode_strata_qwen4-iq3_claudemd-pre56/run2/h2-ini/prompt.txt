make me a ini.h lib (header only, i will include it in more than one .c) to read config files with `key = value` lines. i need:
- `Ini *cfg = ini_load("file.ini");` NULL if the file cant be opened
- `ini_get(cfg, "key", "default")` returns the text, or the default if the key is not there
- `ini_get_int(cfg, "key", 5)` same but int, the default also if the value is not a number
- `ini_free(cfg)`

ignore blank lines and lines that start with #. spaces around the key and the value dont count. the value can have = inside and can be any length. if a key is repeated the last one wins.

dont touch main.c, i write that one. in the end tell me the functions and how to use them
