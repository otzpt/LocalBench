import sys

from . import report, store

if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ("monthly", "category"):
        sys.exit("usage: python3 -m ledger monthly|category FILE")
    rows = store.load(sys.argv[2])
    print(report.render(report.monthly(rows) if sys.argv[1] == "monthly" else report.by_category(rows)))
