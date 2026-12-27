import sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import hcheck
N = ["hs_init", "hs_add", "hs_count", "hs_name", "hs_score", "hs_save", "hs_load"]
P = 'Scores s; hs_init(&s); int ok = 1; '
CASES = [
    ("starts empty", P + 'return ok && hs_count(&s) == 0;'),
    ("sorted, right positions", P + 'ok &= hs_add(&s, "a", 10) == 1; ok &= hs_add(&s, "b", 30) == 1; ok &= hs_add(&s, "c", 20) == 2; return ok && hs_count(&s) == 3 && IS(hs_name(&s, 0), "b") && IS(hs_name(&s, 1), "c") && IS(hs_name(&s, 2), "a") && hs_score(&s, 1) == 20;'),
    ("older first on a tie", P + 'hs_add(&s, "old", 50); ok &= hs_add(&s, "new", 50) == 2; return ok && IS(hs_name(&s, 0), "old") && IS(hs_name(&s, 1), "new");'),
    ("full table", P + 'for (int i = 0; i < 10; i++) hs_add(&s, "p", 100 - i); ok &= hs_add(&s, "low", 5) == 0 && hs_add(&s, "tie", 91) == 0 && hs_count(&s) == 10 && hs_score(&s, 9) == 91; ok &= hs_add(&s, "top", 500) == 1 && hs_count(&s) == 10 && hs_score(&s, 9) == 92 && IS(hs_name(&s, 0), "top"); return ok;'),
    ("name of 15 and of 40", P + 'hs_add(&s, "123456789012345", 2); hs_add(&s, "1234567890123456789012345678901234567890", 1); return IS(hs_name(&s, 0), "123456789012345") && IS(hs_name(&s, 1), "123456789012345");'),
    ("zero and negative scores", P + 'ok &= hs_add(&s, "n", -5) == 1; ok &= hs_add(&s, "z", 0) == 1; return ok && hs_score(&s, 1) == -5;'),
    ("save and load, spaces in names", P + 'hs_add(&s, "Ze Manel", 7); hs_add(&s, "x", 9); hs_add(&s, "15 chars long !", 3); ok &= hs_save(&s, "o.dat") == 1; Scores r; hs_init(&r); ok &= hs_load(&r, "o.dat") == 1; return ok && hs_count(&r) == 3 && IS(hs_name(&r, 1), "Ze Manel") && hs_score(&r, 1) == 7 && IS(hs_name(&r, 2), "15 chars long !");'),
    ("save and load a full table", P + 'for (int i = 0; i < 12; i++) hs_add(&s, "abcdefghijklmnop", i); hs_save(&s, "f.dat"); Scores r; hs_init(&r); hs_load(&r, "f.dat"); return hs_count(&r) == 10 && hs_score(&r, 0) == 11 && hs_score(&r, 9) == 2 && IS(hs_name(&r, 9), "abcdefghijklmno");'),
    ("missing file empties the table", P + 'hs_add(&s, "a", 1); ok &= hs_load(&s, "nope.dat") == 0; return ok && hs_count(&s) == 0;'),
    ("cannot save", P + 'return hs_save(&s, "no/such/dir/x") == 0;'),
    ("broken files", 'const char *f[] = {"b1.dat", "b2.dat", "b3.dat", "b4.dat"}; for (int k = 0; k < 4; k++) { Scores s; hs_init(&s); hs_load(&s, f[k]); int n = hs_count(&s); if (n < 0 || n > 10) return 0; for (int i = 0; i < n; i++) { if (strlen(hs_name(&s, i)) > 15) return 0; (void)hs_score(&s, i); } hs_add(&s, "ok", 1); } return 1;'),
]
def setup(work):
    (work / "b1.dat").write_bytes(b"\xff" * 4000); (work / "b2.dat").write_text("garbage\n" * 50)
    (work / "b3.dat").write_text("".join(f"{i} {'n' * 300}\n" for i in range(40))); (work / "b4.dat").write_bytes(b"")
def check(work, sh, orig, final):
    return hcheck.run(work, sh, final, "scores.h", N, CASES, setup)
