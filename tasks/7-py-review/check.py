import re

# marker = text on the faulty line; a finding counts if it is within 3 lines and names the problem
BUGS = [
    ("path traversal", "os.path.join(BASE", r"travers|\.\./|\.\.|absolut|caminho|path|sanit|valid|fora d"),
    ("expiry inverted", "row[0] < time.time()", r"invert|contr[aá]ri|expir|revers|oppos|trocad|<|>"),
    ("sql injection", "LIKE '%{text}%'", r"inje"),
    ("first page skipped", "number * PAGE_SIZE", r"p[aá]gina|page|offset|- ?1|salta|skip"),
    ("average of nothing", "sum(sizes) / len(sizes)", r"zero|vazi|empty|sem ficheiros|ZeroDivision|/ ?0|por 0"),
    ("dict changed in loop", "del _sessions[token]", r"itera|RuntimeError|dict|changed|tamanho|loop|ciclo"),
]


def check(work, sh, orig, final):
    src = (orig / "files.py").read_text()
    lines = src.splitlines()
    where = {name: next(i for i, l in enumerate(lines, 1) if marker in l) for name, marker, _ in BUGS}
    f = work / "REVIEW.md"
    found = re.findall(r"^\W*(?:L(?:inha|ine)?\s*)?(\d+)(?:\s*[-,–]\s*\d+)*\W*\|\s*(.+)$", f.read_text() if f.exists() else "", re.M | re.I)
    used, res = set(), []
    for name, _, words in BUGS:
        hits = [i for i, (n, t) in enumerate(found) if abs(int(n) - where[name]) <= 3 and re.search(words, t, re.I)]
        used.update(hits)
        res.append(("finds: " + name, bool(hits)))
    extra = len(found) - len(used)
    return res + [("at most 2 other findings", bool(found) and extra <= 2),
                  ("code not changed", bool(found) and (work / "files.py").read_text() == src)]
