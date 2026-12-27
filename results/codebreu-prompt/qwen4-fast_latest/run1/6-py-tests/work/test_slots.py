"""Tests for slots.py.

Expected values pin the current behaviour, including off-by-one boundaries:
touching intervals, gaps of exactly min_length, the "minutes after hours
must be below 60" rule, and clamping of busy intervals at the day edges.
Randomised cases compare against an independent minute-by-minute reference.
"""
import random
import unittest

from slots import free_slots, merge, parse_duration


class TestParseDuration(unittest.TestCase):
    def test_documented_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_zero_variants(self):
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("0h0m"), 0)
        self.assertEqual(parse_duration("00h00m"), 0)

    def test_leading_zeros_and_big_values(self):
        self.assertEqual(parse_duration("007h"), 420)
        self.assertEqual(parse_duration("000h030m"), 30)
        self.assertEqual(parse_duration("999999999999h"), 999999999999 * 60)
        self.assertEqual(parse_duration("999999999999m"), 999999999999)

    def test_minutes_without_hours_have_no_cap(self):
        # the docstring only caps minutes that follow an hours component
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("500m"), 500)

    def test_minutes_after_hours_must_be_below_60(self):
        for text in ("1h60m", "1h61m", "0h60m", "1h3600m", "2h99m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_minutes_just_below_cap_accepted(self):
        self.assertEqual(parse_duration("1h59m"), 119)

    def test_empty_string_raises(self):
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_anything_else_raises(self):
        for text in ("30", "h", "m", "hh", "mm", "hm", "1h30", "30m1h",
                     "1h30m5s", "1.5h", "+1h", "-1h", "1 h30m", " 1h30m",
                     "1H30M", "1h-30m", "1h30m\n"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)


class TestMerge(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single(self):
        self.assertEqual(merge([(5, 10)]), [(5, 10)])

    def test_sorts_unsorted_input(self):
        self.assertEqual(merge([(120, 180), (0, 60)]), [(0, 60), (120, 180)])

    def test_does_not_mutate_input(self):
        original = [(120, 180), (0, 60), (30, 45)]
        merge(original)
        self.assertEqual(original, [(120, 180), (0, 60), (30, 45)])

    def test_touching_intervals_merge(self):
        self.assertEqual(merge([(0, 60), (60, 120)]), [(0, 120)])

    def test_one_minute_gap_does_not_merge(self):
        self.assertEqual(merge([(0, 60), (61, 120)]), [(0, 60), (61, 120)])

    def test_overlap_merges(self):
        self.assertEqual(merge([(0, 120), (60, 180)]), [(0, 180)])

    def test_contained_interval_absorbed(self):
        self.assertEqual(merge([(0, 120), (10, 20)]), [(0, 120)])
        self.assertEqual(merge([(10, 20), (0, 120)]), [(0, 120)])

    def test_duplicates(self):
        self.assertEqual(merge([(0, 60), (0, 60), (0, 60)]), [(0, 60)])

    def test_transitive_chain(self):
        self.assertEqual(merge([(0, 10), (5, 20), (15, 30), (25, 40)]), [(0, 40)])

    def test_long_chain_of_overlaps(self):
        intervals = [(i, i + 2) for i in range(1000)]
        self.assertEqual(merge(intervals), [(0, 1001)])

    def test_generator_input(self):
        self.assertEqual(merge(iter([(60, 120), (0, 60)])), [(0, 120)])

    def test_result_is_new_list_of_tuples(self):
        result = merge([(0, 60)])
        self.assertIsInstance(result, list)
        self.assertIsInstance(result[0], tuple)

    def test_random_union_preserved(self):
        rng = random.Random(1234)
        for _ in range(200):
            intervals = []
            for _ in range(rng.randint(0, 30)):
                a = rng.randint(0, 500)
                b = a + rng.randint(0, 200)
                intervals.append((a, b))
            original = list(intervals)
            result = merge(intervals)
            # input untouched
            self.assertEqual(intervals, original)
            # result sorted, disjoint, with at least one minute between entries
            for (s1, e1), (s2, _e2) in zip(result, result[1:]):
                self.assertLess(e1, s2)
            # union of covered minutes identical to the input's
            self.assertEqual(self._minutes(result), self._minutes(original))
            self.assertLessEqual(len(result), len(original))

    @staticmethod
    def _minutes(intervals):
        covered = set()
        for s, e in intervals:
            covered.update(range(s, e))
        return covered


class TestFreeSlots(unittest.TestCase):
    def test_no_busy_returns_whole_day(self):
        self.assertEqual(free_slots(0, 1440, []), [(0, 1440)])

    def test_busy_covers_whole_day(self):
        self.assertEqual(free_slots(0, 1440, [(0, 1440)]), [])

    def test_busy_entirely_outside_day_ignored(self):
        # a busy block ending before day_start must not shift the day window
        self.assertEqual(free_slots(540, 1080, [(0, 480)]), [(540, 1080)])
        # a busy block starting after day_end must not extend past it
        self.assertEqual(free_slots(540, 1080, [(1200, 1300)]), [(540, 1080)])
        self.assertEqual(free_slots(540, 1080, [(0, 480), (1200, 1300)]),
                         [(540, 1080)])

    def test_busy_partially_outside_day_clamped(self):
        # busy starts before the day
        self.assertEqual(free_slots(540, 1080, [(480, 600)]), [(600, 1080)])
        # busy ends after the day
        self.assertEqual(free_slots(540, 1080, [(1000, 1200)]), [(540, 1000)])
        # busy spans the whole day
        self.assertEqual(free_slots(540, 1080, [(0, 1440)]), [])

    def test_busy_on_day_boundaries(self):
        self.assertEqual(free_slots(0, 600, [(0, 60), (540, 600)]), [(60, 540)])

    def test_touching_busy_merged(self):
        self.assertEqual(free_slots(0, 600, [(60, 120), (120, 180)]),
                         [(0, 60), (180, 600)])

    def test_overlapping_busy(self):
        self.assertEqual(free_slots(0, 600, [(60, 180), (120, 240)]),
                         [(0, 60), (240, 600)])

    def test_unsorted_busy(self):
        self.assertEqual(free_slots(0, 600, [(300, 360), (60, 120)]),
                         [(0, 60), (120, 300), (360, 600)])

    def test_duplicate_busy(self):
        self.assertEqual(free_slots(0, 600, [(60, 120), (60, 120)]),
                         [(0, 60), (120, 600)])

    def test_min_length_boundary_included(self):
        # gaps are exactly 100, 100 and 200 minutes; all qualify at 100
        busy = [(100, 200), (300, 400)]
        self.assertEqual(free_slots(0, 600, busy, min_length=100),
                         [(0, 100), (200, 300), (400, 600)])

    def test_min_length_one_minute_too_large_excludes(self):
        busy = [(100, 200), (300, 400)]
        self.assertEqual(free_slots(0, 600, busy, min_length=101), [(400, 600)])

    def test_min_length_larger_than_day(self):
        self.assertEqual(free_slots(0, 600, [(100, 200)], min_length=601), [])

    def test_min_length_default_is_one(self):
        # a 1-minute gap must survive with the default min_length
        self.assertEqual(free_slots(0, 10, [(5, 9)]), [(0, 5), (9, 10)])

    def test_empty_day(self):
        self.assertEqual(free_slots(600, 600, []), [])
        self.assertEqual(free_slots(600, 600, [(0, 1440)]), [])

    def test_does_not_mutate_busy(self):
        busy = [(300, 360), (60, 120)]
        original = list(busy)
        free_slots(0, 600, busy)
        self.assertEqual(busy, original)

    def test_random_matches_minute_reference(self):
        rng = random.Random(4321)
        for _ in range(200):
            day_start = rng.randint(0, 600)
            day_end = day_start + rng.randint(0, 600)
            busy = []
            for _ in range(rng.randint(0, 8)):
                s = rng.randint(day_start - 100, day_end + 100)
                e = s + rng.randint(0, 300)
                busy.append((s, e))
            min_length = rng.randint(1, 50)
            self.assertEqual(free_slots(day_start, day_end, busy, min_length),
                             self._reference(day_start, day_end, busy, min_length))

    @staticmethod
    def _reference(day_start, day_end, busy, min_length):
        """Independent minute-by-minute computation of the free slots."""
        covered = set()
        for s, e in busy:
            covered.update(range(max(s, day_start), min(e, day_end)))
        runs = []
        for minute in range(day_start, day_end):
            if minute in covered:
                continue
            if runs and minute == runs[-1][1]:
                runs[-1] = (runs[-1][0], minute + 1)
            else:
                runs.append((minute, minute + 1))
        return [run for run in runs if run[1] - run[0] >= min_length]


if __name__ == "__main__":
    unittest.main()
