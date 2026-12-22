"""Unit tests for tools/match_report.py."""
from types import SimpleNamespace
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import match_report  # noqa: E402

SCRIPT = TOOLS_DIR / 'match_report.py'


def pack_words(*words):
    return struct.pack(f'<{len(words)}I', *words)


class CompareTests(unittest.TestCase):
    def test_exact_match_and_offset_independence(self):
        words = (0x27BDFFE8, 0xAFBF0014, 0x03E00008, 0x27BD0018)
        retail = pack_words(0xDEADBEEF, *words)
        built = pack_words(0x11111111, 0x22222222, *words)

        rows = match_report.compare(
            retail,
            built,
            [
                {
                    'name': 'FuncA',
                    'retail_offset': 4,
                    'built_offset': 8,
                    'retail_size': 16,
                    'built_size': 16,
                },
            ],
        )

        self.assertEqual(
            rows,
            [
                {
                    'name': 'FuncA',
                    'exact': True,
                    'matching_words': 4,
                    'total_words': 4,
                    'retail_size': 16,
                    'built_size': 16,
                    'first_diff_offset': None,
                },
            ],
        )

    def test_accepts_attribute_objects_and_sorts_by_name(self):
        data = pack_words(0x00000000, 0x03E00008)
        fns = [
            SimpleNamespace(name='Zeta', retail_offset=0, built_offset=0, retail_size=8, built_size=8),
            SimpleNamespace(name='Alpha', retail_offset=0, built_offset=0, retail_size=4, built_size=4),
        ]
        rows = match_report.compare(data, data, fns)
        self.assertEqual([r['name'] for r in rows], ['Alpha', 'Zeta'])
        self.assertTrue(all(r['exact'] for r in rows))

    def test_one_word_different_never_masks_relocation(self):
        # Word 1 is a MIPS jal instruction differing only in jump target bits; must not be masked.
        retail = pack_words(0x27BDFFE8, 0x0C020000, 0x00000000, 0x03E00008)
        built = pack_words(0x27BDFFE8, 0x0C020040, 0x00000000, 0x03E00008)

        rows = match_report.compare(
            retail,
            built,
            [
                {
                    'name': 'Caller',
                    'retail_offset': 0,
                    'built_offset': 0,
                    'retail_size': 16,
                    'built_size': 16,
                },
            ],
        )

        self.assertEqual(
            rows,
            [
                {
                    'name': 'Caller',
                    'exact': False,
                    'matching_words': 3,
                    'total_words': 4,
                    'retail_size': 16,
                    'built_size': 16,
                    'first_diff_offset': 4,
                },
            ],
        )

    def test_size_differences(self):
        retail = pack_words(0x11111111, 0x22222222, 0x33333333)
        built = pack_words(0x11111111, 0x22222222, 0x33333333, 0x44444444)

        rows = match_report.compare(
            retail,
            built,
            [
                {
                    'name': 'BuiltLonger',
                    'retail_offset': 0,
                    'built_offset': 0,
                    'retail_size': 8,
                    'built_size': 16,
                },
                {
                    'name': 'RetailLonger',
                    'retail_offset': 0,
                    'built_offset': 0,
                    'retail_size': 12,
                    'built_size': 8,
                },
            ],
        )

        self.assertEqual(
            rows[0],
            {
                'name': 'BuiltLonger',
                'exact': False,
                'matching_words': 2,
                'total_words': 4,
                'retail_size': 8,
                'built_size': 16,
                'first_diff_offset': 8,
            },
        )
        self.assertEqual(
            rows[1],
            {
                'name': 'RetailLonger',
                'exact': False,
                'matching_words': 2,
                'total_words': 3,
                'retail_size': 12,
                'built_size': 8,
                'first_diff_offset': 8,
            },
        )

    def test_size_difference_with_earlier_word_mismatch(self):
        retail = pack_words(0x11111111, 0xAAAAAAAA)
        built = pack_words(0x11111111, 0xBBBBBBBB, 0xCCCCCCCC)

        rows = match_report.compare(
            retail,
            built,
            [
                {
                    'name': 'EarlyDiff',
                    'retail_offset': 0,
                    'built_offset': 0,
                    'retail_size': 8,
                    'built_size': 12,
                },
            ],
        )

        self.assertEqual(rows[0]['exact'], False)
        self.assertEqual(rows[0]['matching_words'], 1)
        self.assertEqual(rows[0]['total_words'], 3)
        self.assertEqual(rows[0]['first_diff_offset'], 4)

    def test_invalid_ranges_rejected(self):
        data = pack_words(0x1, 0x2)  # 8 bytes
        invalid_cases = [
            ('retail_out_of_range', {'name': 'F', 'retail_offset': 4, 'built_offset': 0, 'retail_size': 8, 'built_size': 4}),
            ('built_out_of_range', {'name': 'F', 'retail_offset': 0, 'built_offset': 8, 'retail_size': 4, 'built_size': 4}),
            ('negative_offset', {'name': 'F', 'retail_offset': -4, 'built_offset': 0, 'retail_size': 4, 'built_size': 4}),
            ('negative_size', {'name': 'F', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 4, 'built_size': -4}),
            ('unaligned_retail_offset', {'name': 'F', 'retail_offset': 2, 'built_offset': 0, 'retail_size': 4, 'built_size': 4}),
            ('unaligned_built_offset', {'name': 'F', 'retail_offset': 0, 'built_offset': 1, 'retail_size': 4, 'built_size': 4}),
            ('unaligned_retail_size', {'name': 'F', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 6, 'built_size': 4}),
            ('unaligned_built_size', {'name': 'F', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 4, 'built_size': 3}),
            ('bool_offset', {'name': 'F', 'retail_offset': True, 'built_offset': 0, 'retail_size': 4, 'built_size': 4}),
            ('missing_field', {'name': 'F', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 4}),
        ]
        for label, entry in invalid_cases:
            with self.subTest(label=label):
                with self.assertRaises(ValueError):
                    match_report.compare(data, data, [entry])

    def test_duplicate_names_rejected(self):
        data = pack_words(0x1, 0x2)
        fns = [
            {'name': 'Dup', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 4, 'built_size': 4},
            {'name': 'Dup', 'retail_offset': 4, 'built_offset': 4, 'retail_size': 4, 'built_size': 4},
        ]
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            match_report.compare(data, data, fns)


class CliTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def _run_cli(self, *args):
        return subprocess.run(
            [sys.executable, str(SCRIPT), *map(str, args)],
            capture_output=True,
            text=True,
        )

    def _write_case(self, retail_bytes, built_bytes, functions):
        retail_path = self.tmp / 'retail.bin'
        built_path = self.tmp / 'built.bin'
        funcs_path = self.tmp / 'functions.json'
        retail_path.write_bytes(retail_bytes)
        built_path.write_bytes(built_bytes)
        funcs_path.write_text(json.dumps(functions), encoding='utf-8')
        return retail_path, built_path, funcs_path

    def test_table_json_output_and_exit_codes_with_mismatches(self):
        retail = pack_words(0x10, 0x20, 0x30, 0x40)
        built = pack_words(0x10, 0x20, 0x30, 0x99)
        funcs = [
            {'name': 'Beta', 'retail_offset': 8, 'built_offset': 8, 'retail_size': 8, 'built_size': 8},
            {'name': 'Alpha', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 8, 'built_size': 8},
        ]
        retail_path, built_path, funcs_path = self._write_case(retail, built, funcs)
        out_json = self.tmp / 'report.json'

        # Without --require-exact: exit 0 even with mismatches.
        res = self._run_cli('--retail', retail_path, '--built', built_path, '--functions', funcs_path, '--json', out_json)
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        lines = res.stdout.strip().splitlines()
        self.assertEqual(lines[-1], 'exact 1/2')
        alpha_idx = next(i for i, line in enumerate(lines) if line.startswith('Alpha'))
        beta_idx = next(i for i, line in enumerate(lines) if line.startswith('Beta'))
        self.assertLess(alpha_idx, beta_idx)

        payload = json.loads(out_json.read_text(encoding='utf-8'))
        self.assertEqual(payload['exact'], 1)
        self.assertEqual(payload['total'], 2)
        self.assertEqual([f['name'] for f in payload['functions']], ['Alpha', 'Beta'])
        self.assertTrue(payload['functions'][0]['exact'])
        self.assertIsNone(payload['functions'][0]['first_diff_offset'])
        self.assertFalse(payload['functions'][1]['exact'])
        self.assertEqual(payload['functions'][1]['matching_words'], 1)
        self.assertEqual(payload['functions'][1]['total_words'], 2)
        self.assertEqual(payload['functions'][1]['first_diff_offset'], 4)

        # With --require-exact: exit 1 when any function mismatches.
        res_strict = self._run_cli(
            '--retail', retail_path, '--built', built_path, '--functions', funcs_path, '--require-exact'
        )
        self.assertEqual(res_strict.returncode, 1)
        self.assertIn('exact 1/2', res_strict.stdout)

    def test_require_exact_exits_0_when_all_exact(self):
        data = pack_words(0x10, 0x20)
        funcs = [{'name': 'Only', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 8, 'built_size': 8}]
        retail_path, built_path, funcs_path = self._write_case(data, data, funcs)

        res = self._run_cli('--retail', retail_path, '--built', built_path, '--functions', funcs_path, '--require-exact')
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        self.assertTrue(res.stdout.strip().endswith('exact 1/1'))

    def test_invalid_inputs_exit_2(self):
        data = pack_words(0x10, 0x20)
        retail_path = self.tmp / 'retail.bin'
        built_path = self.tmp / 'built.bin'
        retail_path.write_bytes(data)
        built_path.write_bytes(data)

        # Out-of-range function
        bad_range = self.tmp / 'bad_range.json'
        bad_range.write_text(
            json.dumps([{'name': 'Oob', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 12, 'built_size': 8}]),
            encoding='utf-8',
        )
        res = self._run_cli('--retail', retail_path, '--built', built_path, '--functions', bad_range)
        self.assertEqual(res.returncode, 2)
        self.assertIn('Oob', res.stderr)

        # Duplicate names
        dup = self.tmp / 'dup.json'
        dup.write_text(
            json.dumps([
                {'name': 'Same', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 4, 'built_size': 4},
                {'name': 'Same', 'retail_offset': 4, 'built_offset': 4, 'retail_size': 4, 'built_size': 4},
            ]),
            encoding='utf-8',
        )
        res = self._run_cli('--retail', retail_path, '--built', built_path, '--functions', dup)
        self.assertEqual(res.returncode, 2)
        self.assertIn('duplicate', res.stderr)

        # Malformed JSON
        malformed = self.tmp / 'malformed.json'
        malformed.write_text('{not valid json', encoding='utf-8')
        res = self._run_cli('--retail', retail_path, '--built', built_path, '--functions', malformed)
        self.assertEqual(res.returncode, 2)

        # Missing binary file
        res = self._run_cli('--retail', self.tmp / 'missing.bin', '--built', built_path, '--functions', bad_range)
        self.assertEqual(res.returncode, 2)


class CsvTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def test_format_csv_and_read_csv_round_trip(self):
        retail = pack_words(0x10, 0x20, 0x30, 0x40)
        built = pack_words(0x10, 0x20, 0x30, 0x99)
        rows = match_report.compare(
            retail,
            built,
            [
                {'name': 'Beta', 'retail_offset': 8, 'built_offset': 8, 'retail_size': 8, 'built_size': 8},
                {'name': 'Alpha', 'retail_offset': 0, 'built_offset': 0, 'retail_size': 8, 'built_size': 8},
            ],
        )
        # Pass unsorted rows to verify format_csv sorts by name.
        csv_text = match_report.format_csv(list(reversed(rows)))
        self.assertNotIn('\r', csv_text)
        self.assertTrue(csv_text.endswith('\n'))
        self.assertEqual(
            csv_text,
            'name,retail_size,built_size,matching_words,total_words,exact\n'
            'Alpha,8,8,2,2,yes\n'
            'Beta,8,8,1,2,no\n',
        )

        csv_path = self.tmp / 'byte_match.csv'
        csv_path.write_bytes(csv_text.encode('utf-8'))
        parsed = match_report.read_csv(csv_path)
        self.assertEqual(
            parsed,
            [
                {
                    'name': 'Alpha',
                    'retail_size': 8,
                    'built_size': 8,
                    'matching_words': 2,
                    'total_words': 2,
                    'exact': True,
                },
                {
                    'name': 'Beta',
                    'retail_size': 8,
                    'built_size': 8,
                    'matching_words': 1,
                    'total_words': 2,
                    'exact': False,
                },
            ],
        )
        self.assertEqual(match_report.format_csv(parsed), csv_text)

    def test_read_csv_missing_column_raises(self):
        csv_path = self.tmp / 'missing_col.csv'
        csv_path.write_text(
            'name,retail_size,built_size,matching_words,total_words\n'
            'Alpha,8,8,2,2\n',
            encoding='utf-8',
        )
        with self.assertRaises(ValueError) as ctx:
            match_report.read_csv(csv_path)
        msg = str(ctx.exception)
        self.assertIn(csv_path.name, msg)
        self.assertIn('1', msg)

    def test_read_csv_bad_values_raise_with_file_and_line(self):
        cases = [
            (
                'bad_int',
                'name,retail_size,built_size,matching_words,total_words,exact\n'
                'Alpha,8,8,2,2,yes\n'
                'Beta,0x8,8,1,2,no\n',
                '3',
            ),
            (
                'negative_int',
                'name,retail_size,built_size,matching_words,total_words,exact\n'
                'Alpha,-4,8,2,2,yes\n',
                '2',
            ),
            (
                'bad_exact',
                'name,retail_size,built_size,matching_words,total_words,exact\n'
                'Alpha,8,8,2,2,true\n',
                '2',
            ),
            (
                'empty_name',
                'name,retail_size,built_size,matching_words,total_words,exact\n'
                ',8,8,2,2,yes\n',
                '2',
            ),
            (
                'short_row',
                'name,retail_size,built_size,matching_words,total_words,exact\n'
                'Alpha,8,8,2\n',
                '2',
            ),
        ]
        for label, content, expected_line in cases:
            with self.subTest(label=label):
                csv_path = self.tmp / f'{label}.csv'
                csv_path.write_text(content, encoding='utf-8')
                with self.assertRaises(ValueError) as ctx:
                    match_report.read_csv(csv_path)
                msg = str(ctx.exception)
                self.assertIn(csv_path.name, msg)
                self.assertIn(expected_line, msg)


if __name__ == '__main__':
    unittest.main()
