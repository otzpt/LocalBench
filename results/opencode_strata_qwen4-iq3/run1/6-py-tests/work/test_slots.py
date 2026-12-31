"""Regression tests for slots.py (unittest).

Goal: catch future breakage, not just happy-path cases. Two layers:

1. Explicit edge cases pinning the documented behaviour: touching intervals,
   clamping at day boundaries, the 'minutes after hours must be < 60' rule,
   min_length inclusivity, input immutability, zero-length intervals.
2. Randomised property tests comparing merge() / free_slots() against an
   independent minute-by-minute reference implementation, with a fixed seed
   so failures are reproducible.
"""
import random
import unittest

from slots import free_slots, merge, parse_duration


# ---------------------------------------------------------------------------
# Independent reference implementations (deliberately naive, minute-based).
# ---------------------------------------------------------------------------

def reference_merge(intervals):
    """Union of covered minutes, returned as maximal runs. Only valid for
    non-empty intervals (start < end)."""
    covered = set()
    for start, end in intervals:
        covered.update(range(start, end))
    if not covered:
        return []
    points = sorted(covered)
    runs = []
    run_start = prev = points[0]
    for point in points[1:]:
        if point == prev + 1:
            prev = point
        else:
            runs.append((run_start, prev + 1))
            run_start = prev = point
    runs.append((run_start, prev + 1))
    return runs


def reference_free_slots(day_start, day_end, busy, min_length):
    """Mark every busy minute inside the day, then collect maximal free runs
    of at least min_length minutes."""
    busy_minutes = set()
    for start, end in busy:
        busy_minutes.update(range(max(start, day_start), min(end, day_end)))
    gaps = []
    run_start = None
    for minute in range(day_start, day_end):
        if minute in busy_minutes:
            if run_start is not None and minute - run_start >= min_length:
                gaps.append((run_start, minute))
            run_start = None
        elif run_start is None:
            run_start = minute
    if run_start is not None and day_end - run_start >= min_length:
        gaps.append((run_start, day_end))
    return gaps


class TestParseDuration(unittest.TestCase):
    def test_documented_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_returns_int(self):
        self.assertIsInstance(parse_duration("1h"), int)

    def test_hours_only(self):
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("24h"), 1440)
        self.assertEqual(parse_duration("1000h"), 60000)

    def test_minutes_only(self):
        # The '< 60 minutes' rule applies only to minutes AFTER hours,
        # so a bare minutes value may be 60 or more.
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("60m"), 60)
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("23h59m"), 1439)

    def test_zero_hours_still_counts_as_hours(self):
        self.assertEqual(parse_duration("0h45m"), 45)
        self.assertEqual(parse_duration("1h0m"), 60)
        self.assertEqual(parse_duration("0h0m"), 0)
        # '0h' is present, so the minutes rule applies:
        with self.assertRaises(ValueError):
            parse_duration("0h60m")

    def test_padded_numbers(self):
        self.assertEqual(parse_duration("01h05m"), 65)
        self.assertEqual(parse_duration("00h00m"), 0)

    def test_minutes_after_hours_must_be_below_60(self):
        for text in ("1h60m", "1h61m", "2h99m", "23h60m"):
            with self.assertRaises(ValueError, msg=text):
                parse_duration(text)

    def test_empty_string(self):
        with self.assertRaises(ValueError):
            parse_duration("")

    def test_invalid_formats(self):
        for text in ("h", "m", "hm", "abc", "1.5h", "1h30", "30", "-1h",
                     "1h 30m", " 1h30m", "1h30m ", "1H30M", "1s",
                     "1h30m45s", "h1", "+1h", "1h-30m", "1,5h", "1h30m\n"):
            with self.assertRaises(ValueError, msg=text):
                parse_duration(text)

    def test_random_valid_durations(self):
        rng = random.Random(20240530)
        for _ in range(200):
            hours = rng.randint(0, 999)
            minutes = rng.randint(0, 59)
            kind = rng.random()
            if kind < 0.5:
                text, expected = f"{hours}h{minutes}m", hours * 60 + minutes
            elif kind < 0.75:
                text, expected = f"{hours}h", hours * 60
            else:
                text, expected = f"{minutes}m", minutes
            self.assertEqual(parse_duration(text), expected)


class TestMerge(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single(self):
        self.assertEqual(merge([(3, 5)]), [(3, 5)])

    def test_result_sorted_regardless_of_input_order(self):
        data = [(10, 12), (0, 2), (5, 7)]
        self.assertEqual(merge(data), [(0, 2), (5, 7), (10, 12)])

    def test_overlapping_merged(self):
        self.assertEqual(merge([(0, 10), (5, 15)]), [(0, 15)])

    def test_touching_merged(self):
        # (1,2) and (2,3) touch: must become one interval. A '<' instead of
        # '<=' in merge() breaks this.
        self.assertEqual(merge([(1, 2), (2, 3)]), [(1, 3)])
        self.assertEqual(merge([(2, 3), (1, 2)]), [(1, 3)])  # unsorted too

    def test_gap_of_one_minute_not_merged(self):
        # A '<=' instead of '<' would wrongly merge these.
        self.assertEqual(merge([(1, 2), (3, 4)]), [(1, 2), (3, 4)])

    def test_containment(self):
        self.assertEqual(merge([(1, 10), (2, 3), (4, 5)]), [(1, 10)])
        self.assertEqual(merge([(1, 10), (0, 100)]), [(0, 100)])

    def test_duplicates(self):
        self.assertEqual(merge([(1, 2), (1, 2)]), [(1, 2)])

    def test_chain(self):
        self.assertEqual(merge([(0, 2), (2, 4), (4, 6), (10, 12)]),
                         [(0, 6), (10, 12)])

    def test_zero_length_intervals(self):
        # Documents current behaviour: kept as-is unless they overlap or
        # touch another interval.
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        self.assertEqual(merge([(1, 2), (2, 2)]), [(1, 2)])
        self.assertEqual(merge([(2, 2), (1, 2)]), [(1, 2)])

    def test_input_not_mutated(self):
        data = [(5, 6), (0, 2), (2, 4)]
        snapshot = list(data)
        merge(data)
        self.assertEqual(data, snapshot)

    def test_accepts_lists(self):
        self.assertEqual(merge([[3, 5], [1, 2]]), [(1, 2), (3, 5)])

    def test_random_against_reference(self):
        rng = random.Random(7)
        for _ in range(300):
            intervals = []
            for _ in range(rng.randint(0, 12)):
                start = rng.randint(-5, 30)
                end = rng.randint(start + 1, 40)  # non-empty only
                intervals.append((start, end))
            snapshot = list(intervals)
            result = merge(intervals)
            self.assertEqual(intervals, snapshot)  # input untouched
            self.assertEqual(result, reference_merge(intervals))
            # Invariants: sorted, strictly separated (touching would have been
            # merged), and no empty intervals in the output.
            for (a, b), (c, d) in zip(result, result[1:]):
                self.assertLess(b, c)
                self.assertLess(a, b)


class TestFreeSlots(unittest.TestCase):
    def test_no_busy_whole_day_is_free(self):
        self.assertEqual(free_slots(0, 100, []), [(0, 100)])

    def test_busy_splitting_day(self):
        self.assertEqual(free_slots(0, 100, [(20, 30), (60, 70)]),
                         [(0, 20), (30, 60), (70, 100)])

    def test_unsorted_busy(self):
        self.assertEqual(free_slots(0, 100, [(60, 70), (20, 30)]),
                         [(0, 20), (30, 60), (70, 100)])

    def test_busy_at_both_edges_leaves_no_gap(self):
        self.assertEqual(free_slots(0, 100, [(0, 100)]), [])

    def test_busy_touching_edges(self):
        self.assertEqual(free_slots(0, 100, [(0, 20), (20, 100)]), [])

    def test_busy_entirely_before_day(self):
        self.assertEqual(free_slots(90, 100, [(0, 50)]), [(90, 100)])

    def test_busy_entirely_after_day(self):
        self.assertEqual(free_slots(0, 100, [(150, 200)]), [(0, 100)])

    def test_busy_outside_both_sides_does_not_move_day(self):
        # Catches the classic bug of moving the cursor to the end of an
        # interval that lies outside the day: that would produce (50, 100).
        self.assertEqual(free_slots(90, 100, [(0, 50), (150, 200)]), [(90, 100)])

    def test_busy_sticking_out_on_the_left_is_clamped(self):
        self.assertEqual(free_slots(90, 100, [(50, 95)]), [(95, 100)])

    def test_busy_sticking_out_on_the_right_is_clamped(self):
        self.assertEqual(free_slots(0, 100, [(80, 150)]), [(0, 80)])

    def test_busy_covering_the_whole_day(self):
        self.assertEqual(free_slots(0, 100, [(-50, 150)]), [])

    def test_busy_sticking_out_both_sides(self):
        self.assertEqual(free_slots(50, 150, [(0, 60), (140, 200)]), [(60, 140)])

    def test_busy_starts_exactly_at_day_start(self):
        self.assertEqual(free_slots(0, 100, [(0, 20)]), [(20, 100)])

    def test_empty_busy_interval_is_ignored(self):
        self.assertEqual(free_slots(0, 100, [(50, 50)]), [(0, 100)])

    def test_min_length_default_is_1(self):
        self.assertEqual(free_slots(0, 10, [(5, 6)]), [(0, 5), (6, 10)])

    def test_min_length_is_inclusive(self):
        # A gap exactly min_length long is kept...
        self.assertEqual(free_slots(0, 100, [(0, 20)], min_length=80), [(20, 100)])
        # ...one minute shorter is dropped.
        self.assertEqual(free_slots(0, 100, [(0, 20)], min_length=81), [])

    def test_min_length_drops_short_gaps_only(self):
        busy = [(10, 20), (30, 40), (60, 70)]
        self.assertEqual(free_slots(0, 100, busy),
                         [(0, 10), (20, 30), (40, 60), (70, 100)])
        self.assertEqual(free_slots(0, 100, busy, min_length=15),
                         [(40, 60), (70, 100)])

    def test_min_length_larger_than_day(self):
        self.assertEqual(free_slots(0, 10, [(5, 6)], min_length=11), [])

    def test_busy_intervals_touching_form_one_block(self):
        # (10,30) and (30,50) touch and merge; the gap after them is kept.
        self.assertEqual(free_slots(0, 100, [(10, 30), (30, 50)], min_length=20),
                         [(50, 100)])

    def test_input_not_mutated(self):
        busy = [(60, 70), (20, 30)]
        snapshot = list(busy)
        free_slots(0, 100, busy)
        self.assertEqual(busy, snapshot)

    def test_random_against_reference(self):
        rng = random.Random(99)
        for case in range(300):
            day_start = rng.randint(0, 50)
            day_end = day_start + rng.randint(0, 80)
            busy = []
            for _ in range(rng.randint(0, 10)):
                start = rng.randint(-10, day_end + 10)
                end = rng.randint(start, day_end + 20)  # may be empty or long
                busy.append((start, end))
            snapshot = list(busy)
            for min_length in (1, rng.randint(1, 10)):
                result = free_slots(day_start, day_end, busy, min_length)
                self.assertEqual(busy, snapshot)  # input untouched
                self.assertEqual(
                    result,
                    reference_free_slots(day_start, day_end, busy, min_length),
                    msg=f"case {case}: day=({day_start},{day_end}) busy={busy} "
                        f"min_length={min_length}",
                )
                # Invariants: inside the day, sorted, separated, long enough.
                for start, end in result:
                    self.assertGreaterEqual(start, day_start)
                    self.assertLessEqual(end, day_end)
                    self.assertGreaterEqual(end - start, min_length)
                for (_, prev_end), (next_start, _) in zip(result, result[1:]):
                    self.assertLess(prev_end, next_start)


if __name__ == "__main__":
    unittest.main()