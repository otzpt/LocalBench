import sys, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import hcheck
N = ["sl_init", "sl_add", "sl_get", "sl_remove", "sl_find", "sl_count", "sl_free"]
P = 'StrList l; sl_init(&l); int ok = 1; '
E = ' sl_free(&l); return ok;'
CASES = [
    ("add and get", P + 'ok &= sl_add(&l, "a") == 1; ok &= sl_add(&l, "bb") == 1; ok &= sl_count(&l) == 2 && IS(sl_get(&l, 0), "a") && IS(sl_get(&l, 1), "bb");' + E),
    ("keeps a copy", P + 'char b[8] = "one"; sl_add(&l, b); strcpy(b, "two"); ok &= IS(sl_get(&l, 0), "one");' + E),
    ("bad index", P + 'ok &= sl_get(&l, 0) == NULL; sl_add(&l, "a"); ok &= sl_get(&l, 1) == NULL && sl_get(&l, -1) == NULL && sl_remove(&l, 1) == 0 && sl_remove(&l, -1) == 0 && sl_count(&l) == 1;' + E),
    ("remove keeps order", P + 'sl_add(&l, "a"); sl_add(&l, "b"); sl_add(&l, "c"); ok &= sl_remove(&l, 0) == 1 && IS(sl_get(&l, 0), "b") && IS(sl_get(&l, 1), "c") && sl_count(&l) == 2; ok &= sl_remove(&l, 1) == 1 && sl_count(&l) == 1 && IS(sl_get(&l, 0), "b");' + E),
    ("find", P + 'sl_add(&l, "a"); sl_add(&l, "b"); sl_add(&l, "b"); ok &= sl_find(&l, "b") == 1 && sl_find(&l, "x") == -1 && sl_find(&l, "") == -1;' + E),
    ("5000 strings", P + 'char b[16]; for (int i = 0; i < 5000; i++) { sprintf(b, "s%d", i); ok &= sl_add(&l, b) == 1; } ok &= sl_count(&l) == 5000 && IS(sl_get(&l, 4999), "s4999") && sl_find(&l, "s777") == 777;' + E),
    ("empty and long strings", P + 'char *b = malloc(10001); memset(b, 120, 10000); b[10000] = 0; sl_add(&l, ""); sl_add(&l, b); ok &= IS(sl_get(&l, 0), "") && IS(sl_get(&l, 1), b); free(b);' + E),
    ("use again after free", P + 'sl_add(&l, "a"); sl_free(&l); ok &= sl_count(&l) == 0 && sl_get(&l, 0) == NULL; ok &= sl_add(&l, "z") == 1 && IS(sl_get(&l, 0), "z"); sl_free(&l);' + E),
    ("empty after removing all", P + 'sl_add(&l, "a"); sl_remove(&l, 0); ok &= sl_count(&l) == 0; ok &= sl_add(&l, "b") == 1 && IS(sl_get(&l, 0), "b");' + E),
]
def check(work, sh, orig, final):
    return hcheck.run(work, sh, final, "strlist.h", N, CASES)
