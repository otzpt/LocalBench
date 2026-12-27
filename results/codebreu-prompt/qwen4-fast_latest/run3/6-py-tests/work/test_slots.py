"""Testes de regressão para slots.py.

O contrato são os docstrings de slots.py. Estes testes fixam o
comportamento atual, incluindo fronteiras e casos extremos, para que
alterações futuras que os partam sejam apanhadas.
"""
import random
import unittest
from itertools import permutations

from slots import free_slots, merge, parse_duration


class TestParseDuration(unittest.TestCase):
    def test_docstring_examples(self):
        self.assertEqual(parse_duration('1h30m'), 90)
        self.assertEqual(parse_duration('2h'), 120)
        self.assertEqual(parse_duration('45m'), 45)

    def test_returns_int(self):
        self.assertIsInstance(parse_duration('1h'), int)

    def test_zero_forms(self):
        self.assertEqual(parse_duration('0h'), 0)
        self.assertEqual(parse_duration('0m'), 0)
        self.assertEqual(parse_duration('0h0m'), 0)
        self.assertEqual(parse_duration('00h00m'), 0)

    def test_minutes_only_not_subject_to_60_rule(self):
        # A regra "minutos < 60" só se aplica quando há horas;
        # '60m' sem horas é válido.
        self.assertEqual(parse_duration('59m'), 59)
        self.assertEqual(parse_duration('60m'), 60)
        self.assertEqual(parse_duration('90m'), 90)

    def test_minutes_after_hours_must_be_below_60(self):
        self.assertEqual(parse_duration('1h59m'), 119)  # fronteira: 59 passa
        for bad in ('1h60m', '1h61m', '1h120m', '0h60m', '00h60m'):
            with self.subTest(text=bad):
                with self.assertRaises(ValueError):
                    parse_duration(bad)

    def test_leading_zeros(self):
        self.assertEqual(parse_duration('01h05m'), 65)
        self.assertEqual(parse_duration('007h'), 420)

    def test_large_values(self):
        self.assertEqual(parse_duration('24h'), 1440)
        self.assertEqual(parse_duration('1000h30m'), 60030)

    def test_empty_string_raises(self):
        with self.assertRaises(ValueError):
            parse_duration('')

    def test_rejects_junk(self):
        bad = [
            ' ', '  ', 'abc', 'h', 'm', 'hm',
            '1h30',          # minutos sem unidade
            '30', '123',     # só número, sem h nem m
            '30m30h',        # ordem errada
            '1h2h3m', '1h30m5',
            '1H30M',         # maiúsculas não são aceites
            ' 1h30m', '1h30m ', '1h 30m',
            '-1h', '+1h', '1.5h',
            '1h30m\n', '\n1h30m',
        ]
        for text in bad:
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    parse_duration(text)


class TestMerge(unittest.TestCase):
    def test_empty(self):
        self.assertEqual(merge([]), [])

    def test_single(self):
        self.assertEqual(merge([(5, 10)]), [(5, 10)])

    def test_touching_merged(self):
        # Fronteira crítica: intervalos que se tocam (start == fim anterior)
        # têm de ser fundidos; um `<` em vez de `<=` parte isto.
        self.assertEqual(merge([(0, 10), (10, 20)]), [(0, 20)])

    def test_overlapping_merged(self):
        self.assertEqual(merge([(0, 20), (5, 30)]), [(0, 30)])

    def test_contained(self):
        self.assertEqual(merge([(0, 100), (10, 20)]), [(0, 100)])

    def test_duplicates(self):
        self.assertEqual(merge([(5, 10), (5, 10)]), [(5, 10)])

    def test_chain_of_touching(self):
        self.assertEqual(merge([(0, 5), (5, 10), (10, 15)]), [(0, 15)])

    def test_unsorted_input_is_sorted(self):
        self.assertEqual(merge([(10, 20), (0, 5), (5, 10)]), [(0, 20)])

    def test_negative_coordinates(self):
        self.assertEqual(merge([(-10, 0), (-5, 5), (5, 10)]), [(-10, 10)])

    def test_input_not_mutated(self):
        data = [(10, 20), (0, 5), (5, 10)]
        snapshot = list(data)
        merge(data)
        self.assertEqual(data, snapshot)

    def test_result_is_independent_of_input(self):
        data = [(0, 10)]
        out = merge(data)
        out.append((99, 99))
        self.assertEqual(len(data), 1)

    def test_returns_list_of_tuples(self):
        out = merge([(0, 10)])
        self.assertIsInstance(out, list)
        self.assertIsInstance(out[0], tuple)

    def test_zero_length_intervals(self):
        # Intervalo vazio isolado é preservado; no limite de outro
        # intervalo é absorvido pela regra de tocar.
        self.assertEqual(merge([(5, 5)]), [(5, 5)])
        self.assertEqual(merge([(3, 5), (5, 5)]), [(3, 5)])
        self.assertEqual(merge([(5, 5), (5, 10)]), [(5, 10)])

    def test_idempotent(self):
        data = [(0, 10), (5, 15), (20, 30), (25, 40)]
        once = merge(data)
        self.assertEqual(merge(once), once)


class TestFreeSlots(unittest.TestCase):
    def test_empty_busy_whole_day_free(self):
        self.assertEqual(free_slots(0, 60, []), [(0, 60)])

    def test_gap_in_middle(self):
        self.assertEqual(free_slots(0, 60, [(10, 20)]), [(0, 10), (20, 60)])

    def test_gap_only_at_start(self):
        self.assertEqual(free_slots(0, 60, [(20, 60)]), [(0, 20)])

    def test_gap_only_at_end(self):
        self.assertEqual(free_slots(0, 60, [(0, 40)]), [(40, 60)])

    def test_busy_covers_whole_day(self):
        self.assertEqual(free_slots(0, 60, [(0, 60)]), [])

    def test_touching_busy_leaves_no_gap(self):
        # Sem intervalo poroso entre ocupados contíguos.
        self.assertEqual(free_slots(0, 60, [(0, 20), (20, 40), (40, 60)]), [])

    def test_touching_busy_with_hole(self):
        self.assertEqual(free_slots(0, 60, [(0, 20), (20, 30), (40, 60)]),
                         [(30, 40)])

    def test_busy_fully_before_and_after_day(self):
        self.assertEqual(free_slots(0, 60, [(-200, -100)]), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(100, 200)]), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(-200, -100), (100, 200)]),
                         [(0, 60)])

    def test_busy_spanning_both_ends_is_clamped(self):
        self.assertEqual(free_slots(0, 60, [(-100, 200)]), [])

    def test_clamping_both_ends_realistic_day(self):
        # Dia 8h-17h (480-1020); ocupado antes e depois do dia.
        self.assertEqual(free_slots(480, 1020, [(0, 300), (900, 2000)]),
                         [(480, 900)])

    def test_unsorted_and_overlapping_busy(self):
        # merge -> [(0,10),(25,50)]; gaps: (10,25) e (50,60).
        self.assertEqual(
            free_slots(0, 60, [(30, 40), (0, 10), (25, 50)]),
            [(10, 25), (50, 60)],
        )

    def test_order_independent(self):
        busy = [(0, 10), (25, 50), (30, 40), (55, 58)]
        expected = free_slots(0, 60, sorted(busy))
        # merge -> [(0,10),(25,50),(55,58)]; gaps: (10,25),(50,55),(58,60).
        self.assertEqual(expected, [(10, 25), (50, 55), (58, 60)])
        for perm in permutations(busy):
            with self.subTest(perm=perm):
                self.assertEqual(free_slots(0, 60, list(perm)), expected)

    def test_zero_length_busy_is_ignored(self):
        self.assertEqual(free_slots(0, 60, [(5, 5)]), [(0, 60)])
        self.assertEqual(free_slots(0, 60, [(0, 10), (5, 5), (10, 60)]), [])

    def test_empty_day(self):
        self.assertEqual(free_slots(60, 60, []), [])
        self.assertEqual(free_slots(60, 60, [(0, 100)]), [])

    def test_min_length_boundary_counts_exactly(self):
        # Gaps: (0,10) com 10 min e (20,60) com 40 min.
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=10),
                         [(0, 10), (20, 60)])
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=11),
                         [(20, 60)])
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=40),
                         [(20, 60)])
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=41), [])

    def test_min_length_one_min_gap(self):
        self.assertEqual(free_slots(0, 60, [(0, 29), (30, 60)]), [(29, 30)])
        self.assertEqual(free_slots(0, 60, [(0, 29), (30, 60)],
                         min_length=2), [])

    def test_min_length_larger_than_everything(self):
        self.assertEqual(free_slots(0, 60, [(10, 20)], min_length=1000), [])

    def test_min_length_zero_emits_zero_length_slots(self):
        # Semântica literal de "gaps of at least min_length": um gap de
        # 0 minutos satisfaz "pelo menos 0".
        self.assertEqual(free_slots(0, 10, [(0, 5), (5, 10)], min_length=0),
                         [(0, 0), (10, 10)])
        self.assertEqual(free_slots(60, 60, [], min_length=0), [(60, 60)])
        self.assertEqual(free_slots(0, 10, [], min_length=0), [(0, 10)])

    def test_long_day(self):
        self.assertEqual(
            free_slots(0, 1440, [(0, 480), (480, 540)]),
            [(540, 1440)],
        )

    def test_input_not_mutated(self):
        busy = [(30, 40), (0, 10)]
        snapshot = list(busy)
        free_slots(0, 60, busy)
        self.assertEqual(busy, snapshot)


def _reference_merge(intervals):
    """Implementação independente: marca minutos ocupados e reconstrói runs."""
    covered = set()
    for s, e in intervals:
        covered.update(range(s, e))
    if not covered:
        return []
    pts = sorted(covered)
    out = []
    start = prev = pts[0]
    for p in pts[1:]:
        if p == prev + 1:
            prev = p
        else:
            out.append((start, prev + 1))
            start = prev = p
    out.append((start, prev + 1))
    return out


def _reference_free_slots(day_start, day_end, busy, min_length):
    """Implementação independente: varre minuto a minuto [day_start, day_end)."""
    busy_minutes = set()
    for s, e in busy:
        busy_minutes.update(range(s, e))
    out = []
    run_start = None
    run_len = 0
    for m in range(day_start, day_end):
        if m in busy_minutes:
            if run_len >= min_length:
                out.append((run_start, run_start + run_len))
            run_start = None
            run_len = 0
        else:
            if run_start is None:
                run_start = m
            run_len += 1
    if run_len >= min_length:
        out.append((run_start, run_start + run_len))
    return out


class TestAgainstReference(unittest.TestCase):
    """Compara merge/free_slots com implementações independentes, minuto a minuto."""

    def test_matches_reference_on_random_cases(self):
        rng = random.Random(20261227)
        for i in range(300):
            day_start = rng.randint(0, 120)
            day_end = day_start + rng.randint(0, 240)
            busy = []
            for _ in range(rng.randint(0, 6)):
                s = rng.randint(-30, day_end + 30)
                e = s + rng.randint(1, 180)  # estritamente s < e
                busy.append((s, e))
            rng.shuffle(busy)
            min_length = rng.randint(1, 30)
            with self.subTest(i=i):
                self.assertEqual(merge(busy), _reference_merge(busy))
                self.assertEqual(
                    free_slots(day_start, day_end, busy, min_length),
                    _reference_free_slots(day_start, day_end, busy, min_length),
                )


if __name__ == '__main__':
    unittest.main()
