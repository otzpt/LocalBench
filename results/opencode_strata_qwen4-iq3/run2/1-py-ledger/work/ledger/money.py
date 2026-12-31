"""Amounts are integer cents everywhere. Text uses Portuguese format: 1.234,56"""


def parse_amount(text):
    text = text.strip()
    neg = text.startswith("-")
    if neg:
        text = text[1:]
    whole, _, frac = text.partition(",")
    whole = whole.replace(".", "")
    cents = int(whole) * 100 + int((frac + "00")[:2])
    return -cents if neg else cents


def format_amount(cents):
    sign = "-" if cents < 0 else ""
    whole, frac = divmod(abs(cents), 100)
    return sign + f"{whole:,}".replace(",", ".") + f",{frac:02d}"
