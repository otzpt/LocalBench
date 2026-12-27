def check(work, sh, orig, final):
    build = sh("gcc -std=gnu17 -g -fsanitize=address,undefined -fno-sanitize-recover=all -o san top.c")[0] == 0

    def run(lines):
        (work / "in.txt").write_text("".join(f"{n} {v}\n" for n, v in lines))
        return sh("ASAN_OPTIONS=detect_leaks=0 ./san < in.txt")

    def want(lines):
        b = max(lines, key=lambda x: x[1])
        avg = sum(v for _, v in lines) / len(lines)
        return f"linhas: {len(lines)}\nmedia: {avg:.2f}\nmaior: {b[0]} ({b[1]})\n"

    def good(lines):
        return build and run(lines) == (0, want(lines))
    small = [("ana", 10), ("rui", 20), ("ze", 30)]
    big = [(f"n{i}", (i * 7919) % 100000) for i in range(50000)]
    return [
        ("compiles", build),
        ("small file", good(small)),
        ("first is biggest, many lines", good([("rei", 999999)] + [(f"p{i}", i) for i in range(1000)])),
        ("big file", good(big)),
        ("name of exactly 16 chars", good([("a" * 16, 5), ("b", 1)])),
        ("name of 40 chars", good([("c" * 40, 5), ("b", 1)])),
        ("name of 100 chars: no overflow", build and run([("d" * 100, 5), ("b", 1)])[0] == 0),
        ("average keeps decimals", good([("a", 1), ("b", 2)])),
        ("negatives", good([("a", -5), ("b", -9)])),
        ("sum over int range", good([("a", 2000000000), ("b", 2000000000), ("c", 1)])),
        ("empty input", build and run([]) == (0, "sem dados\n")),
        ("make still works", sh("make clean; make && test -x top")[0] == 0),
    ]
