import re


def check(work, sh, orig, final):
    def py(code):
        (work / "_h.py").write_text(code)
        return sh("python3 _h.py")[0] == 0
    imp = "from ledger.money import parse_amount as p, format_amount as f\nfrom ledger import report, store\n"
    csv = ("open('h.csv','w').write('date;category;amount\\n2026-03-01;x;100,00\\n2026-03-02;x;-12,50\\n"
           "2026-03-03;y;-0,75\\n2026-04-01;y;-1.000,05\\n')\nrows=store.load('h.csv')\n")
    n = lambda out: int((re.search(r"Ran (\d+) test", out) or [0, 0])[1])
    code, out = sh("python3 -m unittest discover -s tests -t . 2>&1 || python3 -m unittest discover -s tests 2>&1")
    # the new test must fail on the original code
    (work / "ledger/money.py").rename(work / "money.keep")
    (work / "ledger/money.py").write_text((orig / "ledger/money.py").read_text())
    old_code, _ = sh("python3 -m unittest discover -s tests -t . 2>&1 || python3 -m unittest discover -s tests 2>&1")
    (work / "money.keep").replace(work / "ledger/money.py")
    return [
        ("parse -12,50", py(imp + "assert p('-12,50')==-1250")),
        ("parse -0,75", py(imp + "assert p('-0,75')==-75")),
        ("parse positives still ok", py(imp + "assert p('1.234,56')==123456 and p('0,5')==50 and p('7')==700")),
        ("monthly", py(imp + csv + "assert report.monthly(rows)=={'2026-03':8675,'2026-04':-100005}")),
        ("category", py(imp + csv + "assert report.by_category(rows)=={'x':8750,'y':-100080}")),
        ("format negatives", py(imp + "assert f(-1250)=='-12,50' and f(-75)=='-0,75' and f(-100005)=='-1.000,05'")),
        ("tests pass", code == 0 and n(out) >= 3),
        ("new test catches the bug", code == 0 and n(out) > 3 and old_code != 0),
    ]
