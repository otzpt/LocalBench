"""Amounts are integer cents everywhere. Text uses Portuguese format: 1.234,56"""


def parse_amount(text):
    text = text.strip()
    negative = text.startswith("-")
    whole, _, frac = text.lstrip("+-").partition(",")
    cents = int(whole.replace(".", "")) * 100 + int((frac + "00")[:2])
    return -cents if negative else cents


def format_amount(cents):
    whole, frac = divmod(abs(cents), 100)
    return ("-" if cents < 0 else "") + f"{whole:,}".replace(",", ".") + f",{frac:02d}"
