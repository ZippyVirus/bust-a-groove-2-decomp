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

    def test_names_are_added_once_in_either_layout(self):
        rows = [dict(address='80000000', name='A'), dict(address='80000004', name='B')]
        for doc in (dict(sections=[dict(functions=[dict(entry='80000000', name='A')])]),
                    dict(externals=[dict(address='80000000', name='A')])):
            overlay_ledger.add_names(doc, rows, 'proof')
            overlay_ledger.add_names(doc, rows, 'proof')
            entries = doc['sections'][0]['functions'] if 'sections' in doc else doc['externals']
            self.assertEqual([e['name'] for e in entries], ['A', 'B'])


if __name__ == '__main__':
    unittest.main()
