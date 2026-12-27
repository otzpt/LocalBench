"""Tests for slots.py.

These tests pin the current behaviour of the module -- including edge cases
and asymmetries -- so that any future change that alters behaviour is caught.
"""
import unittest

from slots import free_slots, merge, parse_duration


class TestParseDuration(unittest.TestCase):
    def test_docstring_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_single_component(self):
        self.assertEqual(parse_duration("1h"), 60)
        self.assertEqual(parse_duration("30m"), 30)

    def test_zero_components(self):
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("0h0m"), 0)
        self.assertEqual(parse_duration("1h0m"), 60)
        self.assertEqual(parse_duration("0h30m"), 30)

    def test_minutes_without_hours_are_not_range_checked(self):
        # The "below 60 minutes" restriction only applies when hours are present.
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)

    def test_large_values(self):
        self.assertEqual(parse_duration("100h"), 6000)
        self.assertEqual(parse_duration("23h59m"), 1439)
        self.assertEqual(parse_duration("24h"), 1440)

    def test_leading_zeros(self):
        self.assertEqual(parse_duration("01h30m"), 90)
        self.assertEqual(parse_duration("00h"), 0)

    def test_empty_string_raises(self):
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_missing_units_raise(self):
        for text in ("h", "m", "hm", "30", "1", "h30m", "1h30", "30m1h"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_wrong_format_raises(self):
        for text in (
            "1h30m30s",
            "1h2h",
            "1h 30m",
            " 1h30m",
            "1h30m ",
            "1.5h",
            "-1h",
            "+1h",
        ):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_case_sensitive(self):
        for text in ("1H30M", "1h30M", "45M", "2H"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_minutes_at_or_above_60_with_hours_raise(self):
        for text in ("1h60m", "1h90m", "2h120m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_zero_hours_still_triggers_minutes_check(self):
        # Pins current behaviour: the check tests whether the groups are
        # present, not their numeric value, and "0" is a truthy string.
        with self.assertRaises(ValueError):
            parse_duration("0h60m")


class TestMerge(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(3, 7)]), [(3, 7)])

    def test_disjoint_stays_sorted(self):
        self.assertEqual(merge([(1, 2), (4, 5)]), [(1, 2), (4, 5)])
        self.assertEqual(merge([(4, 5), (1, 2)]), [(1, 2), (4, 5)])

    def test_overlap(self):
        self.assertEqual(merge([(1, 5), (2, 3)]), [(1, 5)])
        self.assertEqual(merge([(2, 3), (1, 5)]), [(1, 5)])

    def test_touching_is_merged(self):
        self.assertEqual(merge([(1, 2), (2, 3)]), [(1, 3)])

    def test_nested(self):
        self.assertEqual(merge([(1, 10), (2, 3)]), [(1, 10)])

    def test_container_extends_end(self):
        self.assertEqual(merge([(1, 5), (2, 10)]), [(1, 10)])

    def test_chain(self):
        self.assertEqual(merge([(1, 2), (2, 3), (3, 4)]), [(1, 4)])

    def test_unsorted_overlapping(self):
        self.assertEqual(merge([(8, 10), (1, 9), (3, 4)]), [(1, 10)])

    def test_multiple_merges_keep_max_end(self):
        self.assertEqual(merge([(1, 10), (2, 3), (4, 20)]), [(1, 20)])

    def test_degenerate_intervals(self):
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        self.assertEqual(merge([(1, 1), (1, 1)]), [(1, 1)])
        # Zero-length intervals one minute apart do not touch.
        self.assertEqual(merge([(1, 1), (2, 2)]), [(1, 1), (2, 2)])
        self.assertEqual(merge([(1, 2), (2, 2)]), [(1, 2)])
        self.assertEqual(merge([(2, 2), (2, 3)]), [(2, 3)])
        self.assertEqual(merge([(2, 2), (2, 3), (3, 4)]), [(2, 4)])

    def test_input_not_mutated(self):
        intervals = [(3, 4), (1, 2), (2, 3)]
        snapshot = list(intervals)
        merge(intervals)
        self.assertEqual(intervals, snapshot)

    def test_result_is_sorted(self):
        result = merge([(5, 6), (1, 2), (3, 4)])
        self.assertEqual(result, [(1, 2), (3, 4), (5, 6)])
        starts = [start for start, _ in result]
        self.assertEqual(starts, sorted(starts))


class TestFreeSlots(unittest.TestCase):
    DAY = (480, 1080)  # 08:00-18:00

    def test_no_busy_gives_whole_day(self):
        self.assertEqual(free_slots(*self.DAY, busy=[]), [(480, 1080)])

    def test_busy_in_the_middle(self):
        self.assertEqual(free_slots(0, 600, [(120, 180)]), [(0, 120), (180, 600)])

    def test_busy_at_day_start(self):
        self.assertEqual(free_slots(480, 1080, [(480, 600)]), [(600, 1080)])

    def test_busy_at_day_end(self):
        self.assertEqual(free_slots(480, 1080, [(800, 1080)]), [(480, 800)])

    def test_busy_covers_whole_day(self):
        self.assertEqual(free_slots(480, 1080, [(480, 1080)]), [])
        self.assertEqual(free_slots(480, 1080, [(0, 1440)]), [])

    def test_busy_extending_past_day_start_is_clipped(self):
        self.assertEqual(free_slots(480, 1080, [(-100, 600)]), [(600, 1080)])

    def test_busy_extending_past_day_end_is_clipped(self):
        self.assertEqual(free_slots(480, 1080, [(700, 1500)]), [(480, 700)])

    def test_busy_entirely_outside_day(self):
        self.assertEqual(free_slots(480, 1080, [(1200, 1300)]), [(480, 1080)])
        self.assertEqual(free_slots(480, 1080, [(-200, -100)]), [(480, 1080)])
        self.assertEqual(
            free_slots(480, 1080, [(-200, -100), (1200, 1300)]), [(480, 1080)]
        )
        # Busy ending before the day starts is clipped away entirely.
        self.assertEqual(free_slots(480, 1080, [(300, 400)]), [(480, 1080)])

    def test_overlapping_busy_is_merged(self):
        self.assertEqual(free_slots(0, 100, [(60, 80), (50, 90)]), [(0, 50), (90, 100)])

    def test_touching_busy_is_merged(self):
        self.assertEqual(
            free_slots(480, 1080, [(600, 700), (700, 800)]), [(480, 600), (800, 1080)]
        )

    def test_touching_busy_merged_with_day_boundary(self):
        self.assertEqual(
            free_slots(480, 1080, [(480, 600), (600, 700)]), [(700, 1080)]
        )

    def test_unsorted_busy(self):
        # Sorted but not overlapping: three gaps.
        self.assertEqual(
            free_slots(0, 100, [(70, 90), (50, 60)]), [(0, 50), (60, 70), (90, 100)]
        )
        # Unsorted and overlapping: merged into one busy block.
        self.assertEqual(free_slots(0, 100, [(70, 90), (50, 80)]), [(0, 50), (90, 100)])

    def test_degenerate_busy_is_ignored(self):
        self.assertEqual(free_slots(0, 100, [(50, 50)]), [(0, 100)])

    def test_clipped_busy_with_trailing_gap(self):
        self.assertEqual(
            free_slots(480, 1080, [(500, 700), (900, 1100)]), [(480, 500), (700, 900)]
        )

    def test_multiple_gaps(self):
        self.assertEqual(
            free_slots(0, 1440, [(300, 400), (600, 700), (900, 1000)]),
            [(0, 300), (400, 600), (700, 900), (1000, 1440)],
        )

    def test_empty_day(self):
        self.assertEqual(free_slots(100, 100, []), [])
        self.assertEqual(free_slots(100, 100, [(50, 150)]), [])

    def test_min_length_filters_small_gaps(self):
        self.assertEqual(free_slots(0, 100, [(40, 50)], min_length=60), [])
        self.assertEqual(free_slots(0, 100, [(40, 50)], min_length=41), [(50, 100)])
        self.assertEqual(free_slots(0, 100, [(40, 50)], min_length=40), [(0, 40), (50, 100)])

    def test_min_length_also_filters_trailing_gap(self):
        self.assertEqual(free_slots(0, 10, [(5, 6)], min_length=5), [(0, 5)])

    def test_min_length_boundary_is_inclusive(self):
        self.assertEqual(free_slots(0, 100, [(50, 100)], min_length=50), [(0, 50)])
        self.assertEqual(free_slots(0, 100, [(50, 100)], min_length=51), [])

    def test_default_min_length_is_one(self):
        # Both gaps are exactly 1 minute long; a default of 2 would drop them.
        self.assertEqual(free_slots(0, 3, [(1, 2)]), [(0, 1), (2, 3)])

    def test_min_length_zero_keeps_zero_length_gaps(self):
        self.assertEqual(free_slots(0, 100, [(50, 60)], min_length=0), [(0, 50), (60, 100)])

    def test_min_length_zero_with_busy_at_day_start(self):
        # Pins current behaviour: a zero-length gap at the boundary is emitted.
        self.assertEqual(free_slots(0, 100, [(0, 50)], min_length=0), [(0, 0), (50, 100)])

    def test_min_length_larger_than_day(self):
        self.assertEqual(free_slots(0, 10, [], min_length=100), [])

    def test_input_not_mutated(self):
        busy = [(70, 90), (50, 60)]
        snapshot = list(busy)
        free_slots(0, 100, busy)
        self.assertEqual(busy, snapshot)

    def test_results_are_sorted_disjoint_and_within_the_day(self):
        cases = [
            (0, 600, [(120, 180), (300, 350)]),
            (480, 1080, [(300, 600), (900, 1100), (1200, 1300)]),
            (0, 1440, [(60, 90)]),
            (0, 100, [(60, 80), (50, 90), (95, 97)]),
        ]
        for day_start, day_end, busy in cases:
            with self.subTest(day=(day_start, day_end), busy=busy):
                result = free_slots(day_start, day_end, busy)
                starts = [start for start, _ in result]
                self.assertEqual(starts, sorted(starts))
                for start, end in result:
                    self.assertGreaterEqual(start, day_start)
                    self.assertLessEqual(end, day_end)
                    self.assertGreater(end, start)
                for (start1, end1), (start2, _) in zip(result, result[1:]):
                    self.assertLessEqual(end1, start2)


if __name__ == "__main__":
    unittest.main()