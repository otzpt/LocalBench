import unittest

from slots import free_slots, merge, parse_duration


class SlotsTest(unittest.TestCase):
    def test_duration(self):
        for text, want in [("1h30m", 90), ("2h", 120), ("45m", 45), ("90m", 90), ("1h59m", 119)]:
            self.assertEqual(parse_duration(text), want)
        for text in ["", "1h60m", "abc", "1h30", " 1h", "1h30mx"]:
            with self.assertRaises(ValueError):
                parse_duration(text)

    def test_merge(self):
        self.assertEqual(merge([(1, 2), (2, 3)]), [(1, 3)])
        self.assertEqual(merge([(5, 6), (1, 2)]), [(1, 2), (5, 6)])
        self.assertEqual(merge([(1, 10), (2, 3)]), [(1, 10)])
        data = [(5, 6), (1, 2)]
        merge(data)
        self.assertEqual(data, [(5, 6), (1, 2)])

    def test_free(self):
        self.assertEqual(free_slots(0, 100, [(10, 20)]), [(0, 10), (20, 100)])
        self.assertEqual(free_slots(0, 100, [(10, 20)], 10), [(0, 10), (20, 100)])
        self.assertEqual(free_slots(0, 100, [(10, 90)], 10), [(0, 10), (90, 100)])
        self.assertEqual(free_slots(0, 100, [(2, 99)]), [(0, 2), (99, 100)])
        self.assertEqual(free_slots(50, 100, [(0, 60), (90, 200)]), [(60, 90)])
        self.assertEqual(free_slots(50, 100, [(0, 10), (200, 300)]), [(50, 100)])


if __name__ == "__main__":
    unittest.main()
