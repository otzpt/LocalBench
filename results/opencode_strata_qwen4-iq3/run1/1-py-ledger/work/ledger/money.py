"""Amounts are integer cents everywhere. Text uses Portuguese format: 1.234,56"""


def parse_amount(text):
    text = text.strip()
    negative = text.startswith("-")
    if negative:
        text = text[1:].strip()
    whole, _, frac = text.partition(",")
    whole = whole.replace(".", "")
    cents = int(whole) * 100 + int((frac + "00")[:2])
    return -cents if negative else cents


def format_amount(cents):
    sign = "-" if cents < 0 else ""
    whole, frac = divmod(abs(cents), 100)
    return f"{sign}{whole:,}".replace(",", ".") + f",{frac:02d}"
