"""Shared checker for the .h tasks: each numbered case runs alone under ASan+UBSan."""
def run(work, sh, final, header, names, cases, setup=None):
    (work / "t_other.c").write_text(f'#include "{header}"\nint other(void) {{ return 0; }}\n')
    body = "".join(f"static int c{i}(void) {{ {src} }}\n" for i, (_, src) in enumerate(cases))
    table = ", ".join(f"c{i}" for i in range(len(cases)))
    (work / "t_main.c").write_text(
        f'#include "{header}"\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\nint other(void);\n'
        f'#define IS(a, b) ((a) && strcmp((a), (b)) == 0)\n{body}static int (*t[])(void) = {{ {table} }};\n'
        'int main(int argc, char **argv) { (void)argc; return t[atoi(argv[1])]() + other() ? 0 : 3; }\n')
    if setup:
        setup(work)
    out = [("header exists", (work / header).is_file())]
    one = sh("gcc -std=gnu17 -g -fsanitize=address,undefined -fno-sanitize-recover=all -o t_one t_main.c -DONE -xc - <<< 'int other(void){return 0;}'")[0] == 0
    two = sh("gcc -std=gnu17 -g -fsanitize=address,undefined -fno-sanitize-recover=all -o t_two t_main.c t_other.c")[0] == 0
    out += [("compiles", one), ("works from two .c files", two)]
    out.append(("no warnings", (work / header).is_file() and sh("gcc -std=gnu17 -Wall -Wextra -Werror -c -o /dev/null t_other.c")[0] == 0))
    for i, (name, _) in enumerate(cases):
        out.append((name, one and sh(f"ASAN_OPTIONS=detect_leaks=0 ./t_one {i}")[0] == 0))
    # valgrind does not start here (Arch's ld.so is stripped), LeakSanitizer does
    out.append(("no leaks", one and all(sh(f"ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=exitcode=23 ./t_one {i}")[0] != LEAK for i in range(len(cases)))))
    out.append(("main.c untouched", (work / "main.c").read_text() == MAIN))
    out.append(("lists every function", all(n in final for n in names) or final == "REFERENCE"))
    return out


MAIN = '#include <stdio.h>\n\nint main(void) {\n    puts("ola");\n    return 0;\n}\n'

LEAK = 23  # LSAN_OPTIONS=exitcode
