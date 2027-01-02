"""Unit tests for tools/progress.py."""
import csv
from pathlib import Path
import re
import sys
import tempfile
import unittest

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import match_report  # noqa: E402
import progress  # noqa: E402


class ProgressTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def _write_ledger(self, rows):
        ledger_path = self.tmp / 'retail_ledger.csv'
        lines = ['name,kind,bytes,build,verification']
        for name, kind, size, build, verification in rows:
            lines.append(f'{name},{kind},{size},{build},{verification}')
        ledger_path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        return ledger_path

    def test_load_game_flow_stats_from_byte_match_csv(self):
        ledger_path = self._write_ledger([
            ('FuncA', 'function', 100, 'C', 'captured'),
            ('FuncB', 'function', 200, 'C', 'synthetic'),
            ('FuncC', 'function', 300, 'asm', 'byte-identical to retail'),
            ('FuncD', 'function', 400, 'C', 'captured; synthetic'),
            ('DataBlob', 'data', 500, 'C', 'captured'),
        ])
        byte_match_path = self.tmp / 'byte_match.csv'
        byte_match_path.write_bytes(
            match_report.format_csv([
                {
                    'name': 'FuncA',
                    'retail_size': 100,
                    'built_size': 100,
                    'matching_words': 25,
                    'total_words': 25,
                    'exact': True,
                },
                {
                    'name': 'FuncB',
                    'retail_size': 200,
                    'built_size': 204,
                    'matching_words': 40,
                    'total_words': 51,
                    'exact': False,
                },
                {
                    'name': 'FuncD',
                    'retail_size': 400,
                    'built_size': 400,
                    'matching_words': 100,
                    'total_words': 100,
                    'exact': True,
                },
            ]).encode('utf-8')
        )

        stats = progress.load_game_flow_stats(ledger_path, byte_match_path=byte_match_path)
        self.assertEqual(
            stats,
            {
                'functions': 4,
                'code_bytes': 1000,
                'c_bytes': 700,
                'captured_bytes': 500,
                'synthetic_bytes': 600,
                'exact_bytes': 500,
                'exact_functions': 2,
                'scored_functions': 3,
            },
        )

    def test_load_game_flow_stats_missing_byte_match_file(self):
        ledger_path = self._write_ledger([
            ('FuncA', 'function', 100, 'C', 'byte-identical to retail'),
            ('FuncB', 'function', 300, 'asm', 'captured'),
        ])
        missing_path = self.tmp / 'does_not_exist.csv'

        stats = progress.load_game_flow_stats(ledger_path, byte_match_path=missing_path)
        self.assertEqual(stats['functions'], 2)
        self.assertEqual(stats['code_bytes'], 400)
        self.assertEqual(stats['exact_bytes'], 0)
        self.assertEqual(stats['exact_functions'], 0)
        self.assertEqual(stats['scored_functions'], 0)

    def test_build_table_with_scored_functions(self):
        stats = {
            'functions': 102,
            'code_bytes': 10000,
            'c_bytes': 8000,
            'captured_bytes': 5000,
            'synthetic_bytes': 2500,
            'exact_bytes': 790,
            'exact_functions': 22,
            'scored_functions': 102,
        }
        table = progress.build_table(stats)
        lines = table.splitlines()
        self.assertEqual(len(lines), 4)

        header_cells = [c.strip() for c in lines[0].strip('|').split('|')]
        self.assertEqual(header_cells[-2:], ['Byte-exact (original compiler)', 'PsyQ library, identified (not C)'])

        gf_cells = [c.strip() for c in lines[2].strip('|').split('|')]
        self.assertEqual(gf_cells[0], 'Game Flow')
        self.assertEqual(gf_cells[1], '102')
        self.assertEqual(gf_cells[2], '10,000')
        self.assertEqual(gf_cells[3], '80.0%')
        self.assertEqual(gf_cells[4], '50.0%')
        self.assertEqual(gf_cells[5], '25.0%')
        self.assertEqual(gf_cells[6], '22 of 102 functions, 7.9% of bytes')
        self.assertEqual(gf_cells[7], '-')

        whole_bytes = progress.MAIN_EXE_TEXT_BYTES + 10000
        whole_cells = [c.strip() for c in lines[3].strip('|').split('|')]
        self.assertEqual(whole_cells[0], 'Whole game')
        self.assertEqual(whole_cells[6], progress.pct(790, whole_bytes))

    def test_build_table_with_no_scored_functions(self):
        stats = {
            'functions': 10,
            'code_bytes': 1000,
            'c_bytes': 500,
            'captured_bytes': 250,
            'synthetic_bytes': 100,
            'exact_bytes': 0,
            'exact_functions': 0,
            'scored_functions': 0,
        }
        table = progress.build_table(stats)
        lines = table.splitlines()
        gf_cells = [c.strip() for c in lines[2].strip('|').split('|')]
        whole_cells = [c.strip() for c in lines[3].strip('|').split('|')]
        self.assertEqual(gf_cells[6], 'not scored')
        self.assertEqual(whole_cells[6], '0.0%')

    def test_main_program_row_is_not_counted_twice(self):
        stats = {'functions': 1, 'code_bytes': 1000, 'c_bytes': 0, 'captured_bytes': 0, 'synthetic_bytes': 0,
                 'exact_bytes': 0, 'exact_functions': 0, 'scored_functions': 0}
        main_stats = dict(stats, functions=3, code_bytes=progress.MAIN_EXE_TEXT_BYTES, c_bytes=1000)
        lines = progress.build_table(stats, main_stats=main_stats).splitlines()
        main_cells = [c.strip() for c in lines[3].strip('|').split('|')]
        whole_cells = [c.strip() for c in lines[4].strip('|').split('|')]
        self.assertEqual(main_cells[:2], ['Main program', '3 reconstructed'])
        self.assertEqual(whole_cells[2], f'{progress.MAIN_EXE_TEXT_BYTES + 1000:,}')

    def test_library_bytes_change_no_other_column(self):
        ledger = self.tmp / 'c.csv'
        ledger.write_text('kind,address,name,bytes,build,verification\nfunction,80038268,__main,8,C,synthetic\n', encoding='utf-8')
        library = self.tmp / 'library.csv'
        library.write_text('kind,address,name,bytes\nfunction,80038268,__main,8\nfunction,80038270,start,36\n'
                           'mark,8004524C,version,8\ndata,80059500,SQRT,384\n', encoding='utf-8')
        stats = progress.load_ledger_stats(ledger, 440)
        before = progress.build_table(stats).splitlines()[2].split('|')
        stats['library'] = progress.load_library_stats(library, ledger)
        self.assertEqual(stats['library'], (1, 44))     # not the one in C, not the table
        after = progress.build_table(stats).splitlines()[2].split('|')
        self.assertEqual(before[:-2], after[:-2])
        self.assertEqual(after[-2].strip(), '1 functions, 10.0% of bytes')

    def test_library_and_c_fill_the_main_program(self):
        c_bytes = progress.load_ledger_stats(progress.MAIN_LEDGER_PATH)['c_bytes']
        _functions, library_bytes = progress.load_library_stats(progress.MAIN_LIBRARY_PATH, progress.MAIN_LEDGER_PATH)
        self.assertEqual(c_bytes + library_bytes, progress.MAIN_EXE_TEXT_BYTES)

    def test_main_ledger_lists_every_proven_function(self):
        rows = csv.DictReader(progress.MAIN_LEDGER_PATH.read_text(encoding='utf-8').splitlines())
        ledger = {int(r['address'], 16) for r in rows}
        units = set()
        for path in (TOOLS_DIR / 'main_exe_units').glob('[!_]*.py'):
            units |= {int(a, 16) for a in re.findall(r'0x(800[0-9A-Fa-f]{5})\b', path.read_text(encoding='utf-8'))}
        self.assertGreater(len(ledger), 60)
        older = {0x80011700, 0x80011758, 0x800118F4, 0x80011A04, 0x80011C3C, 0x80011F00, 0x80012084, 0x8001FF34}
        self.assertEqual(ledger - older - units, set())

    def test_overlay_ledgers_match_their_units(self):
        stats = dict(progress.load_overlay_stats())
        for name, _folder, code_bytes in progress.OVERLAYS:
            self.assertEqual(stats[name]['c_bytes'], stats[name]['synthetic_bytes'])
            self.assertLessEqual(stats[name]['c_bytes'], code_bytes)
        self.assertEqual(stats['Character Select']['functions'], 58)
        self.assertEqual(stats['Stage overlays']['functions'], 282)
        import overlay_copies_diff
        units = {u.get('symbol', u['name']) for u in overlay_copies_diff.load_units()}
        with (Path(__file__).resolve().parents[1] / 'decomp/character_overlays/retail_ledger.csv').open(encoding='utf-8', newline='') as f:
            self.assertEqual({r['name'] for r in csv.DictReader(f)}, units)

    def test_write_readme_between_markers_with_lf(self):
        readme_path = self.tmp / 'README.md'
        original = (
            '# Title\r\n\r\n'
            'Before\r\n'
            f'{progress.START_MARKER}\r\n'
            'old table\r\n'
            f'{progress.END_MARKER}\r\n'
            'After\r\n'
        )
        readme_path.write_bytes(original.encode('utf-8'))

        table = '| A | B |\n| --- | ---: |\n| 1 | 2 |'
        progress.write_readme(readme_path, table)

        raw = readme_path.read_bytes()
        self.assertNotIn(b'\r\n', raw)
        self.assertEqual(
            raw.decode('utf-8'),
            '# Title\n\n'
            'Before\n'
            f'{progress.START_MARKER}\n'
            f'{table}\n'
            f'{progress.END_MARKER}\n'
            'After\n',
        )


if __name__ == '__main__':
    unittest.main()
