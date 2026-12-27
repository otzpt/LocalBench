"""Tests for slots.py: documented contract, edge cases and invariants.

Run with: python -m unittest test_slots -v
"""
import random
import unittest

from slots import free_slots, merge, parse_duration


def _covered_minutes(intervals):
    """Minutes covered by the intervals, treated as half-open [start, end)."""
    minutes = set()
    for start, end in intervals:
        minutes.update(range(start, end))
    return minutes


def _reference_free_slots(day_start, day_end, busy, min_length):
    """Oracle: walk the day minute by minute and collect maximal free runs."""
    busy_minutes = _covered_minutes(busy)
    slots = []
    minute = day_start
    while minute < day_end:
        if minute in busy_minutes:
            minute += 1
            continue
        run_start = minute
        while minute < day_end and minute not in busy_minutes:
            minute += 1
        if minute - run_start >= min_length:
            slots.append((run_start, minute))
    return slots


class TestParseDuration(unittest.TestCase):
    def test_docstring_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_component_combinations(self):
        cases = {
            "1h": 60,
            "1m": 1,
            "1h1m": 61,
            "1h59m": 119,
            "0h": 0,
            "0m": 0,
            "0h0m": 0,
            "10h": 600,
            "10h30m": 630,
            "00h00m": 0,
        }
        for text, expected in cases.items():
            with self.subTest(text=text):
                self.assertEqual(parse_duration(text), expected)

    def test_zero_hours_does_not_disable_the_minute_cap(self):
        # "0" is a truthy string, so the <60 rule still applies when hours are present.
        with self.assertRaises(ValueError):
            parse_duration("0h60m")
        self.assertEqual(parse_duration("0h59m"), 59)

    def test_minutes_without_hours_are_not_capped(self):
        # The <60 rule only applies to minutes that follow hours.
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("1000m"), 1000)

    def test_rejects_empty_and_whitespace(self):
        for text in ("", " ", "  ", "\t", "\n"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_rejects_units_out_of_order_or_repeated(self):
        for text in ("h", "m", "hm", "1h2h", "1m30h", "30m1h", "1h1h", "2m2m", "1h30m1h"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_rejects_minutes_at_or_above_sixty_after_hours(self):
        for text in ("1h60m", "1h61m", "2h60m", "0h60m", "1h999m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_rejects_garbage(self):
        for text in (
            "1.5h",
            "1h30",
            "1h30m45s",
            "+1h",
            "-1h",
            "1 H",
            "1h ",
            " 1h",
            "1h30m ",
            "one h",
            "1,5h",
            "1h;30m",
            "1h\n30m",
        ):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_units_are_case_sensitive(self):
        with self.assertRaises(ValueError):
            parse_duration("1H30M")

    def test_large_values(self):
        self.assertEqual(parse_duration("1000h"), 60000)
        self.assertEqual(parse_duration("100000h30m"), 6000030)

    def test_returns_an_int(self):
        self.assertIsInstance(parse_duration("1h30m"), int)


class TestMerge(unittest.TestCase):
    def test_empty_input(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(5, 10)]), [(5, 10)])

    def test_disjoint_intervals_are_kept(self):
        self.assertEqual(merge([(0, 10), (20, 30)]), [(0, 10), (20, 30)])

    def test_unsorted_input_is_sorted(self):
        self.assertEqual(merge([(20, 30), (0, 10)]), [(0, 10), (20, 30)])

    def test_overlapping_intervals_are_merged(self):
        self.assertEqual(merge([(0, 10), (5, 20)]), [(0, 20)])

    def test_touching_intervals_are_merged(self):
        self.assertEqual(merge([(0, 10), (10, 20)]), [(0, 20)])

    def test_one_minute_gap_is_not_merged(self):
        self.assertEqual(merge([(0, 10), (11, 20)]), [(0, 10), (11, 20)])

    def test_nested_interval_keeps_the_outer_bounds(self):
        self.assertEqual(merge([(0, 100), (10, 20)]), [(0, 100)])

    def test_contained_interval_with_smaller_end(self):
        self.assertEqual(merge([(0, 10), (2, 3)]), [(0, 10)])

    def test_chain_of_overlaps(self):
        self.assertEqual(merge([(0, 5), (3, 9), (8, 12), (20, 25)]), [(0, 12), (20, 25)])

    def test_touching_then_overlapping_chain(self):
        self.assertEqual(merge([(0, 10), (10, 15), (14, 20)]), [(0, 20)])

    def test_zero_length_intervals_are_preserved(self):
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        self.assertEqual(merge([(5, 5), (5, 5)]), [(5, 5)])
        self.assertEqual(merge([(0, 10), (5, 5)]), [(0, 10)])

    def test_negative_coordinates(self):
        self.assertEqual(merge([(-30, -20), (-25, -10)]), [(-30, -10)])

    def test_input_is_not_mutated(self):
        intervals = [(20, 30), (0, 10), (5, 12)]
        snapshot = list(intervals)
        result = merge(intervals)
        self.assertEqual(intervals, snapshot)
        self.assertIsNot(result, intervals)

    def test_list_input_is_not_mutated_and_output_is_tuples(self):
        intervals = [[20, 30], [0, 10]]
        merged = merge(intervals)
        self.assertEqual(intervals, [[20, 30], [0, 10]])
        self.assertEqual(merged, [(0, 10), (20, 30)])
        for interval in merged:
            self.assertIsInstance(interval, tuple)

    def test_accepts_any_iterable(self):
        self.assertEqual(merge(iter([(0, 10), (5, 20)])), [(0, 20)])
        self.assertEqual(merge(((0, 10), (5, 20))), [(0, 20)])

    def test_idempotent(self):
        intervals = [(0, 10), (5, 20), (30, 40), (35, 50)]
        once = merge(intervals)
        self.assertEqual(merge(once), once)


class TestFreeSlots(unittest.TestCase):
    def test_empty_busy_returns_the_whole_day(self):
        self.assertEqual(free_slots(0, 60, []), [(0, 60)])

    def test_default_min_length_is_one(self):
        self.assertEqual(free_slots(0, 60, [(30, 40)]), [(0, 30), (40, 60)])

    def test_busy_covering_the_whole_day(self):
        self.assertEqual(free_slots(0, 60, [(0, 60)]), [])

    def test_busy_beyond_both_bounds_is_clamped(self):
        self.assertEqual(free_slots(0, 60, [(-100, 100)]), [])

    def test_busy_beyond_one_bound_is_clamped(self):
        self.assertEqual(free_slots(0, 60, [(-100, 20), (40, 100)]), [(20, 40)])

    def test_busy_fully_outside_the_day(self):
        self.assertEqual(free_slots(0, 60, [(100, 200)]), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(-200, -100)]), [(0, 60)])

    def test_busy_outside_interleaved_with_busy_inside(self):
        self.assertEqual(
            free_slots(0, 60, [(-50, -10), (10, 20), (70, 80)]), [(0, 10), (20, 60)]
        )

    def test_zero_length_busy_is_ignored(self):
        self.assertEqual(free_slots(0, 60, [(30, 30)]), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(0, 60), (30, 30)]), [])

    def test_touching_busy_intervals_leave_no_gap(self):
        self.assertEqual(free_slots(0, 60, [(0, 20), (20, 40), (40, 60)]), [])

    def test_unsorted_and_overlapping_busy(self):
        self.assertEqual(
            free_slots(0, 60, [(40, 50), (10, 30), (25, 45)]), [(0, 10), (50, 60)]
        )

    def test_gap_exactly_min_length_is_included(self):
        self.assertEqual(free_slots(0, 60, [(20, 30)], min_length=20), [(0, 20), (30, 60)])

    def test_gap_shorter_than_min_length_is_dropped(self):
        self.assertEqual(free_slots(0, 60, [(15, 30)], min_length=20), [(30, 60)])

    def test_trailing_gap_exactly_min_length(self):
        self.assertEqual(free_slots(0, 60, [(0, 50)], min_length=10), [(50, 60)])
        self.assertEqual(free_slots(0, 60, [(0, 51)], min_length=10), [])

    def test_short_gap_between_busy_blocks_is_dropped(self):
        self.assertEqual(
            free_slots(0, 100, [(20, 30), (35, 60)], min_length=10), [(0, 20), (60, 100)]
        )

    def test_min_length_larger_than_the_day(self):
        self.assertEqual(free_slots(0, 60, [], min_length=61), [])
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=61), [])

    def test_empty_day(self):
        self.assertEqual(free_slots(60, 60, []), [])
        self.assertEqual(free_slots(60, 60, [(0, 100)]), [])

    def test_inverted_day_range_is_empty(self):
        self.assertEqual(free_slots(60, 0, []), [])

    def test_negative_day(self):
        self.assertEqual(free_slots(-60, 0, [(-40, -20)]), [(-60, -40), (-20, 0)])

    def test_busy_is_not_mutated(self):
        busy = [(40, 50), (10, 30)]
        snapshot = list(busy)
        free_slots(0, 60, busy)
        self.assertEqual(busy, snapshot)

    def test_returns_a_list_of_tuples(self):
        result = free_slots(0, 60, [(10, 20)])
        self.assertIsInstance(result, list)
        for slot in result:
            self.assertIsInstance(slot, tuple)

    def test_accepts_any_iterable(self):
        self.assertEqual(free_slots(0, 60, iter([(10, 20)])), [(0, 10), (20, 60)])

    def test_min_length_zero(self):
        self.assertEqual(free_slots(0, 60, [], min_length=0), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=0), [(0, 10), (20, 60)])


class TestMergeInvariants(unittest.TestCase):
    """Randomized checks: sorted, disjoint, same coverage, idempotent, no mutation."""

    CASES = 500
    SEED = 20260427

    def test_random_interval_sets(self):
        rng = random.Random(self.SEED)
        for _ in range(self.CASES):
            intervals = []
            for _ in range(rng.randint(0, 8)):
                start = rng.randint(-20, 40)
                intervals.append((start, start + rng.randint(0, 25)))
            snapshot = list(intervals)

            merged = merge(intervals)

            with self.subTest(intervals=intervals):
                self.assertEqual(intervals, snapshot, "merge mutated its input")
                for start, end in merged:
                    self.assertLessEqual(start, end)
                for (a_start, a_end), (b_start, _) in zip(merged, merged[1:]):
                    self.assertGreater(b_start, a_end, "merged intervals must not touch")
                self.assertEqual(
                    _covered_minutes(intervals),
                    _covered_minutes(merged),
                    "merge changed the covered minutes",
                )
                self.assertEqual(merge(merged), merged, "merge is not idempotent")


class TestFreeSlotsInvariants(unittest.TestCase):
    """Randomized checks against a minute-by-minute oracle."""

    CASES = 500
    SEED = 1234567

    def test_matches_the_oracle(self):
        rng = random.Random(self.SEED)
        for _ in range(self.CASES):
            day_start = rng.randint(-20, 20)
            day_end = day_start + rng.randint(0, 60)
            busy = []
            for _ in range(rng.randint(0, 6)):
                start = rng.randint(day_start - 20, day_end + 20)
                busy.append((start, start + rng.randint(0, 25)))
            min_length = rng.randint(1, 10)

            slots = free_slots(day_start, day_end, busy, min_length)

            with self.subTest(
                day_start=day_start, day_end=day_end, busy=busy, min_length=min_length
            ):
                self.assertEqual(slots, _reference_free_slots(day_start, day_end, busy, min_length))
                self.assertEqual(slots, sorted(slots))
                for start, end in slots:
                    self.assertGreaterEqual(start, day_start)
                    self.assertLessEqual(end, day_end)
                    self.assertGreaterEqual(end - start, min_length)
                for (_, prev_end), (next_start, _) in zip(slots, slots[1:]):
                    self.assertLess(prev_end, next_start, "slots must not overlap")

    def test_matches_the_oracle_with_messy_input(self):
        """Inverted, zero-length and duplicated intervals must not break anything."""
        rng = random.Random(self.SEED + 1)
        for _ in range(self.CASES):
            day_start = rng.randint(-10, 10)
            day_end = day_start + rng.randint(0, 40)
            busy = []
            for _ in range(rng.randint(0, 6)):
                start = rng.randint(day_start - 10, day_end + 10)
                end = rng.randint(day_start - 10, day_end + 10)
                busy.append((start, end))
            min_length = rng.randint(1, 5)

            slots = free_slots(day_start, day_end, busy, min_length)

            with self.subTest(
                day_start=day_start, day_end=day_end, busy=busy, min_length=min_length
            ):
                self.assertEqual(slots, _reference_free_slots(day_start, day_end, busy, min_length))
                self.assertEqual(slots, sorted(slots))
                for start, end in slots:
                    self.assertGreaterEqual(start, day_start)
                    self.assertLessEqual(end, day_end)
                    self.assertGreaterEqual(end - start, min_length)
                for (_, prev_end), (next_start, _) in zip(slots, slots[1:]):
                    self.assertLess(prev_end, next_start, "slots must not overlap")

    def test_min_length_zero_stays_well_formed(self):
        """min_length=0 can yield zero-length slots; they must still be sane."""
        rng = random.Random(self.SEED + 2)
        for _ in range(self.CASES):
            day_start = rng.randint(-10, 10)
            day_end = day_start + rng.randint(0, 40)
            busy = []
            for _ in range(rng.randint(0, 6)):
                start = rng.randint(day_start - 10, day_end + 10)
                busy.append((start, start + rng.randint(0, 25)))

            slots = free_slots(day_start, day_end, busy, min_length=0)

            with self.subTest(
                day_start=day_start, day_end=day_end, busy=busy
            ):
                self.assertEqual(slots, sorted(slots))
                for start, end in slots:
                    self.assertLessEqual(start, end)
                    self.assertGreaterEqual(start, day_start)
                    self.assertLessEqual(end, day_end)
                for (_, prev_end), (next_start, _) in zip(slots, slots[1:]):
                    self.assertLessEqual(prev_end, next_start, "slots must not overlap")


if __name__ == "__main__":
    unittest.main()