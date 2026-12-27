"""Amounts are integer cents everywhere. Text uses Portuguese format: 1.234,56"""


def parse_amount(text):
    whole, _, frac = text.strip().partition(",")
    whole = whole.replace(".", "")
    return int(whole) * 100 + int((frac + "00")[:2])


def format_amount(cents):
    whole, frac = divmod(cents, 100)
    return f"{whole:,}".replace(",", ".") + f",{frac:02d}"
