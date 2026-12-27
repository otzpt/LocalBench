import csv

from .money import parse_amount


def load(path):
    """Reads date;category;amount rows. Returns dicts with the amount in cents."""
    with open(path, newline="", encoding="utf-8") as f:
        return [{"date": r["date"], "category": r["category"], "cents": parse_amount(r["amount"])}
                for r in csv.DictReader(f, delimiter=";")]
