"""Tests for slots.py. Covers edge cases and invariants, not just happy paths."""
import unittest

from slots import free_slots, merge, parse_duration


class TestParseDuration(unittest.TestCase):
    def test_plain_minutes(self):
        self.assertEqual(parse_duration("45m"), 45)

    def test_plain_hours(self):
        self.assertEqual(parse_duration("2h"), 120)

    def test_hours_and_minutes(self):
        self.assertEqual(parse_duration("1h30m"), 90)

    def test_minutes_only_can_exceed_60(self):
        # The <60 check only applies when hours are present alongside minutes.
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("60m"), 60)

    def test_zero_minutes_with_hours_allowed(self):
        self.assertEqual(parse_duration("2h0m"), 120)

    def test_zero_values(self):
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("0h0m"), 0)

    def test_boundary_minutes_59(self):
        self.assertEqual(parse_duration("1h59m"), 119)

    def test_empty_string_raises(self):
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_minutes_60_with_hours_raises(self):
        with self.assertRaises(ValueError):
            parse_duration("1h60m")

    def test_minutes_61_with_hours_raises(self):
        with self.assertRaises(ValueError):
            parse_duration("1h61m")

    def test_bare_units_raise(self):
        for bad in ("h", "m", "1h2h", "30", "1h 30m", "1.5h", "abc", "1h30s", "-1h", "1h-30m"):
            with self.subTest(bad=bad):
                with self.assertRaises(ValueError):
                    parse_duration(bad)

    def test_large_values(self):
        self.assertEqual(parse_duration("24h"), 1440)
        self.assertEqual(parse_duration("23h59m"), 1439)


class TestMerge(unittest.TestCase):
    def test_empty_input(self):
        self.assertEqual(merge([]), [])

    def test_sorts_unsorted_input(self):
        self.assertEqual(merge([(3, 5), (1, 2)]), [(1, 2), (3, 5)])

    def test_overlapping_intervals_are_joined(self):
        self.assertEqual(merge([(1, 10), (5, 15)]), [(1, 15)])

    def test_touching_intervals_are_joined(self):
        # end == next start counts as touching, not a gap.
        self.assertEqual(merge([(1, 5), (5, 9)]), [(1, 9)])

    def test_containment(self):
        self.assertEqual(merge([(1, 20), (5, 6)]), [(1, 20)])

    def test_duplicates(self):
        self.assertEqual(merge([(2, 4), (2, 4)]), [(2, 4)])

    def test_disjoint_stay_separate(self):
        self.assertEqual(merge([(1, 2), (4, 5)]), [(1, 2), (4, 5)])

    def test_input_list_not_mutated(self):
        busy = [(3, 5), (1, 2)]
        merge(busy)
        self.assertEqual(busy, [(3, 5), (1, 2)])

    def test_single_interval(self):
        self.assertEqual(merge([(7, 9)]), [(7, 9)])

    def test_result_is_sorted(self):
        result = merge([(10, 12), (1, 3), (5, 7)])
        self.assertEqual(result, [(1, 3), (5, 7), (10, 12)])


class TestFreeSlots(unittest.TestCase):
    DAY = (0, 1440)

    def test_no_busy_intervals(self):
        self.assertEqual(free_slots(*self.DAY, busy=[]), [(0, 1440)])

    def test_busy_in_the_middle(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(300, 400)]), [(0, 300), (400, 1440)])

    def test_busy_at_day_edges(self):
        self.assertEqual(
            free_slots(*self.DAY, busy=[(0, 120), (1300, 1440)]),
            [(120, 1300)],
        )

    def test_busy_whole_day(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(0, 1440)]), [])

    def test_busy_outside_window_ignored(self):
        # Entirely before and after the window: clipped away, day stays fully free.
        self.assertEqual(free_slots(60, 120, busy=[(0, 30), (200, 300)]), [(60, 120)])

    def test_busy_partially_past_day_end_is_clipped(self):
        self.assertEqual(free_slots(60, 120, busy=[(100, 500)]), [(60, 100)])

    def test_busy_partially_before_day_start_is_clipped(self):
        self.assertEqual(free_slots(60, 120, busy=[(-100, 80)]), [(80, 120)])

    def test_empty_busy_interval_is_skipped(self):
        # start == end contributes no occupancy.
        self.assertEqual(free_slots(*self.DAY, busy=[(300, 300)]), [(0, 1440)])

    def test_overlapping_busy_intervals(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(100, 200), (150, 300)]), [(0, 100), (300, 1440)])

    def test_touching_busy_intervals(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(100, 200), (200, 300)]), [(0, 100), (300, 1440)])

    def test_min_length_filters_short_gaps(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(60, 70), (75, 80)], min_length=10), [(0, 60), (80, 1440)])

    def test_min_length_boundary_is_inclusive(self):
        # Gap exactly min_length is kept.
        self.assertEqual(free_slots(*self.DAY, busy=[(60, 70)], min_length=60), [(0, 60), (70, 1440)])

    def test_min_length_just_above_boundary_excludes(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(60, 70)], min_length=61), [(70, 1440)])

    def test_min_length_zero_keeps_every_gap(self):
        # A gap between busy intervals of length 0 would be kept only if merging failed;
        # after merging there is no zero-length gap, so only real gaps survive.
        self.assertEqual(free_slots(*self.DAY, busy=[(60, 70), (70, 80)], min_length=0), [(0, 60), (80, 1440)])

    def test_min_length_exceeds_day(self):
        self.assertEqual(free_slots(*self.DAY, busy=[], min_length=1441), [])

    def test_day_with_zero_length(self):
        self.assertEqual(free_slots(60, 60, busy=[]), [])

    def test_default_min_length_is_one(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(60, 70)]), [(0, 60), (70, 1440)])

    def test_multiple_busy_intervals_many_gaps(self):
        self.assertEqual(
            free_slots(0, 100, busy=[(10, 20), (30, 40), (50, 60)], min_length=5),
            [(0, 10), (20, 30), (40, 50), (60, 100)],
        )

    def test_busy_input_not_mutated(self):
        busy = [(300, 400), (100, 200)]
        free_slots(*self.DAY, busy=busy)
        self.assertEqual(busy, [(300, 400), (100, 200)])

    def test_result_is_sorted_and_disjoint(self):
        result = free_slots(*self.DAY, busy=[(300, 400), (100, 200), (900, 1000)])
        self.assertEqual(result, [(0, 100), (200, 300), (400, 900), (1000, 1440)])
        # Invariant: results sorted, disjoint, and ordered.
        for (s1, e1), (s2, e2) in zip(result, result[1:]):
            self.assertLessEqual(e1, s2)

    def test_unsorted_busy_input(self):
        self.assertEqual(free_slots(*self.DAY, busy=[(900, 1000), (100, 200)]), [(0, 100), (200, 900), (1000, 1440)])

    def test_busy_fully_inside_window_multiple_merges(self):
        # Chain of overlapping intervals must collapse to one busy block.
        self.assertEqual(
            free_slots(*self.DAY, busy=[(100, 200), (150, 300), (250, 400)]),
            [(0, 100), (400, 1440)],
        )


if __name__ == "__main__":
    unittest.main()