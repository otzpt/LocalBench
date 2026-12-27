import unittest

from ledger import report
from ledger.money import format_amount, parse_amount


class LedgerTest(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(parse_amount("1.234,56"), 123456)
        self.assertEqual(parse_amount("7"), 700)
        self.assertEqual(parse_amount("0,5"), 50)

    def test_refund(self):
        self.assertEqual(parse_amount("-0,75"), -75)

    def test_format(self):
        self.assertEqual(format_amount(123456), "1.234,56")

    def test_monthly(self):
        rows = [{"date": "2026-01-02", "category": "a", "cents": 100},
                {"date": "2026-01-09", "category": "b", "cents": 250}]
        self.assertEqual(report.monthly(rows), {"2026-01": 350})


if __name__ == "__main__":
    unittest.main()
