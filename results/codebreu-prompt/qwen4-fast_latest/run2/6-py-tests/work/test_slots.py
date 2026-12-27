"""Characterization tests for slots.py.

These tests pin down the current behaviour of every function, including edge
cases and a few deliberate quirks, so that future changes which alter the
behaviour are caught. Where a test documents a quirk rather than an obvious
contract, it is marked with a comment.
"""
import random
import unittest

from slots import parse_duration, merge, free_slots


class TestParseDurationAccepted(unittest.TestCase):
    def test_documented_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_hours_only(self):
        self.assertEqual(parse_duration("1h"), 60)
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("100h"), 6000)

    def test_minutes_only(self):
        self.assertEqual(parse_duration("0m"), 0)
        # Quirk (current behaviour): the '< 60' rule only applies to minutes
        # that follow hours; a bare minutes value is unrestricted.
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)

    def test_both_parts(self):
        self.assertEqual(parse_duration("0h0m"), 0)
        self.assertEqual(parse_duration("0h30m"), 30)
        self.assertEqual(parse_duration("1h59m"), 119)  # largest valid minutes part
        self.assertEqual(parse_duration("01h01m"), 61)  # leading zeros are fine

    def test_zero_forms(self):
        self.assertEqual(parse_duration("00h00m"), 0)


class TestParseDurationRejected(unittest.TestCase):
    def test_bad_inputs_raise_value_error(self):
        bad = [
            "",            # empty string
            "h", "m",      # unit without digits
            "30",          # digits without unit
            "1h30",        # missing 'm'
            "h30m",        # missing hours digits
            "1h30m1h",     # trailing junk
            "1h60m",       # minutes >= 60 after hours
            "2h60m",
            "0h60m",       # hours part present but zero still triggers the check
            " 1h", "1h ",  # whitespace
            "1H30M",       # case sensitive
            "-1h",         # negative
            "1.5h",        # fractional
            "\n1h", "1h\n",
        ]
        for text in bad:
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_unicode_digits_are_accepted(self):
        # Quirk (current behaviour): \d matches Unicode decimal digits and
        # int() parses them, so non-ASCII digit strings are accepted.
        self.assertEqual(parse_duration("١h"), 60)


class TestMerge(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(5, 6)]), [(5, 6)])

    def test_sorts_unsorted_input(self):
        self.assertEqual(merge([(5, 6), (1, 2)]), [(1, 2), (5, 6)])

    def test_disjoint_unchanged(self):
        self.assertEqual(merge([(1, 2), (5, 6), (9, 10)]), [(1, 2), (5, 6), (9, 10)])

    def test_overlapping(self):
        self.assertEqual(merge([(1, 5), (2, 3)]), [(1, 5)])

    def test_contained(self):
        self.assertEqual(merge([(1, 10), (2, 3)]), [(1, 10)])

    def test_touching_intervals_merge(self):
        # 'touch' means end == start; they must be joined
        self.assertEqual(merge([(1, 2), (2, 3)]), [(1, 3)])

    def test_chain_of_touching_intervals(self):
        self.assertEqual(merge([(1, 2), (2, 3), (3, 4)]), [(1, 4)])

    def test_duplicates(self):
        self.assertEqual(merge([(1, 2), (1, 2)]), [(1, 2)])

    def test_zero_length_intervals(self):
        # zero-length intervals are kept on their own, absorbed when touching
        self.assertEqual(merge([(2, 2)]), [(2, 2)])
        self.assertEqual(merge([(2, 2), (1, 3)]), [(1, 3)])
        self.assertEqual(merge([(0, 0), (0, 5)]), [(0, 5)])

    def test_negative_values(self):
        self.assertEqual(merge([(-2, 0), (0, 3)]), [(-2, 3)])       # touching at 0
        self.assertEqual(merge([(-5, -1), (0, 2)]), [(-5, -1), (0, 2)])  # gap at -1..0

    def test_mixed_overlaps(self):
        self.assertEqual(
            merge([(0, 10), (5, 15), (20, 30), (25, 40), (50, 60)]),
            [(0, 15), (20, 40), (50, 60)],
        )

    def test_does_not_mutate_input(self):
        intervals = [(5, 6), (1, 2), (1, 2)]
        snapshot = list(intervals)
        result = merge(intervals)
        self.assertEqual(intervals, snapshot)   # input list order untouched
        self.assertIsNot(result, intervals)     # result is a new list


class TestFreeSlots(unittest.TestCase):
    DAY = (0, 600)  # 10 hours, in minutes since midnight

    def test_empty_busy(self):
        self.assertEqual(free_slots(*self.DAY, []), [(0, 600)])

    def test_single_busy_block(self):
        self.assertEqual(free_slots(*self.DAY, [(100, 200)]), [(0, 100), (200, 600)])

    def test_busy_outside_day_is_ignored(self):
        self.assertEqual(free_slots(*self.DAY, [(700, 800)]), [(0, 600)])
        self.assertEqual(free_slots(*self.DAY, [(-100, -50)]), [(0, 600)])

    def test_busy_extending_past_day_is_clamped(self):
        self.assertEqual(free_slots(*self.DAY, [(-100, 50), (500, 700)]), [(50, 500)])

    def test_busy_covering_whole_day(self):
        self.assertEqual(free_slots(*self.DAY, [(0, 600)]), [])
        self.assertEqual(free_slots(*self.DAY, [(-100, 700)]), [])

    def test_unsorted_busy(self):
        self.assertEqual(
            free_slots(*self.DAY, [(300, 400), (100, 200)]),
            [(0, 100), (200, 300), (400, 600)],
        )

    def test_overlapping_busy(self):
        self.assertEqual(free_slots(*self.DAY, [(100, 300), (200, 400)]), [(0, 100), (400, 600)])

    def test_touching_busy(self):
        self.assertEqual(free_slots(*self.DAY, [(100, 200), (200, 300)]), [(0, 100), (300, 600)])

    def test_zero_length_busy_ignored(self):
        self.assertEqual(free_slots(*self.DAY, [(200, 200)]), [(0, 600)])

    def test_inverted_busy_ignored(self):
        # Quirk (current behaviour): intervals with start > end cover nothing.
        self.assertEqual(free_slots(*self.DAY, [(300, 100)]), [(0, 600)])

    def test_empty_day(self):
        self.assertEqual(free_slots(100, 100, []), [])
        self.assertEqual(free_slots(100, 100, [(0, 200)]), [])

    def test_min_length_default_is_one(self):
        # 1-minute gaps are kept by default
        self.assertEqual(free_slots(0, 10, [(1, 2)]), [(0, 1), (2, 10)])
        # ... and dropped when min_length is larger
        self.assertEqual(free_slots(0, 10, [(1, 2)], min_length=2), [(2, 10)])

    def test_min_length_boundary(self):
        busy = [(99, 200), (300, 400)]
        # gaps: (0, 99) len 99, (200, 300) len 100, (400, 600) len 200
        self.assertEqual(free_slots(0, 600, busy, min_length=100), [(200, 300), (400, 600)])
        self.assertEqual(free_slots(0, 600, busy, min_length=99), [(0, 99), (200, 300), (400, 600)])

    def test_min_length_excludes_everything(self):
        self.assertEqual(free_slots(0, 600, [(100, 200)], min_length=601), [])

    def test_min_length_zero_quirk(self):
        # Quirk (current behaviour): with min_length=0, zero-length slots are
        # emitted at the boundaries of a fully busy day.
        self.assertEqual(free_slots(0, 600, [(0, 600)], min_length=0), [(0, 0), (600, 600)])
        # with an empty busy list the whole day is still one slot
        self.assertEqual(free_slots(0, 600, [], min_length=0), [(0, 600)])

    def test_does_not_mutate_busy(self):
        busy = [(300, 400), (100, 200)]
        snapshot = list(busy)
        free_slots(*self.DAY, busy)
        self.assertEqual(busy, snapshot)


class TestFreeSlotsBruteForce(unittest.TestCase):
    """Cross-check free_slots against an independent minute-by-minute reference.

    The reference marks every minute of the day as busy or free by brute force
    and collects maximal free runs, which is a completely different algorithm
    from the interval sweep in slots.py.
    """

    def test_matches_minute_by_minute_reference(self):
        rng = random.Random(20261227)
        for _ in range(300):
            day_start = 0
            day_end = rng.randint(1, 300)
            min_length = rng.randint(1, 5)

            busy = []
            for _ in range(rng.randint(0, 8)):
                a = rng.randint(-50, day_end + 50)
                b = a + rng.randint(-20, 100)  # can be inverted or zero-length
                busy.append((a, b))
            rng.shuffle(busy)

            # reference: mark covered minutes, collect maximal free runs
            covered = [False] * day_end
            for s, e in busy:
                s, e = max(s, day_start), min(e, day_end)
                for t in range(s, e):
                    covered[t] = True

            expected = []
            t = day_start
            while t < day_end:
                if not covered[t]:
                    start = t
                    while t < day_end and not covered[t]:
                        t += 1
                    if t - start >= min_length:
                        expected.append((start, t))
                else:
                    t += 1

            with self.subTest(busy=busy, day=(day_start, day_end), min_length=min_length):
                self.assertEqual(free_slots(day_start, day_end, busy, min_length), expected)


if __name__ == "__main__":
    unittest.main()