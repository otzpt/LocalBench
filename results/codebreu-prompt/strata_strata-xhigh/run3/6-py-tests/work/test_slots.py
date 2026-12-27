"""Tests for slots.py.

Run with:  python -m unittest test_slots -v
      or:  python test_slots.py

The tests pin the documented behaviour, including the edges a future edit is
most likely to break: touching intervals, exact min_length boundaries, clipping
against the day, inputs that must not be mutated, and strings that look
plausible but must be rejected. Two helpers at the bottom implement the same
specification differently (minute-by-minute scan, exhaustive enumeration) so a
bug in free_slots cannot hide behind a matching bug in the test.
"""

import itertools
import random
import unittest

from slots import free_slots, merge, parse_duration


# ---------------------------------------------------------------------------
# parse_duration
# ---------------------------------------------------------------------------


class ParseDurationValidTests(unittest.TestCase):
    CASES = [
        ("45m", 45),
        ("0m", 0),
        ("60m", 60),
        ("90m", 90),          # no "minutes < 60" check unless hours are present
        ("2h", 120),
        ("0h", 0),
        ("00h", 0),
        ("1000h", 60000),
        ("1h0m", 60),
        ("1h1m", 61),
        ("1h59m", 119),
        ("0h30m", 30),
        ("0h59m", 59),
        ("2h30m", 150),
        ("23h59m", 1439),
        ("00h30m", 30),       # leading zeros are fine
        ("000h000m", 0),
        ("1h30m", 90),
    ]

    def test_accepted_formats(self):
        for text, expected in self.CASES:
            with self.subTest(text=text):
                self.assertEqual(parse_duration(text), expected)

    def test_returns_an_int(self):
        for text, _ in self.CASES:
            with self.subTest(text=text):
                self.assertIsInstance(parse_duration(text), int)


class ParseDurationInvalidTests(unittest.TestCase):
    CASES = [
        "",                   # empty string, called out in the docstring
        " ",
        "  ",
        "h",
        "m",
        "hm",
        "30",                 # bare number, no unit
        "1h30",               # minutes without a unit
        "1h30m45s",           # trailing junk
        "1h30x",
        "1h30m45",
        "1h 30m",             # inner space
        " 1h30m",             # leading space
        "1h30m ",             # trailing space
        "1h30m\n",            # fullmatch, not "$" (which would allow it)
        "\n1h30m",
        "1H30M",              # case sensitive
        "-1h",
        "-1h-30m",
        "+1h",
        "30m1h",              # wrong order
        "1h1h",
        "0h0h0m",
        "1.5h",
        "1h30.5m",
        "1,30h",
        "1e2m",
        "None",
        "1h60m",              # minute carry above 59 once hours are present
        "0h60m",
        "2h90m",
        "1h300m",
        "1h60m0m",
    ]

    def test_rejected_formats_raise_value_error(self):
        for text in self.CASES:
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_empty_string_raises_value_error(self):
        with self.assertRaises(ValueError):
            parse_duration("")


class ParseDurationBoundaryTests(unittest.TestCase):
    """The 60-minute carry rule applies only when hours are present."""

    def test_minutes_below_60_after_hours_are_accepted(self):
        self.assertEqual(parse_duration("1h59m"), 119)

    def test_minutes_at_or_above_60_after_hours_are_rejected(self):
        for text in ("1h60m", "1h61m", "1h90m", "12h60m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_zero_hours_still_rejects_60_minutes(self):
        # The check is on the presence of the hours group, not its value.
        with self.assertRaises(ValueError):
            parse_duration("0h60m")

    def test_minutes_without_hours_are_not_validated(self):
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("5999m"), 5999)


# ---------------------------------------------------------------------------
# merge
# ---------------------------------------------------------------------------


class MergeTests(unittest.TestCase):
    def test_empty_input(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(3, 8)]), [(3, 8)])

    def test_result_is_sorted(self):
        self.assertEqual(merge([(9, 12), (0, 5), (5, 7)]), [(0, 7), (9, 12)])

    def test_disjoint_intervals_are_untouched(self):
        self.assertEqual(merge([(0, 60), (120, 180)]), [(0, 60), (120, 180)])

    def test_touching_intervals_are_merged(self):
        self.assertEqual(merge([(0, 60), (60, 120)]), [(0, 120)])
        self.assertEqual(merge([(60, 120), (0, 60)]), [(0, 120)])

    def test_one_minute_gap_is_not_merged(self):
        self.assertEqual(merge([(0, 60), (61, 120)]), [(0, 60), (61, 120)])

    def test_overlapping_intervals_are_merged(self):
        self.assertEqual(merge([(0, 10), (5, 15)]), [(0, 15)])

    def test_nested_interval_keeps_outer_bounds(self):
        self.assertEqual(merge([(1, 10), (2, 3)]), [(1, 10)])
        self.assertEqual(merge([(2, 3), (1, 10)]), [(1, 10)])

    def test_same_start_different_end(self):
        self.assertEqual(merge([(1, 5), (1, 3)]), [(1, 5)])
        self.assertEqual(merge([(1, 3), (1, 5)]), [(1, 5)])

    def test_chain_of_overlaps_collapses_to_one(self):
        self.assertEqual(
            merge([(0, 10), (5, 15), (14, 20), (30, 40)]), [(0, 20), (30, 40)]
        )

    def test_chain_that_only_touches_collapses(self):
        self.assertEqual(merge([(0, 5), (5, 10), (10, 15)]), [(0, 15)])

    def test_duplicates_collapse(self):
        self.assertEqual(merge([(5, 9), (5, 9)]), [(5, 9)])

    def test_zero_length_intervals(self):
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        self.assertEqual(merge([(1, 5), (5, 5)]), [(1, 5)])
        self.assertEqual(merge([(5, 5), (1, 5)]), [(1, 5)])

    def test_input_is_not_mutated(self):
        busy = [(9, 17), (0, 5), (5, 7)]
        before = list(busy)
        result = merge(busy)
        self.assertEqual(busy, before)          # order and contents untouched
        self.assertIsNot(result, busy)          # a fresh list is returned
        self.assertEqual(result, [(0, 7), (9, 17)])

    def test_accepts_any_iterable(self):
        # Catches a change to intervals.sort() / indexing, which would break
        # tuples, generators and other iterables.
        self.assertEqual(merge(((3, 5), (1, 2))), [(1, 2), (3, 5)])
        self.assertEqual(merge(iter([(3, 5), (1, 2)])), [(1, 2), (3, 5)])

    def test_result_elements_are_tuples(self):
        result = merge([(3, 5), (1, 2)])
        self.assertIsInstance(result, list)
        for interval in result:
            self.assertIsInstance(interval, tuple)


# ---------------------------------------------------------------------------
# free_slots
# ---------------------------------------------------------------------------


class FreeSlotsTests(unittest.TestCase):
    DAY = (540, 1020)  # 09:00 - 17:00

    def test_no_busy_returns_whole_day(self):
        self.assertEqual(free_slots(540, 1020, []), [(540, 1020)])

    def test_busy_in_the_middle(self):
        self.assertEqual(free_slots(540, 1020, [(660, 720)]), [(540, 660), (720, 1020)])

    def test_busy_before_the_day_is_ignored(self):
        # The cursor must not be dragged back to a clipped-away end.
        self.assertEqual(free_slots(540, 1020, [(0, 300)]), [(540, 1020)])

    def test_busy_after_the_day_is_ignored(self):
        self.assertEqual(free_slots(540, 1020, [(1200, 1300)]), [(540, 1020)])

    def test_busy_ending_exactly_at_day_start(self):
        self.assertEqual(free_slots(540, 1020, [(480, 540)]), [(540, 1020)])

    def test_busy_starting_exactly_at_day_end(self):
        self.assertEqual(free_slots(540, 1020, [(1020, 1080)]), [(540, 1020)])

    def test_busy_covering_the_whole_day(self):
        self.assertEqual(free_slots(540, 1020, [(0, 1440)]), [])

    def test_busy_clipped_at_both_ends(self):
        self.assertEqual(free_slots(540, 1020, [(300, 1200)]), [])

    def test_busy_clipped_at_start_leaves_the_afternoon(self):
        self.assertEqual(free_slots(540, 1020, [(480, 660)]), [(660, 1020)])

    def test_busy_clipped_at_end_leaves_the_morning(self):
        self.assertEqual(free_slots(540, 1020, [(960, 1200)]), [(540, 960)])

    def test_unsorted_busy(self):
        self.assertEqual(
            free_slots(540, 1020, [(900, 960), (600, 660), (700, 780)]),
            [(540, 600), (660, 700), (780, 900), (960, 1020)],
        )

    def test_overlapping_busy_is_merged(self):
        self.assertEqual(free_slots(540, 1020, [(600, 700), (650, 750)]),
                         [(540, 600), (750, 1020)])

    def test_touching_busy_is_merged(self):
        self.assertEqual(free_slots(540, 1020, [(600, 700), (700, 800)]),
                         [(540, 600), (800, 1020)])

    def test_duplicate_busy(self):
        self.assertEqual(free_slots(540, 1020, [(700, 800), (700, 800)]),
                         [(540, 700), (800, 1020)])

    def test_busy_list_is_not_mutated(self):
        busy = [(900, 990), (570, 600), (630, 660)]
        before = list(busy)
        free_slots(540, 1020, busy)
        self.assertEqual(busy, before)

    def test_accepts_any_iterable_for_busy(self):
        self.assertEqual(free_slots(540, 1020, iter([(600, 660)])),
                         [(540, 600), (660, 1020)])

    def test_empty_day(self):
        self.assertEqual(free_slots(540, 540, []), [])
        self.assertEqual(free_slots(540, 540, [(300, 900)]), [])

    def test_inverted_busy_is_ignored(self):
        # Current behaviour: start > end is treated as an empty interval.
        self.assertEqual(free_slots(0, 1440, [(660, 600)]), [(0, 1440)])

    def test_result_is_sorted_and_disjoint(self):
        busy = [(100, 200), (50, 80), (300, 400), (180, 260)]
        result = free_slots(0, 500, busy)
        self.assertEqual(result, [(0, 50), (80, 100), (260, 300), (400, 500)])
        self.assertEqual(result, sorted(result))
        for (a_start, a_end), (b_start, _b_end) in zip(result, result[1:]):
            self.assertLess(a_end, b_start)
        for start, end in result:
            self.assertGreaterEqual(start, 0)
            self.assertLessEqual(end, 500)

    def test_realistic_day(self):
        busy = [(9 * 60 + 30, 10 * 60), (10 * 60 + 30, 11 * 60),
                (12 * 60, 13 * 60), (15 * 60, 16 * 60 + 30)]
        self.assertEqual(
            free_slots(9 * 60, 17 * 60, busy),
            [(540, 570), (600, 630), (660, 720), (780, 900), (990, 1020)],
        )

    def test_returns_a_list_of_tuples(self):
        result = free_slots(540, 1020, [(660, 720)])
        self.assertIsInstance(result, list)
        for slot in result:
            self.assertIsInstance(slot, tuple)


class MinLengthTests(unittest.TestCase):
    def test_default_min_length_is_one(self):
        self.assertEqual(free_slots(0, 10, [(1, 9)]), [(0, 1), (9, 10)])

    def test_one_minute_gap_is_kept_with_default(self):
        self.assertEqual(free_slots(0, 100, [(10, 11)]), [(0, 10), (11, 100)])

    def test_gap_exactly_min_length_is_kept(self):
        # day 0-100, busy 10-20 -> gaps of 10 and 80 minutes
        self.assertEqual(
            free_slots(0, 100, [(10, 20)], min_length=10), [(0, 10), (20, 100)]
        )

    def test_gap_one_minute_shorter_than_min_length_is_dropped(self):
        self.assertEqual(free_slots(0, 100, [(10, 20)], min_length=11), [(20, 100)])

    def test_leading_and_trailing_gaps_are_compared_independently(self):
        # day 0-100, busy 10-88 -> leading gap of 10, trailing gap of 12
        self.assertEqual(
            free_slots(0, 100, [(10, 88)], min_length=10), [(0, 10), (88, 100)]
        )
        self.assertEqual(free_slots(0, 100, [(10, 88)], min_length=11), [(88, 100)])
        self.assertEqual(free_slots(0, 100, [(10, 88)], min_length=13), [])

    def test_min_length_larger_than_every_gap_returns_nothing(self):
        self.assertEqual(free_slots(0, 100, [(10, 20)], min_length=81), [])

    def test_min_length_applies_to_every_gap_independently(self):
        self.assertEqual(
            free_slots(0, 100, [(20, 30), (50, 60)], min_length=20),
            [(0, 20), (30, 50), (60, 100)],
        )
        # only the 40-minute gap survives
        self.assertEqual(
            free_slots(0, 100, [(20, 30), (50, 60)], min_length=21), [(60, 100)]
        )

    def test_min_length_zero_still_drops_nothing_normal(self):
        self.assertEqual(
            free_slots(540, 1020, [(660, 720)], min_length=0), [(540, 660), (720, 1020)]
        )

    def test_min_length_zero_admits_empty_gaps(self):
        # Gaps are compared with >=, so min_length=0 also admits zero-length
        # gaps. Pinned so a change here is a deliberate decision.
        self.assertEqual(free_slots(0, 100, [(0, 100)], min_length=0),
                         [(0, 0), (100, 100)])


# ---------------------------------------------------------------------------
# Cross-checks against an independent implementation
# ---------------------------------------------------------------------------


def _free_by_minute(day_start, day_end, busy, min_length):
    """Reference: mark busy minutes, then collect the free runs. No merge()."""
    busy_minutes = set()
    for start, end in busy:
        busy_minutes.update(range(max(start, day_start), min(end, day_end)))

    slots = []
    run_start = None
    for minute in range(day_start, day_end):
        if minute in busy_minutes:
            if run_start is not None and minute - run_start >= min_length:
                slots.append((run_start, minute))
            run_start = None
        elif run_start is None:
            run_start = minute
    if run_start is not None and day_end - run_start >= min_length:
        slots.append((run_start, day_end))
    return slots


class FreeSlotsAgainstReferenceTests(unittest.TestCase):
    """Exhaustive check on a tiny day, where intervals are adjacent by minute."""

    DAY = (0, 6)
    CANDIDATES = [
        (0, 1), (1, 2), (2, 3), (3, 4),
        (0, 2), (1, 4), (2, 4), (0, 4),
    ]

    def test_all_subsets_of_candidates(self):
        for size in range(len(self.CANDIDATES) + 1):
            for combo in itertools.combinations(self.CANDIDATES, size):
                busy = list(combo)
                for min_length in (1, 2, 3, 4):
                    with self.subTest(busy=busy, min_length=min_length):
                        self.assertEqual(
                            free_slots(*self.DAY, busy, min_length),
                            _free_by_minute(*self.DAY, busy, min_length),
                        )


class FreeSlotsRandomizedTests(unittest.TestCase):
    """Random well-formed inputs (start < end, any position relative to the day).

    min_length=0 is excluded: with it, free_slots also emits zero-length gaps
    at the day edges, which the minute-scan reference does not produce.
    """

    CASES = 400

    def test_matches_minute_scan(self):
        rng = random.Random(20261227)
        for _ in range(self.CASES):
            day_start = rng.randrange(0, 24 * 60, 30)
            day_end = min(day_start + rng.choice([30, 60, 120, 240, 480, 720]), 24 * 60)
            busy = []
            for _ in range(rng.randrange(0, 7)):
                start = rng.randrange(0, 24 * 60)
                busy.append((start, rng.randrange(start + 1, 24 * 60 + 1)))
            rng.shuffle(busy)
            min_length = rng.choice([1, 2, 3, 5, 10, 15, 30, 45, 60, 90])
            with self.subTest(day=(day_start, day_end), busy=busy, min_length=min_length):
                self.assertEqual(
                    free_slots(day_start, day_end, busy, min_length),
                    _free_by_minute(day_start, day_end, busy, min_length),
                )


if __name__ == "__main__":
    unittest.main()
