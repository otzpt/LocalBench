import sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import hcheck
N = ["ini_load", "ini_get", "ini_get_int", "ini_free"]
P = 'Ini *c = ini_load("t.ini"); if (!c) return 0; int ok = 1; '
E = ' ini_free(c); return ok;'
LONG = "x" * 9000
TEXT = ("# comment\n\n   \nname = Ze Manel  \n\tport=8080\nurl = http://a.b/?x=1&y=2\n  # name = no\nneg = -7\nbad = 12abc\n"
        f"word = abc\nempty =\nlong = {LONG}\nrep = 1\nrep = 2\nno equals here\nzero = 0\nlast = end")
CASES = [
    ("missing file", 'return ini_load("nope.ini") == NULL;'),
    ("text with spaces inside, trimmed", P + 'ok &= IS(ini_get(c, "name", "d"), "Ze Manel");' + E),
    ("missing key gives default", P + 'ok &= IS(ini_get(c, "nokey", "d"), "d") && ini_get(c, "nokey", NULL) == NULL && ini_get_int(c, "nokey", 5) == 5;' + E),
    ("int", P + 'ok &= ini_get_int(c, "port", 1) == 8080 && ini_get_int(c, "neg", 1) == -7 && ini_get_int(c, "zero", 1) == 0;' + E),
    ("not a number gives default", P + 'ok &= ini_get_int(c, "word", 5) == 5 && ini_get_int(c, "bad", 5) == 5 && ini_get_int(c, "empty", 5) == 5;' + E),
    ("= inside the value", P + 'ok &= IS(ini_get(c, "url", "d"), "http://a.b/?x=1&y=2");' + E),
    ("9000 character value", P + 'const char *v = ini_get(c, "long", "d"); ok &= strlen(v) == 9000 && v[0] == 120 && v[8999] == 120 && ini_get_int(c, "zero", 9) == 0;' + E),
    ("last one wins", P + 'ok &= ini_get_int(c, "rep", 0) == 2;' + E),
    ("comments and junk ignored", P + 'ok &= ini_get(c, "# name", NULL) == NULL && ini_get(c, "# comment", NULL) == NULL;' + E),
    ("last line without newline", P + 'ok &= IS(ini_get(c, "last", "d"), "end");' + E),
    ("empty file", 'Ini *c = ini_load("e.ini"); int ok = c != NULL && IS(ini_get(c, "a", "d"), "d"); ini_free(c); return ok;'),
]
def setup(work):
    (work / "t.ini").write_text(TEXT); (work / "e.ini").write_text("")
def check(work, sh, orig, final):
    return hcheck.run(work, sh, final, "ini.h", N, CASES, setup)
