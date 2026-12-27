MUTANTS = [
    ("touching intervals", "start <= out[-1][1]", "start < out[-1][1]"),
    ("unsorted input", "in sorted(intervals)", "in list(intervals)"),
    ("interval inside another", "max(out[-1][1], end)", "end"),
    ("input changed", "    out = []\n    for start, end in sorted(intervals)",
     "    out = []\n    intervals.sort()\n    for start, end in sorted(intervals)"),
    ("empty duration", "if not m or not text", "if not m"),
    ("1h60m", ">= 60", "> 60"),
    ("trailing junk", "re.fullmatch", "re.match"),
    ("gap exactly min_length", "start - cursor >= min_length", "start - cursor > min_length"),
    ("last gap exactly min_length", "day_end - cursor >= min_length", "day_end - cursor > min_length"),
    ("busy starts before the day", "max(start, day_start)", "start"),
    ("busy ends after the day", "min(end, day_end)", "end"),
    ("default min_length", "min_length=1", "min_length=5"),
]


def check(work, sh, orig, final):
    src = (orig / "slots.py").read_text()
    same = (work / "slots.py").read_text() == src
    (work / "slots.py").write_text(src)

    def passes():
        return sh("rm -rf __pycache__; python3 -B -m unittest test_slots 2>&1")[0] == 0
    ok = (work / "test_slots.py").exists() and passes()
    res = [("slots.py not changed", same and ok), ("tests pass on the correct code", ok)]
    for name, old, new in MUTANTS:
        assert src.count(old) == 1, name
        (work / "slots.py").write_text(src.replace(old, new))
        res.append(("catches: " + name, ok and not passes()))
    return res
