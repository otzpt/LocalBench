"""Regression tests for slots.py.

The point of this file is not to prove the happy path works, but to pin the
*semantics* so a future edit is caught here instead of in production:

* off-by-one on touching intervals (merge must join (0,5) and (5,10)),
* the "minutes < 60" rule applying only after hours,
* clipping of busy intervals against the day bounds,
* the difference between ``>=`` and ``>`` for min_length,
* merge() being mandatory inside free_slots() (overlapping/unsorted input).

Several tests compare free_slots() against an independent brute-force
implementation (mark every busy minute, then find maximal free runs), so the
tests do not just restate slots.py's own algorithm.
"""
import random
import unittest

from slots import free_slots, merge, parse_duration


# ---------------------------------------------------------------------------
# parse_duration
# ---------------------------------------------------------------------------
class TestParseDurationValid(unittest.TestCase):
    def test_documented_examples(self):
        self.assertEqual(parse_duration("1h30m"), 90)
        self.assertEqual(parse_duration("2h"), 120)
        self.assertEqual(parse_duration("45m"), 45)

    def test_returns_plain_int(self):
        for text in ("1h30m", "2h", "45m", "0m"):
            value = parse_duration(text)
            self.assertIsInstance(value, int)
            self.assertNotIsInstance(value, bool)

    def test_zero_is_valid(self):
        self.assertEqual(parse_duration("0h"), 0)
        self.assertEqual(parse_duration("0m"), 0)
        self.assertEqual(parse_duration("0h0m"), 0)

    def test_minutes_may_exceed_60_when_there_are_no_hours(self):
        # The "< 60" rule only constrains the part *after* the hours.
        self.assertEqual(parse_duration("90m"), 90)
        self.assertEqual(parse_duration("1440m"), 1440)

    def test_minutes_just_below_the_limit(self):
        self.assertEqual(parse_duration("1h59m"), 119)
        self.assertEqual(parse_duration("0h59m"), 59)

    def test_zero_hours_with_minutes(self):
        self.assertEqual(parse_duration("0h45m"), 45)

    def test_leading_zeros_are_accepted(self):
        self.assertEqual(parse_duration("01h30m"), 90)
        self.assertEqual(parse_duration("0h00m"), 0)

    def test_no_upper_bound_on_the_value(self):
        # A full day, and beyond: there is no range validation.
        self.assertEqual(parse_duration("24h"), 1440)
        self.assertEqual(parse_duration("48h"), 2880)
        self.assertEqual(parse_duration("1000000m"), 1000000)

    def test_large_numbers_do_not_overflow(self):
        self.assertEqual(parse_duration("10" * 20 + "h"), 60 * int("10" * 20))


class TestParseDurationInvalid(unittest.TestCase):
    BAD = (
        # empty / whitespace only
        "",
        " ",
        "\t",
        # unit missing or misplaced
        "h",
        "m",
        "30",
        "90",
        "1h30",
        "30m1h",
        "h1m30",
        # stray whitespace or separators
        "1h 30m",
        " 1h30m",
        "1h30m ",
        "1h30m\t",
        "1h;30m",
        "1h,30m",
        "1h+30m",
        "1h30m+",
        # repeated units / unknown units
        "1h1h",
        "1h30m30m",
        "1h30m45s",
        "1e3m",
        # signs and fractions
        "-1h",
        "-30m",
        "1h-30m",
        "1.5h",
        "1,5h",
        # case sensitive
        "1H30M",
        "1H",
        "1h30M",
        # minutes >= 60 when hours are present
        "1h60m",
        "1h90m",
        "1h1000m",
        "0h60m",
    )

    def test_rejects_garbage(self):
        for text in self.BAD:
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)

    def test_error_message_is_not_empty(self):
        for text in ("", "banana", "1h60m"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError) as ctx:
                    parse_duration(text)
                self.assertTrue(str(ctx.exception))


# ---------------------------------------------------------------------------
# merge
# ---------------------------------------------------------------------------
class TestMerge(unittest.TestCase):
    def test_empty_input(self):
        self.assertEqual(merge([]), [])

    def test_single_interval(self):
        self.assertEqual(merge([(5, 10)]), [(5, 10)])

    def test_disjoint_intervals_are_kept(self):
        self.assertEqual(merge([(0, 5), (10, 15)]), [(0, 5), (10, 15)])

    def test_touching_intervals_are_joined(self):
        # (0,5) and (5,10) share the boundary 5 -> one interval, not two.
        self.assertEqual(merge([(0, 5), (5, 10)]), [(0, 10)])

    def test_touching_is_order_independent(self):
        self.assertEqual(merge([(5, 10), (0, 5)]), [(0, 10)])

    def test_gap_of_exactly_one_minute_is_not_joined(self):
        # Boundary of the "touching" rule: 5 < 6, so these stay apart.
        self.assertEqual(merge([(0, 5), (6, 10)]), [(0, 5), (6, 10)])

    def test_overlap(self):
        self.assertEqual(merge([(0, 10), (5, 15)]), [(0, 15)])

    def test_containment(self):
        self.assertEqual(merge([(0, 20), (5, 10)]), [(0, 20)])
        self.assertEqual(merge([(5, 10), (0, 20)]), [(0, 20)])

    def test_larger_end_wins_even_when_it_comes_second(self):
        # Catches an implementation that only extends with the *input* end.
        self.assertEqual(merge([(0, 5), (2, 20)]), [(0, 20)])

    def test_duplicates_collapse(self):
        self.assertEqual(merge([(3, 7), (3, 7), (3, 7)]), [(3, 7)])

    def test_unsorted_input_is_sorted(self):
        self.assertEqual(merge([(10, 12), (0, 1), (5, 7)]), [(0, 1), (5, 7), (10, 12)])

    def test_chained_overlaps_collapse_to_one(self):
        # Each interval overlaps only its neighbour; a greedy left-to-right scan
        # must still carry the running end forward.
        self.assertEqual(merge([(0, 5), (3, 9), (7, 12), (11, 15)]), [(0, 15)])

    def test_zero_length_intervals(self):
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        # A point touches nothing else here, so it stays separate.
        self.assertEqual(merge([(5, 5), (10, 20)]), [(5, 5), (10, 20)])
        self.assertEqual(merge([(10, 20), (5, 5)]), [(5, 5), (10, 20)])
        # A point inside an interval is absorbed.
        self.assertEqual(merge([(5, 5), (0, 10)]), [(0, 10)])

    def test_negative_endpoints(self):
        self.assertEqual(merge([(-10, -5), (-5, 0)]), [(-10, 0)])
        self.assertEqual(merge([(-10, 0), (0, 5)]), [(-10, 5)])

    def test_input_is_not_mutated(self):
        busy = [[0, 5], [3, 8], [20, 25]]
        snapshot = [list(item) for item in busy]
        out = merge(busy)
        self.assertEqual(busy, snapshot)
        self.assertEqual(out, [(0, 8), (20, 25)])
        self.assertTrue(all(isinstance(pair, tuple) for pair in out))

    def test_accepts_a_generator(self):
        self.assertEqual(merge(iter([(3, 4), (1, 2)])), [(1, 2), (3, 4)])

    def test_idempotent(self):
        data = [(0, 5), (3, 9), (20, 25), (-2, 1)]
        self.assertEqual(merge(merge(data)), merge(data))

    def test_result_is_sorted_and_never_touching(self):
        data = [(0, 5), (3, 9), (20, 25), (-2, 1), (6, 7), (25, 30)]
        out = merge(data)
        for (prev_start, prev_end), (next_start, next_end) in zip(out, out[1:]):
            self.assertLess(prev_start, next_start)
            self.assertLess(prev_end, next_start)


class TestMergeProperties(unittest.TestCase):
    """Randomised checks: the union of minutes must survive merging."""

    SEED = 20261227
    CASES = 400

    def covered_minutes(self, intervals):
        minutes = set()
        for start, end in intervals:
            minutes.update(range(start, end))
        return minutes

    def random_intervals(self, rng):
        count = rng.randint(0, 8)
        intervals = []
        for _ in range(count):
            start = rng.randint(-20, 60)
            end = rng.randint(start, 60)  # start <= end, the documented domain
            intervals.append((start, end))
        rng.shuffle(intervals)
        return intervals

    def test_union_of_minutes_is_preserved(self):
        rng = random.Random(self.SEED)
        for index in range(self.CASES):
            intervals = self.random_intervals(rng)
            with self.subTest(case=index, intervals=intervals):
                out = merge(intervals)
                self.assertEqual(self.covered_minutes(out), self.covered_minutes(intervals))

    def test_output_is_sorted_disjoint_and_minimal(self):
        rng = random.Random(self.SEED + 1)
        for index in range(self.CASES):
            intervals = self.random_intervals(rng)
            with self.subTest(case=index, intervals=intervals):
                out = merge(intervals)
                self.assertEqual(out, sorted(out))
                for (prev_start, prev_end), (next_start, _) in zip(out, out[1:]):
                    self.assertLess(prev_end, next_start)
                # Minimal: no two output intervals may be merged further.
                self.assertEqual(merge(out), out)


# ---------------------------------------------------------------------------
# free_slots
# ---------------------------------------------------------------------------
def reference_free_slots(day_start, day_end, busy, min_length):
    """Independent implementation: mark every busy minute, find maximal runs.

    Deliberately written without merge()/cursor logic so a bug in slots.py
    cannot hide behind the same mistake here.
    """
    if day_end < day_start:
        return []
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


class TestFreeSlots(unittest.TestCase):
    DAY = (9 * 60, 17 * 60)  # 09:00 - 17:00

    def test_whole_day_is_free(self):
        self.assertEqual(free_slots(*self.DAY, []), [self.DAY])

    def test_empty_day(self):
        self.assertEqual(free_slots(540, 540, []), [])

    def test_busy_fills_the_whole_day(self):
        self.assertEqual(free_slots(self.DAY[0], self.DAY[1], [self.DAY]), [])

    def test_busy_fills_the_day_even_when_split(self):
        self.assertEqual(free_slots(*self.DAY, [(540, 660), (660, 900), (900, 1020)]), [])

    def test_single_gap(self):
        self.assertEqual(free_slots(*self.DAY, [(540, 600), (700, 1020)]), [(600, 700)])

    def test_default_min_length_is_one(self):
        # A gap of exactly one minute must be kept (>= and not >).
        self.assertEqual(free_slots(0, 10, [(0, 5), (6, 10)]), [(5, 6)])

    def test_unsorted_and_overlapping_busy_needs_merge(self):
        # (10,12) sits inside (8,15). Without merge() the loop would visit
        # (10,12) first and emit a bogus slot (0,10) that overlaps busy time.
        self.assertEqual(free_slots(0, 20, [(10, 12), (8, 15)]), [(0, 8), (15, 20)])

    def test_contained_busy_interval(self):
        # Same shape without merge(): after busy ends at 20 the cursor would be
        # pushed back to 12 and the trailing gap would be reported twice, as
        # [(0, 8), (12, 20)] -- a slot that sits inside the busy interval.
        self.assertEqual(free_slots(0, 20, [(8, 20), (10, 12)]), [(0, 8)])

    def test_busy_outside_the_day_is_ignored(self):
        self.assertEqual(free_slots(*self.DAY, [(300, 400), (1100, 1200)]), [self.DAY])

    def test_busy_overlapping_both_edges(self):
        self.assertEqual(free_slots(*self.DAY, [(0, 600), (900, 2000)]), [(600, 900)])

    def test_busy_only_on_one_edge(self):
        self.assertEqual(free_slots(*self.DAY, [(0, 600)]), [(600, 1020)])
        self.assertEqual(free_slots(*self.DAY, [(900, 2000)]), [(540, 900)])

    def test_busy_starting_before_and_ending_inside(self):
        self.assertEqual(free_slots(0, 20, [(-30, 10)]), [(10, 20)])

    def test_zero_length_busy_does_not_split_the_day(self):
        self.assertEqual(free_slots(0, 60, [(30, 30)]), [(0, 60)])

    def test_zero_length_busy_at_the_edge(self):
        self.assertEqual(free_slots(0, 60, [(0, 0), (60, 60)]), [(0, 60)])

    def test_touching_busy_intervals_leave_no_gap(self):
        self.assertEqual(free_slots(0, 20, [(0, 5), (5, 10), (10, 15)]), [(15, 20)])

    def test_min_length_filters_short_gaps(self):
        busy = [(0, 10), (12, 20), (22, 40)]
        self.assertEqual(free_slots(0, 40, busy), [(10, 12), (20, 22)])
        self.assertEqual(free_slots(0, 40, busy, min_length=3), [])

    def test_min_length_boundary_is_inclusive(self):
        busy = [(0, 10), (12, 40)]
        self.assertEqual(free_slots(0, 40, busy, min_length=2), [(10, 12)])
        self.assertEqual(free_slots(0, 40, busy, min_length=3), [])

    def test_min_length_larger_than_the_day(self):
        self.assertEqual(free_slots(0, 10, [], min_length=11), [])

    def test_min_length_applies_to_the_trailing_gap_too(self):
        # Gaps: (5,8) is 3 minutes, the trailing (23,25) is 2 minutes.
        self.assertEqual(free_slots(0, 25, [(0, 5), (8, 23)], min_length=2),
                         [(5, 8), (23, 25)])
        self.assertEqual(free_slots(0, 25, [(0, 5), (8, 23)], min_length=3),
                         [(5, 8)])

    def test_trailing_gap_of_one_minute_is_kept(self):
        self.assertEqual(free_slots(0, 40, [(0, 39)]), [(39, 40)])

    def test_inverted_day_returns_nothing(self):
        self.assertEqual(free_slots(17 * 60, 9 * 60, [(600, 700)]), [])
        self.assertEqual(free_slots(540, 540, [(500, 600)]), [])

    def test_busy_input_is_not_mutated(self):
        busy = [[10, 12], [8, 15], [30, 40]]
        snapshot = [list(item) for item in busy]
        free_slots(0, 50, busy)
        self.assertEqual(busy, snapshot)

    def test_accepts_a_generator(self):
        self.assertEqual(free_slots(0, 20, iter([(10, 12), (8, 15)])), [(0, 8), (15, 20)])

    def test_result_slots_are_well_formed(self):
        day_start, day_end = self.DAY
        busy = [(500, 600), (610, 620), (700, 1200), (100, 200)]
        slots = free_slots(day_start, day_end, busy, min_length=3)
        self.assertEqual(slots, sorted(slots))
        for start, end in slots:
            self.assertLessEqual(day_start, start)
            self.assertLess(start, end)
            self.assertLessEqual(end, day_end)
            self.assertGreaterEqual(end - start, 3)
        for (_, prev_end), (next_start, _) in zip(slots, slots[1:]):
            self.assertLess(prev_end, next_start)

    def test_no_free_slot_overlaps_busy_time(self):
        day_start, day_end = self.DAY
        busy = [(540, 600), (700, 800), (900, 1020)]
        for start, end in free_slots(day_start, day_end, busy):
            for busy_start, busy_end in busy:
                self.assertTrue(end <= busy_start or start >= busy_end,
                                 msg=f"slot {(start, end)} overlaps busy {(busy_start, busy_end)}")


class TestFreeSlotsAgainstReference(unittest.TestCase):
    """free_slots() must agree with a brute-force minute scan."""

    SEED = 987654321
    CASES = 500

    def test_matches_brute_force(self):
        rng = random.Random(self.SEED)
        for index in range(self.CASES):
            day_start = rng.randint(0, 200)
            day_end = day_start + rng.randint(0, 80)
            busy = []
            for _ in range(rng.randint(0, 6)):
                # Intervals may start before the day, end after it, overlap each
                # other, be unsorted, or be zero length.
                low = rng.randint(day_start - 15, day_end + 15)
                high = rng.randint(day_start - 15, day_end + 15)
                busy.append((min(low, high), max(low, high)))
            rng.shuffle(busy)
            min_length = rng.randint(1, 6)
            with self.subTest(case=index, day=(day_start, day_end),
                              busy=busy, min_length=min_length):
                self.assertEqual(
                    free_slots(day_start, day_end, busy, min_length),
                    reference_free_slots(day_start, day_end, busy, min_length),
                )

    def test_matches_brute_force_on_a_real_workday(self):
        rng = random.Random(self.SEED + 1)
        for index in range(200):
            day_start, day_end = 8 * 60, 18 * 60
            busy = []
            for _ in range(rng.randint(0, 8)):
                start = rng.randint(day_start - 60, day_end)
                end = rng.randint(start, day_end + 60)
                busy.append((start, end))
            rng.shuffle(busy)
            min_length = rng.randint(1, 30)
            with self.subTest(case=index, busy=busy, min_length=min_length):
                self.assertEqual(
                    free_slots(day_start, day_end, busy, min_length),
                    reference_free_slots(day_start, day_end, busy, min_length),
                )


# ---------------------------------------------------------------------------
# Current behaviour worth noticing (not necessarily desirable)
# ---------------------------------------------------------------------------
class TestCurrentBehaviourPins(unittest.TestCase):
    """These tests pin behaviour that a reader might consider a bug.

    They exist so that a change here is a deliberate, visible decision.
    """

    def test_min_length_zero_emits_degenerate_slots(self):
        # busy (9,12) inside day (9,13): the zero-length gap before it is
        # reported as a slot. With min_length=1 it is not.
        self.assertEqual(free_slots(9, 13, [(9, 12)], min_length=0), [(9, 9), (12, 13)])
        self.assertEqual(free_slots(9, 13, [(9, 12)], min_length=1), [(12, 13)])

    def test_reversed_busy_intervals_are_silently_ignored(self):
        # merge() keeps (12, 10) as-is and free_slots() drops it after clipping
        # (start >= end), so the day looks completely free. Documents the
        # assumption that every input interval satisfies start <= end.
        self.assertEqual(free_slots(0, 20, [(12, 10)]), [(0, 20)])
        self.assertEqual(merge([(12, 10)]), [(12, 10)])

    def test_parse_duration_is_case_sensitive(self):
        with self.assertRaises(ValueError):
            parse_duration("1H30M")


if __name__ == "__main__":
    unittest.main()
