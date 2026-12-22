"""Unit tests for tools/function_ranges.py and bag2_decomp.match_functions."""
import contextlib
import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import bag2_decomp
from function_ranges import report_functions, split_functions
import match_report


def _pack(*words):
    return struct.pack(f'<{len(words)}I', *words)


class SplitFunctionsTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def _write_asm(self, rel_path, text):
        path = self.root / rel_path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')
        return path

    def test_rodata_not_counted(self):
        self._write_asm(
            'unit/Continue_DrawCountdown.s',
            '.section .rodata\n'
            '.align 2\n'
            'nonmatching Str_CONTINUE\n'
            '\n'
            'dlabel Str_CONTINUE\n'
            '    /* A8 8008F768 */ .asciz "CONTINUE?"\n'
            '    /* 434F4E54494E55453F000000 */\n'
            'enddlabel Str_CONTINUE\n'
            '\n'
            '.section .text.Continue_DrawCountdown,"ax",@progbits\n'
            'nonmatching Continue_DrawCountdown, 0xF0\n'
            '\n'
            'glabel Continue_DrawCountdown\n'
            '    /* 36C8 80092D88 B8FFBD27 */  addiu      $sp, $sp, -0x48\n'
            '  .L80092D8C:\n'
            '    /* 36CC 80092D8C 3400B1AF */  sw         $s1, 0x34($sp)\n'
            'endlabel Continue_DrawCountdown\n',
        )
        self.assertEqual(split_functions(self.root), {'Continue_DrawCountdown': (0x80092D88, 8)})

    def test_alternate_entry_counted_in_outer_only(self):
        self._write_asm(
            'unit/Outer.s',
            'glabel Outer\n'
            '    /* 0000 80090000 00000000 */  nop\n'
            'glabel InnerAlt\n'
            '    /* 0004 80090004 03E00008 */  jr $ra\n'
            '    /* 0008 80090008 00000000 */  nop\n'
            'endlabel Outer\n',
        )
        self.assertEqual(split_functions(self.root), {'Outer': (0x80090000, 12)})

    def test_multiple_functions_in_one_file(self):
        self._write_asm(
            'unit/pair.s',
            'glabel First\n'
            '    /* 0000 80090000 03E00008 */  jr $ra\n'
            '    /* 0004 80090004 00000000 */  nop\n'
            'endlabel First\n'
            '\n'
            'glabel Second\n'
            '    /* 0008 80090008 03E00008 */  jr $ra\n'
            'endlabel Second\n',
        )
        self.assertEqual(
            split_functions(self.root),
            {'First': (0x80090000, 8), 'Second': (0x80090008, 4)},
        )

    def test_gap_in_addresses_raises_value_error(self):
        self._write_asm(
            'unit/BadGap.s',
            'glabel BadGap\n'
            '    /* 0000 80090000 00000000 */  nop\n'
            '    /* 0008 80090008 03E00008 */  jr $ra\n'
            'endlabel BadGap\n',
        )
        with self.assertRaises(ValueError) as ctx:
            split_functions(self.root)
        msg = str(ctx.exception)
        self.assertIn('BadGap', msg)
        self.assertIn('80090008', msg.upper())

    def test_duplicate_name_raises_value_error(self):
        body = (
            'glabel DupFn\n'
            '    /* 0000 80090000 03E00008 */  jr $ra\n'
            'endlabel DupFn\n'
        )
        self._write_asm('a/DupFn.s', body)
        self._write_asm('b/DupFn.s', body)
        with self.assertRaises(ValueError) as ctx:
            split_functions(self.root)
        self.assertIn('DupFn', str(ctx.exception))

    def test_data_only_file_contributes_nothing(self):
        self._write_asm(
            'unit/DataOnly.s',
            '.section .rodata\n'
            'dlabel Table_0\n'
            '    /* 0000 8008F6C0 */ .word 0x12345678\n'
            'enddlabel Table_0\n',
        )
        self.assertEqual(split_functions(self.root), {})


class ReportFunctionsTests(unittest.TestCase):
    def test_sorting_and_missing_built(self):
        base = 0x8008F6C0
        retail = {
            'LaterFn': (base + 0x20, 12),
            'EarlyFn': (base + 0x08, 8),
            'MissingFn': (base + 0x10, 4),
        }
        built = {
            'LaterFn': (0x24, 12),
            'EarlyFn': (0x100, 8),
            'ExtraZ': (0x40, 8),
        }
        entries = report_functions(retail, base, built)
        self.assertEqual(
            entries,
            [
                {'name': 'EarlyFn', 'retail_offset': 0x08, 'built_offset': 0x100, 'retail_size': 8, 'built_size': 8},
                {'name': 'MissingFn', 'retail_offset': 0x10, 'built_offset': 0, 'retail_size': 4, 'built_size': 0},
                {'name': 'LaterFn', 'retail_offset': 0x20, 'built_offset': 0x24, 'retail_size': 12, 'built_size': 12},
            ],
        )

        # Missing built function has built_size=0 and counts as not matching in match_report.compare.
        retail_bytes = bytes(0x40)
        built_bytes = bytes(0x110)
        rows = {r['name']: r for r in match_report.compare(retail_bytes, built_bytes, entries)}
        self.assertTrue(rows['EarlyFn']['exact'])
        self.assertFalse(rows['MissingFn']['exact'])
        self.assertEqual(rows['MissingFn']['built_size'], 0)
        self.assertEqual(rows['MissingFn']['matching_words'], 0)


class MatchFunctionsCommandTests(unittest.TestCase):
    FAKE_PROGRAMS = {
        'fake_single': {'entries': [{'name': 'fake', 'vram': 0x8008F6C0}]},
        'fake_multi': {
            'entries': [
                {'name': 'part_a', 'vram': 0x80010000},
                {'name': 'part_b', 'vram': 0x80020000},
            ]
        },
    }

    def _make_work_dir(self, out, program='fake_single'):
        base = self.FAKE_PROGRAMS[program]['entries'][0]['vram']
        (out / 'baserom.bin').write_bytes(_pack(0x11111111, 0x22222222, 0x33333333, 0x44444444))
        (out / f'{program}.ld').write_text(
            'SECTIONS {\n'
            '    .text : {\n'
            '        BAG2_build/decomp/x/build/asm/other.s.o(.text);\n'
            '        BAG2_build/decomp/x/build/src/unit.c.o(.text);\n'
            '    }\n'
            '}\n',
            encoding='utf-8',
        )
        asm_dir = out / 'asm/nonmatchings/unit'
        asm_dir.mkdir(parents=True)
        (asm_dir / 'FnExact.s').write_text(
            f'glabel FnExact\n'
            f'    /* 0000 {base:08X} 11111111 */ nop\n'
            f'    /* 0004 {base + 4:08X} 22222222 */ nop\n'
            f'endlabel FnExact\n',
            encoding='utf-8',
        )
        (asm_dir / 'FnDiff.s').write_text(
            f'glabel FnDiff\n'
            f'    /* 0008 {base + 8:08X} 33333333 */ nop\n'
            f'endlabel FnDiff\n',
            encoding='utf-8',
        )
        (asm_dir / 'FnMissing.s').write_text(
            f'glabel FnMissing\n'
            f'    /* 000C {base + 12:08X} 44444444 */ nop\n'
            f'endlabel FnMissing\n',
            encoding='utf-8',
        )
        elf = out / 'match.elf'
        elf.write_bytes(_pack(0x00000000, 0x11111111, 0x22222222, 0x99999999))
        built = {'FnExact': (4, 8), 'FnDiff': (12, 4)}
        return elf, built

    def test_multi_entry_program_rejected(self):
        with mock.patch.dict(bag2_decomp.PROGRAMS, self.FAKE_PROGRAMS):
            with self.assertRaises(SystemExit):
                bag2_decomp.match_functions('fake_multi')

    def test_missing_split_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            with mock.patch.dict(bag2_decomp.PROGRAMS, self.FAKE_PROGRAMS), \
                 mock.patch.object(bag2_decomp, 'work', return_value=out):
                with self.assertRaises(SystemExit) as ctx:
                    bag2_decomp.match_functions('fake_single')
                self.assertIn('split', str(ctx.exception))

                (out / 'baserom.bin').write_bytes(b'\x00' * 4)
                with self.assertRaises(SystemExit) as ctx:
                    bag2_decomp.match_functions('fake_single')
                self.assertIn('split', str(ctx.exception))

    def test_report_writes_json_prints_table_and_passes_objects_and_compiler(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            elf, built = self._make_work_dir(out)
            stdout = io.StringIO()
            with mock.patch.dict(bag2_decomp.PROGRAMS, self.FAKE_PROGRAMS), \
                 mock.patch.object(bag2_decomp, 'work', return_value=out), \
                 mock.patch.object(bag2_decomp, 'compile_objects') as mock_compile, \
                 mock.patch.object(bag2_decomp, 'link_at_retail', return_value=(elf, built)) as mock_link, \
                 contextlib.redirect_stdout(stdout):
                result = bag2_decomp.match_functions('fake_single')

            self.assertIsNone(result)
            mock_compile.assert_called_once_with(
                'fake_single',
                'BAG2_build/decomp/x/build/src/unit.c.o(.text);',
                'psyq',
            )
            mock_link.assert_called_once()

            printed = stdout.getvalue()
            self.assertIn('Function', printed)
            self.assertIn('FnExact', printed)
            self.assertIn('FnDiff', printed)
            self.assertIn('FnMissing', printed)
            self.assertIn('exact 1/3', printed)

            report_json = json.loads((out / 'match_report.json').read_text(encoding='utf-8'))
            self.assertEqual(report_json['exact'], 1)
            self.assertEqual(report_json['total'], 3)
            by_name = {f['name']: f for f in report_json['functions']}
            self.assertEqual(set(by_name), {'FnExact', 'FnDiff', 'FnMissing'})
            self.assertTrue(by_name['FnExact']['exact'])
            self.assertFalse(by_name['FnDiff']['exact'])
            self.assertEqual(by_name['FnDiff']['built_size'], 4)
            self.assertEqual(by_name['FnDiff']['first_diff_offset'], 0)
            self.assertFalse(by_name['FnMissing']['exact'])
            self.assertEqual(by_name['FnMissing']['built_size'], 0)
            self.assertEqual(by_name['FnMissing']['matching_words'], 0)

    def test_explicit_compiler_forwarded(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            elf, built = self._make_work_dir(out)
            stdout = io.StringIO()
            with mock.patch.dict(bag2_decomp.PROGRAMS, self.FAKE_PROGRAMS), \
                 mock.patch.object(bag2_decomp, 'work', return_value=out), \
                 mock.patch.object(bag2_decomp, 'compile_objects') as mock_compile, \
                 mock.patch.object(bag2_decomp, 'link_at_retail', return_value=(elf, built)), \
                 contextlib.redirect_stdout(stdout):
                bag2_decomp.match_functions('fake_single', compiler='gcc')

            mock_compile.assert_called_once_with(
                'fake_single',
                'BAG2_build/decomp/x/build/src/unit.c.o(.text);',
                'gcc',
            )


if __name__ == '__main__':
    unittest.main()
