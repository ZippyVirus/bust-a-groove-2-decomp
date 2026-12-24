import unittest

import overlay_ledger


class Mark(unittest.TestCase):
    def test_marks_only_inexact_and_is_idempotent(self):
        row = dict(exact=False, built_size=40, retail_size=48, matching_words=3, total_words=12)
        text = 'void A(void);\n\nvoid A(void)\n{\n}\n\nstatic int B(int x) {\n    return x;\n}\n'
        out = overlay_ledger.mark(text, {'A': row, 'B': dict(row, exact=True)})
        self.assertEqual(out.count('NONMATCHING'), 1)
        self.assertIn('3 of 12 words, 8 bytes shorter. */\nvoid A(void)\n{', out)
        self.assertEqual(overlay_ledger.mark(out, {'A': row}), out)


if __name__ == '__main__':
    unittest.main()
