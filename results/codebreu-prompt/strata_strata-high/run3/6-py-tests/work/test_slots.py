"""Tests for slots.py.

These pin down behavior that is easy to break accidentally: boundary
conditions (touching intervals, gaps exactly min_length), input mutation,
sorting dependencies, and the regex/check interaction in parse_duration.
"""
import unittest

from slots import parse_duration, merge, free_slots


class ParseDurationTests(unittest.TestCase):
    def test_basic_formats(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_zero(self):
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("0h0m"), 0)

    def test_minutes_only_may_exceed_59(self):
        # The "< 60" rule only applies when hours are present.
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("150m"), 150)

    def test_minutes_boundary_with_hours(self):
        self.assertEqual(parse_duration("1h59m"), 119)
        for bad in ("1h60m", "2h61m", "0h60m"):
            with self.subTest(bad=bad):
                with self.assertRaises(ValueError):
                    parse_duration(bad)

    def test_empty_string_raises(self):
        # The regex alone matches "" (both parts optional); the explicit
        # emptiness check must stay, otherwise this would return 0.
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_invalid_formats(self):
        bad_inputs = [
            "30",        # missing unit
            "1h30",      # missing unit on the minutes part
            "m",         # unit without digits
            "h",
            "1h2h",      # hours twice
            " 1h30m",    # leading whitespace
            "1h30m ",    # trailing whitespace
            "1H30M",     # uppercase
            "-5m",       # negative
            "+5m",
            "1.5h",      # floats
            "h1",
            "1h 30m",    # inner space
            "abc",
        ]
        for bad in bad_inputs:
            with self.subTest(bad=bad):
                with self.assertRaises(ValueError):
                    parse_duration(bad)

    def test_returns_int(self):
        self.assertIsInstance(parse_duration("1h"), int)
        self.assertIsInstance(parse_duration("30m"), int)

    def test_large_values(self):
        self.assertEqual(parse_duration("24h"), 1440)
        self.assertEqual(parse_duration("100h30m"), 6030)


class MergeTests(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single(self):
        self.assertEqual(merge([(3, 7)]), [(3, 7)])

    def test_disjoint_stay_separate(self):
        self.assertEqual(merge([(0, 1), (5, 6)]), [(0, 1), (5, 6)])

    def test_unsorted_input_is_sorted(self):
        self.assertEqual(
            merge([(10, 20), (0, 5), (25, 30)]),
            [(0, 5), (10, 20), (25, 30)],
        )

    def test_overlapping(self):
        self.assertEqual(merge([(0, 10), (5, 15)]), [(0, 15)])

    def test_touching_is_merged(self):
        # A future change of <= to < here would split touching intervals.
        self.assertEqual(merge([(0, 10), (10, 20)]), [(0, 20)])

    def test_nested(self):
        self.assertEqual(merge([(0, 100), (10, 20)]), [(0, 100)])
        self.assertEqual(merge([(10, 20), (0, 100)]), [(0, 100)])

    def test_chain_merge(self):
        # Each interval only overlaps the running result, not the original
        # neighbors; catches merges that only compare against one side.
        self.assertEqual(merge([(0, 5), (3, 8), (6, 12), (11, 20)]), [(0, 20)])

    def test_duplicates(self):
        self.assertEqual(merge([(0, 10), (0, 10)]), [(0, 10)])

    def test_input_list_not_modified(self):
        intervals = [(10, 20), (0, 5), (4, 6)]
        snapshot = list(intervals)
        merge(intervals)
        self.assertEqual(intervals, snapshot)

    def test_result_is_a_new_list(self):
        intervals = [(0, 5)]
        result = merge(intervals)
        self.assertIsNot(result, intervals)

    def test_accepts_any_iterable(self):
        self.assertEqual(merge(iter([(2, 4), (0, 3)])), [(0, 4)])


class FreeSlotsTests(unittest.TestCase):
    def test_no_busy(self):
        self.assertEqual(free_slots(0, 600, []), [(0, 600)])

    def test_min_length_on_whole_day(self):
        self.assertEqual(free_slots(0, 600, [], min_length=600), [(0, 600)])
        self.assertEqual(free_slots(0, 600, [], min_length=601), [])

    def test_empty_day(self):
        self.assertEqual(free_slots(300, 300, []), [])

    def test_busy_covering_whole_day(self):
        self.assertEqual(free_slots(540, 1020, [(480, 1080)]), [])

    def test_busy_clipped_at_day_edges(self):
        self.assertEqual(
            free_slots(540, 1020, [(0, 600), (1000, 1440)]),
            [(600, 1000)],
        )

    def test_busy_fully_outside_day(self):
        self.assertEqual(
            free_slots(540, 1020, [(0, 300), (1100, 1300)]),
            [(540, 1020)],
        )

    def test_busy_touching_day_start(self):
        self.assertEqual(free_slots(0, 600, [(0, 300)]), [(300, 600)])

    def test_busy_touching_day_end(self):
        self.assertEqual(free_slots(0, 600, [(300, 600)]), [(0, 300)])

    def test_multiple_gaps(self):
        self.assertEqual(
            free_slots(0, 300, [(60, 120), (180, 240)]),
            [(0, 60), (120, 180), (240, 300)],
        )

    def test_gap_exactly_min_length_is_included(self):
        # The comparison is >=, not >.
        self.assertEqual(
            free_slots(0, 100, [(50, 100)], min_length=50),
            [(0, 50)],
        )

    def test_gap_one_minute_below_min_length_is_excluded(self):
        self.assertEqual(free_slots(0, 100, [(49, 100)], min_length=50), [])

    def test_default_min_length(self):
        self.assertEqual(free_slots(0, 10, [(5, 9)]), [(0, 5), (9, 10)])

    def test_unsorted_overlapping_busy(self):
        # free_slots relies on merge() sorting; without it, overlapping
        # input in the wrong order produces wrong, overlapping slots.
        self.assertEqual(
            free_slots(0, 300, [(150, 200), (0, 50)]),
            [(50, 150), (200, 300)],
        )

    def test_touching_busy_intervals_leave_no_gap(self):
        self.assertEqual(free_slots(0, 200, [(0, 100), (100, 200)]), [])

    def test_busy_merged_and_clipped_together(self):
        # Two overlapping intervals that both cross day_start.
        self.assertEqual(
            free_slots(600, 1080, [(300, 660), (630, 700)]),
            [(700, 1080)],
        )

    def test_workday_example(self):
        # 9am-5pm; an 8-9am meeting ends exactly at day_start (clipped to
        # nothing), leaving a 30-min gap before the 9:30-10:30 meeting.
        self.assertEqual(
            free_slots(540, 1020, [(480, 540), (570, 630)]),
            [(540, 570), (630, 1020)],
        )

    def test_short_gap_dropped_by_min_length(self):
        # Same setup, but a 60-min minimum drops the 30-min morning gap.
        self.assertEqual(
            free_slots(540, 1020, [(480, 540), (570, 630)], min_length=60),
            [(630, 1020)],
        )

    def test_result_is_sorted_and_disjoint(self):
        busy = [(500, 550), (100, 200), (800, 850), (300, 400)]
        result = free_slots(0, 1000, busy)
        self.assertEqual(
            result,
            [(0, 100), (200, 300), (400, 500), (550, 800), (850, 1000)],
        )
        for (_, end1), (start2, _) in zip(result, result[1:]):
            self.assertLess(end1, start2)

    def test_busy_list_not_modified(self):
        busy = [(100, 200), (0, 50)]
        snapshot = list(busy)
        free_slots(0, 300, busy)
        self.assertEqual(busy, snapshot)

    def test_accepts_any_iterable(self):
        self.assertEqual(free_slots(0, 300, iter([(60, 120)])), [(0, 60), (120, 300)])


if __name__ == "__main__":
    unittest.main()