"""Unit tests for tools/psyq_sections.py and compile_psyq function_sections integration."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import bag2_decomp
from psyq_sections import split_text_sections

REAL_SAMPLE = (
    '.text\n'
    '.align\t2\n'
    '.globl\tLampMeter_Init\n'
    '.ent\tLampMeter_Init\n'
    '.set\tnoreorder\n'
    'LampMeter_Init:\n'
    '.frame\t$sp,40,$31\t\t# vars= 0, regs= 5/0, args= 16, extra= 0\n'
    'subu\t$sp,$sp,40\n'
    'j\t$4\n'
    'nop\n'
    '.section .rodata\n'
    '.align\t3\n'
    '$L240:\n'
    '.word\t$L225\n'
    '.text\n'
    '$L225:\n'
    'jal\trand\n'
    'nop\n'
    'j\t$31\n'
    'addu\t$sp,$sp,40\n'
    '\n'
    '.end\tLampMeter_Init\n'
    '.align\t2\n'
    '.ent\tMatchFrame_DecayTimers\n'
    '.set\tnoreorder\n'
    'MatchFrame_DecayTimers:\n'
    'j\t$31\n'
    'nop\n'
    '\n'
    '.end\tMatchFrame_DecayTimers\n'
)

REAL_SAMPLE_EXPECTED = (
    '.text\n'
    '.align\t2\n'
    '.globl\tLampMeter_Init\n'
    '.section .text.LampMeter_Init,"ax",@progbits\n'
    '.align\t2\n'
    '.ent\tLampMeter_Init\n'
    '.set\tnoreorder\n'
    'LampMeter_Init:\n'
    '.frame\t$sp,40,$31\t\t# vars= 0, regs= 5/0, args= 16, extra= 0\n'
    'subu\t$sp,$sp,40\n'
    'j\t$4\n'
    'nop\n'
    '.section .rodata\n'
    '.align\t3\n'
    '$L240:\n'
    '.word\t$L225\n'
    '.section .text.LampMeter_Init,"ax",@progbits\n'
    '$L225:\n'
    'jal\trand\n'
    'nop\n'
    'j\t$31\n'
    'addu\t$sp,$sp,40\n'
    '\n'
    '.end\tLampMeter_Init\n'
    '.text\n'
    '.align\t2\n'
    '.section .text.MatchFrame_DecayTimers,"ax",@progbits\n'
    '.align\t2\n'
    '.ent\tMatchFrame_DecayTimers\n'
    '.set\tnoreorder\n'
    'MatchFrame_DecayTimers:\n'
    'j\t$31\n'
    'nop\n'
    '\n'
    '.end\tMatchFrame_DecayTimers\n'
    '.text\n'
)


class SplitTextSectionsTests(unittest.TestCase):
    def test_real_sample_exact_output(self):
        self.assertEqual(split_text_sections(REAL_SAMPLE), REAL_SAMPLE_EXPECTED)

    def test_jump_table_returns_to_current_function_section(self):
        asm = (
            '.ent\tSwitchFn\n'
            '.section .rodata\n'
            '.word\t$L1\n'
            '  .text  # back from rodata\n'
            '.section .rodata\n'
            '.word\t$L2\n'
            '\t.section .text   # second table\n'
            '.end\tSwitchFn\n'
        )
        expected = (
            '.section .text.SwitchFn,"ax",@progbits\n'
            '.align\t2\n'
            '.ent\tSwitchFn\n'
            '.section .rodata\n'
            '.word\t$L1\n'
            '.section .text.SwitchFn,"ax",@progbits\n'
            '.section .rodata\n'
            '.word\t$L2\n'
            '.section .text.SwitchFn,"ax",@progbits\n'
            '.end\tSwitchFn\n'
            '.text\n'
        )
        self.assertEqual(split_text_sections(asm), expected)

    def test_outside_functions_and_similar_directives_unchanged(self):
        asm = (
            '.text\n'
            '.section .text\n'
            '.globl\tFoo\n'
            '.align\t2\n'
            '.set\tnoreorder\n'
            '.section .rodata\n'
            '.entry\tNotAFunction\n'
            '.endfoo\tNotAnEnd\n'
            '\n'
            '  # .ent CommentedOut\n'
        )
        self.assertEqual(split_text_sections(asm), asm)

    def test_final_newline_state_preserved(self):
        with_nl = '.ent\tFoo\nj\t$31\n.end\tFoo\n'
        without_nl = '.ent\tFoo\nj\t$31\n.end\tFoo'
        expected_core = '.section .text.Foo,"ax",@progbits\n.align\t2\n.ent\tFoo\nj\t$31\n.end\tFoo\n.text'
        self.assertEqual(split_text_sections(with_nl), expected_core + '\n')
        self.assertEqual(split_text_sections(without_nl), expected_core)
        self.assertEqual(split_text_sections(''), '')

    def test_mismatched_end_raises_value_error(self):
        asm = '.ent\tFoo\nnop\n.end\tBar\n'
        with self.assertRaises(ValueError) as ctx:
            split_text_sections(asm)
        msg = str(ctx.exception)
        self.assertIn('Bar', msg)
        self.assertIn('3', msg)

    def test_stray_end_raises_value_error(self):
        asm = '.text\n.end\tOrphan\n'
        with self.assertRaises(ValueError) as ctx:
            split_text_sections(asm)
        msg = str(ctx.exception)
        self.assertIn('Orphan', msg)
        self.assertIn('2', msg)

    def test_nested_ent_raises_value_error(self):
        asm = '.ent\tOuter\nnop\n.ent\tInner\n.end\tInner\n.end\tOuter\n'
        with self.assertRaises(ValueError) as ctx:
            split_text_sections(asm)
        msg = str(ctx.exception)
        self.assertIn('Inner', msg)
        self.assertIn('3', msg)

    def test_unterminated_function_raises_value_error(self):
        asm = '.text\n.ent\tOpenFn\nnop\n'
        with self.assertRaises(ValueError) as ctx:
            split_text_sections(asm)
        msg = str(ctx.exception)
        self.assertIn('OpenFn', msg)
        self.assertIn('2', msg)

    def test_compile_psyq_function_sections_flag(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            tools = {n: tmp_path / f'bin/mipsel-none-elf-{n}.exe'
                     for n in ('gcc', 'as', 'ld', 'objcopy', 'objdump', 'nm')}
            cc1 = tmp_path / 'CC1PSX.EXE'
            cc1.write_bytes(b'')
            source = tmp_path / 'unit.c'
            obj = tmp_path / 'build/unit.o'
            calls = []

            def fake_run(cmd, **kwargs):
                calls.append(cmd)
                stdout = REAL_SAMPLE if len(calls) == 3 else ''
                return subprocess.CompletedProcess(cmd, 0, stdout=stdout, stderr='')

            with mock.patch.object(bag2_decomp, 'toolchain', return_value=tools), \
                 mock.patch.object(bag2_decomp, 'psyq_cc1', return_value=cc1), \
                 mock.patch.object(bag2_decomp.subprocess, 'run', side_effect=fake_run):
                bag2_decomp.compile_psyq(source, obj, [tmp_path], [], function_sections=True)

            self.assertEqual(obj.with_suffix('.ms.s').read_text(encoding='utf-8'), REAL_SAMPLE_EXPECTED)


if __name__ == '__main__':
    unittest.main()
