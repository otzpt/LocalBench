"""Regression tests for slots.py.

Goal: pin down the documented behaviour AND the tricky edges, so that any
future change that breaks them is caught:

- parse_duration: format strictness, the "< 60 minutes after hours" rule,
  minutes-only values above 60, empty/invalid input.
- merge: touching vs overlapping vs contained intervals, sorting, input
  immutability, arbitrary iterables.
- free_slots: clamping of busy intervals at the day boundaries, min_length
  boundary conditions (exactly min_length kept, min_length - 1 dropped),
  zero-length intervals, unsorted/overlapping input, input immutability.
- A randomized cross-check of free_slots against a minute-by-minute
  reference implementation, with a fixed seed so it is deterministic.

Run with: python -m unittest test_slots -v
"""

import random
import unittest

from slots import free_slots, merge, parse_duration

# 09:00 and 17:00, in minutes since midnight.
DAY_START = 9 * 60
DAY_END = 17 * 60


class ParseDurationTests(unittest.TestCase):
    def test_docstring_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_returns_int(self):
        for text in ("1h30m", "2h", "45m", "0h"):
            with self.subTest(text=text):
                self.assertIsInstance(parse_duration(text), int)

    def test_hours_only(self):
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("1h"), 60)
        self.assertEqual(parse_duration("24h"), 1440)
        self.assertEqual(parse_duration("1000h"), 60000)

    def test_minutes_only(self):
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("59m"), 59)
        self.assertEqual(parse_duration("60m"), 60)

    def test_minutes_only_may_exceed_60(self):
        # The "< 60" rule applies only to minutes that FOLLOW an hours part.
        # "90m" alone is valid and equals 90 minutes.
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("1h59m"), 119)

    def test_minutes_after_hours_must_be_below_60(self):
        for text in ("1h60m", "1h61m", "1h120m", "2h99m", "0h60m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_empty_string_raises(self):
        # The regex alone would match "" (both parts optional); the explicit
        # `not text` check must not be removed.
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_invalid_strings_raise_value_error(self):
        for text in (
            "h", "m", "30", "1.5h", "1h30", "30m1h", "1h30m45s",
            "1 h30m", "+1h", "-1h", "1h30m ", " 1h30m", "h30m",
            "1hh", "1h30mm", "1h-30m", "abc",
        ):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_order_is_strict_hours_then_minutes(self):
        # "30m1h" must NOT be accepted just because both parts are present.
        with self.assertRaises(ValueError):
            parse_duration("30m1h")

    def test_large_but_valid(self):
        self.assertEqual(parse_duration("47h59m"), 47 * 60 + 59)


class MergeTests(unittest.TestCase):
    def test_empty_input(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(3, 7)]), [(3, 7)])

    def test_disjoint_intervals_stay_separate(self):
        self.assertEqual(merge([(1, 2), (5, 6)]), [(1, 2), (5, 6)])

    def test_unsorted_input_is_sorted(self):
        self.assertEqual(merge([(5, 6), (1, 2), (3, 4)]), [(1, 2), (3, 4), (5, 6)])

    def test_touching_intervals_are_merged(self):
        # start == previous end must merge ("touch" counts as overlap).
        self.assertEqual(merge([(1, 2), (2, 3)]), [(1, 3)])

    def test_chain_of_touching_intervals(self):
        self.assertEqual(merge([(1, 2), (2, 3), (3, 4)]), [(1, 4)])

    def test_overlap(self):
        self.assertEqual(merge([(1, 5), (3, 8)]), [(1, 8)])

    def test_contained_interval(self):
        self.assertEqual(merge([(1, 10), (2, 3)]), [(1, 10)])
        self.assertEqual(merge([(2, 8), (1, 10)]), [(1, 10)])

    def test_overlap_on_both_sides(self):
        self.assertEqual(merge([(2, 4), (1, 5), (3, 6)]), [(1, 6)])

    def test_duplicates_collapse(self):
        self.assertEqual(merge([(1, 2), (1, 2)]), [(1, 2)])

    def test_gap_of_one_minute_is_not_merged(self):
        self.assertEqual(merge([(1, 2), (3, 4)]), [(1, 2), (3, 4)])

    def test_zero_length_intervals(self):
        # Zero-length intervals follow the same touch/overlap rules.
        self.assertEqual(merge([(5, 7), (5, 5)]), [(5, 7)])
        self.assertEqual(merge([(3, 5), (5, 5)]), [(3, 5)])
        self.assertEqual(merge([(1, 2), (5, 5)]), [(1, 2), (5, 5)])

    def test_input_is_not_modified(self):
        busy = [(5, 6), (1, 2), (3, 4)]
        original = list(busy)
        result = merge(busy)
        self.assertEqual(busy, original)  # order and contents untouched
        self.assertIsNot(result, busy)  # result is a new list
        for interval in result:
            self.assertIsInstance(interval, tuple)

    def test_accepts_any_iterable(self):
        # merge must not require a list (e.g. no .sort() on the input).
        self.assertEqual(merge(iter([(2, 3), (1, 2)])), [(1, 3)])
        self.assertEqual(merge(((2, 3), (1, 2))), [(1, 3)])


class FreeSlotsTests(unittest.TestCase):
    def test_no_busy_means_whole_day_is_free(self):
        self.assertEqual(free_slots(DAY_START, DAY_END, []), [(DAY_START, DAY_END)])

    def test_single_gap_in_the_middle(self):
        busy = [(10 * 60, 11 * 60)]
        self.assertEqual(
            free_slots(DAY_START, DAY_END, busy),
            [(DAY_START, 10 * 60), (11 * 60, DAY_END)],
        )

    def test_busy_covers_whole_day(self):
        self.assertEqual(free_slots(DAY_START, DAY_END, [(0, 24 * 60)]), [])
        self.assertEqual(free_slots(DAY_START, DAY_END, [(DAY_START, DAY_END)]), [])

    def test_busy_partially_before_day_start_is_clamped(self):
        # A meeting starting before 09:00 must not create a slot before 09:00,
        # and must not shift the first free slot earlier either.
        busy = [(0, 9 * 60 + 30)]
        self.assertEqual(free_slots(DAY_START, DAY_END, busy), [(9 * 60 + 30, DAY_END)])

    def test_busy_partially_after_day_end_is_clamped(self):
        busy = [(16 * 60 + 30, 24 * 60)]
        self.assertEqual(free_slots(DAY_START, DAY_END, busy), [(DAY_START, 16 * 60 + 30)])

    def test_busy_on_both_edges(self):
        busy = [(0, 9 * 60 + 30), (16 * 60 + 30, 24 * 60)]
        self.assertEqual(free_slots(DAY_START, DAY_END, busy), [(9 * 60 + 30, 16 * 60 + 30)])

    def test_busy_entirely_outside_the_day_is_ignored(self):
        self.assertEqual(
            free_slots(DAY_START, DAY_END, [(0, 8 * 60)]), [(DAY_START, DAY_END)]
        )
        self.assertEqual(
            free_slots(DAY_START, DAY_END, [(18 * 60, 24 * 60)]), [(DAY_START, DAY_END)]
        )
        self.assertEqual(
            free_slots(DAY_START, DAY_END, [(0, 8 * 60), (18 * 60, 24 * 60)]),
            [(DAY_START, DAY_END)],
        )

    def test_unsorted_busy_input(self):
        busy = [(11 * 60, 12 * 60), (9 * 60 + 30, 10 * 60), (13 * 60, 14 * 60)]
        self.assertEqual(
            free_slots(DAY_START, DAY_END, busy),
            [
                (DAY_START, 9 * 60 + 30),
                (10 * 60, 11 * 60),
                (12 * 60, 13 * 60),
                (14 * 60, DAY_END),
            ],
        )

    def test_overlapping_busy_is_merged_before_gaps_are_computed(self):
        # Containment: without merge() the cursor would end up at 11:00
        # instead of 15:00 and the tail gap would be wrong.
        busy = [(9 * 60, 15 * 60), (10 * 60, 11 * 60)]
        self.assertEqual(
            free_slots(DAY_START, DAY_END, busy), [(15 * 60, DAY_END)]
        )

    def test_touching_busy_intervals_create_no_zero_length_slots(self):
        busy = [(9 * 60, 10 * 60), (10 * 60, 11 * 60)]
        self.assertEqual(free_slots(DAY_START, DAY_END, busy), [(11 * 60, DAY_END)])

    def test_zero_length_busy_is_ignored(self):
        # An empty interval blocks nothing and must not crash.
        self.assertEqual(
            free_slots(DAY_START, DAY_END, [(10 * 60, 10 * 60)]), [(DAY_START, DAY_END)]
        )

    def test_min_length_default_is_one(self):
        # A gap of exactly 1 minute is kept...
        self.assertEqual(
            free_slots(DAY_START, DAY_END, [(DAY_START + 1, DAY_END)]),
            [(DAY_START, DAY_START + 1)],
        )
        # ...a gap of 0 minutes is not.
        self.assertEqual(free_slots(DAY_START, DAY_END, [(DAY_START, DAY_END)]), [])

    def test_min_length_exact_boundary_is_included(self):
        # Gaps are exactly 30, 30 and 0 minutes.
        busy = [(DAY_START + 30, DAY_START + 60), (DAY_START + 90, DAY_END)]
        self.assertEqual(
            free_slots(DAY_START, DAY_END, busy, min_length=30),
            [
                (DAY_START, DAY_START + 30),
                (DAY_START + 60, DAY_START + 90),
            ],
        )

    def test_min_length_filters_only_the_short_gaps(self):
        # Gaps are 30 and 45 minutes; with min_length=31 only the 45 survives.
        busy = [(DAY_START + 30, DAY_START + 60), (DAY_START + 105, DAY_END)]
        self.assertEqual(
            free_slots(DAY_START, DAY_END, busy, min_length=31),
            [(DAY_START + 60, DAY_START + 105)],
        )

    def test_min_length_larger_than_the_day_yields_nothing(self):
        self.assertEqual(free_slots(DAY_START, DAY_END, [], min_length=481), [])

    def test_busy_list_is_not_modified(self):
        busy = [(11 * 60, 12 * 60), (9 * 60 + 30, 10 * 60)]
        original = list(busy)
        free_slots(DAY_START, DAY_END, busy)
        self.assertEqual(busy, original)

    def test_slots_are_sorted_and_disjoint(self):
        busy = [(9 * 60 + 45, 10 * 60), (10 * 60 + 30, 12 * 60), (13 * 60, 13 * 60 + 15)]
        slots = free_slots(DAY_START, DAY_END, busy)
        for (s1, e1), (s2, e2) in zip(slots, slots[1:]):
            self.assertLess(e1, s2)  # strictly increasing, no overlaps/touching
        for start, end in slots:
            self.assertGreaterEqual(start, DAY_START)
            self.assertLessEqual(end, DAY_END)


def _reference_free(day_start, day_end, busy, min_length):
    """Minute-by-minute reference implementation, used to cross-check
    free_slots on random inputs. Only valid for min_length >= 1."""
    busy_minutes = set()
    for start, end in busy:
        for minute in range(max(start, day_start), min(end, day_end)):
            busy_minutes.add(minute)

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


class FreeSlotsRandomizedTests(unittest.TestCase):
    """Cross-check free_slots against the reference on random inputs.

    Fixed seed -> deterministic. Catches subtle bugs in clamping, cursor
    handling and merging that hand-written cases might miss.
    """

    def test_matches_reference_on_random_inputs(self):
        rng = random.Random(20261230)
        for case in range(500):
            day_start = rng.randrange(0, 20 * 60)
            day_end = day_start + rng.randrange(30, 8 * 60)
            min_length = rng.randrange(1, 61)

            busy = []
            for _ in range(rng.randrange(0, 7)):
                start = rng.randrange(0, 24 * 60)
                end = start + rng.randrange(0, 4 * 60)  # may be zero-length
                busy.append((start, end))
                if rng.random() < 0.5:
                    # Sometimes force an interval inside the day to exercise
                    # clamping and merging hard.
                    inner_start = rng.randrange(day_start, day_end)
                    inner_end = inner_start + rng.randrange(0, day_end - inner_start + 1)
                    busy.append((inner_start, inner_end))

            rng.shuffle(busy)
            with self.subTest(case=case):
                self.assertEqual(
                    free_slots(day_start, day_end, busy, min_length),
                    _reference_free(day_start, day_end, busy, min_length),
                )


if __name__ == "__main__":
    unittest.main()
