import os
import tempfile
import unittest

from ledger import report, store
from ledger.money import format_amount, parse_amount


class LedgerTest(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(parse_amount("1.234,56"), 123456)
        self.assertEqual(parse_amount("7"), 700)
        self.assertEqual(parse_amount("0,5"), 50)

    def test_parse_negative(self):
        self.assertEqual(parse_amount("-12,50"), -1250)
        self.assertEqual(parse_amount("-0,75"), -75)
        self.assertEqual(parse_amount("-7"), -700)

    def test_format(self):
        self.assertEqual(format_amount(123456), "1.234,56")

    def test_format_negative(self):
        self.assertEqual(format_amount(-1250), "-12,50")
        self.assertEqual(format_amount(-75), "-0,75")

    def test_monthly(self):
        rows = [{"date": "2026-01-02", "category": "a", "cents": 100},
                {"date": "2026-01-09", "category": "b", "cents": 250}]
        self.assertEqual(report.monthly(rows), {"2026-01": 350})

    def test_monthly_with_refunds(self):
        # Regression: negative amounts (refunds) were parsed with the wrong sign,
        # so monthly totals were wrong in months containing refunds. This goes
        # through the real pipeline (CSV -> parse_amount -> monthly) so it
        # catches the bug, unlike a test that feeds cents directly.
        content = ("date;category;amount\n"
                   "2026-01-03;comida;45,90\n"
                   "2026-01-15;roupa;-12,50\n"
                   "2026-02-01;comida;1.020,10\n"
                   "2026-02-03;comida;-0,75\n")
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "refunds.csv")
            with open(path, "w", encoding="utf-8") as f:
                f.write(content)
            totals = report.monthly(store.load(path))
        self.assertEqual(totals, {"2026-01": 3340, "2026-02": 101935})


if __name__ == "__main__":
    unittest.main()
