from collections import defaultdict

from .money import format_amount


def monthly(rows):
    out = defaultdict(int)
    for r in rows:
        out[r["date"][:7]] += r["cents"]
    return dict(sorted(out.items()))


def by_category(rows):
    out = defaultdict(int)
    for r in rows:
        out[r["category"]] += r["cents"]
    return dict(sorted(out.items()))


def render(totals):
    return "\n".join(f"{k}  {format_amount(v)}" for k, v in totals.items())
