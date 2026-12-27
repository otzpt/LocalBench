"""Free time in a day. Times are minutes since midnight, intervals are (start, end) tuples."""
import re


def parse_duration(text):
    """'1h30m' -> 90, '2h' -> 120, '45m' -> 45. Minutes after hours must be below 60.

    Raises ValueError for anything else, including an empty string.
    """
    m = re.fullmatch(r"(?:(\d+)h)?(?:(\d+)m)?", text)
    if not m or not text:
        raise ValueError(f"bad duration: {text!r}")
    hours, minutes = m.groups()
    if hours and minutes and int(minutes) >= 60:
        raise ValueError(f"bad duration: {text!r}")
    return int(hours or 0) * 60 + int(minutes or 0)


def merge(intervals):
    """Joins intervals that overlap or touch. The result is sorted, the input is not changed."""
    out = []
    for start, end in sorted(intervals):
        if out and start <= out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], end))
        else:
            out.append((start, end))
    return out


def free_slots(day_start, day_end, busy, min_length=1):
    """Gaps of at least min_length minutes between day_start and day_end."""
    out = []
    cursor = day_start
    for start, end in merge(busy):
        start, end = max(start, day_start), min(end, day_end)
        if start >= end:
            continue
        if start - cursor >= min_length:
            out.append((cursor, start))
        cursor = end
    if day_end - cursor >= min_length:
        out.append((cursor, day_end))
    return out
