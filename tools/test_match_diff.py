"""Unit tests for tools/match_diff.py."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import match_diff  # noqa: E402

SCRIPT = TOOLS_DIR / 'match_diff.py'


def _word_hex_le(word: int) -> str:
    return (word & 0xFFFFFFFF).to_bytes(4, 'little').hex()


def _rtype(rs: int, rt: int, rd: int, shamt: int, funct: int) -> int:
    return ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | ((rd & 0x1F) << 11) | ((shamt & 0x1F) << 6) | (funct & 0x3F)


def _itype(op: int, rs: int, rt: int, imm: int) -> int:
    return ((op & 0x3F) << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | (imm & 0xFFFF)


def _jtype(op: int, target_addr: int) -> int:
    return ((op & 0x3F) << 26) | ((target_addr >> 2) & 0x03FFFFFF)


# Synthetic MIPS instruction constructors (no game data).
NOP = 0x00000000
ADDU = lambda rd, rs, rt: _rtype(rs, rt, rd, 0, 0x21)
SUBU = lambda rd, rs, rt: _rtype(rs, rt, rd, 0, 0x23)
OR = lambda rd, rs, rt: _rtype(rs, rt, rd, 0, 0x25)
JR_RA = _rtype(31, 0, 0, 0, 0x08)
LUI = lambda rt, imm: _itype(0x0F, 0, rt, imm)
ADDIU = lambda rt, rs, imm: _itype(0x09, rs, rt, imm)
ORI = lambda rt, rs, imm: _itype(0x0D, rs, rt, imm)
LW = lambda rt, rs, imm: _itype(0x23, rs, rt, imm)
SW = lambda rt, rs, imm: _itype(0x2B, rs, rt, imm)
BEQ = lambda rs, rt, offset_words: _itype(0x04, rs, rt, offset_words)
BNE = lambda rs, rt, offset_words: _itype(0x05, rs, rt, offset_words)
BLTZ = lambda rs, offset_words: _itype(0x01, rs, 0, offset_words)
BGEZ = lambda rs, offset_words: _itype(0x01, rs, 1, offset_words)
J = lambda target_addr: _jtype(0x02, target_addr)
JAL = lambda target_addr: _jtype(0x03, target_addr)


class ReadInputsTests(unittest.TestCase):
    def test_read_retail_parses_functions_words_and_delay_slots(self):
        w0 = LUI(2, 0x8001)
        w1 = LW(4, 2, -0x20)
        w2 = BEQ(4, 3, 2)
        w3 = ADDU(17, 2, 0)
        text = '\n'.join([
            '@80010000 Alpha_Run',
            f'80010000 {_word_hex_le(w0)} lui v0,0x8001',
            f'80010004 {_word_hex_le(w1)} lw a0,-0x20(v0)',
            f'80010008 {_word_hex_le(w2)} beq a0,v1,0x80010014',
            f'8001000c {_word_hex_le(w3)} _move s1,v0',
            '',
            '@80010020 Beta_Stop',
            f'80010020 {_word_hex_le(JR_RA)} jr ra',
            f'80010024 {_word_hex_le(NOP)} _nop',
        ])
        parsed = match_diff.read_retail(text)
        self.assertEqual(list(parsed.keys()), ['Alpha_Run', 'Beta_Stop'])
        self.assertEqual(
            parsed['Alpha_Run'],
            [
                (0x80010000, w0, 'lui v0,0x8001'),
                (0x80010004, w1, 'lw a0,-0x20(v0)'),
                (0x80010008, w2, 'beq a0,v1,0x80010014'),
                (0x8001000C, w3, '_move s1,v0'),
            ],
        )
        self.assertEqual(
            parsed['Beta_Stop'],
            [
                (0x80010020, JR_RA, 'jr ra'),
                (0x80010024, NOP, '_nop'),
            ],
        )

    def test_read_listing_handles_continuations_labels_comments_and_registers(self):
        listing = '\n'.join([
            '   10              \t.section .text.Alpha_Run,"ax",@progbits',
            '   11              \t.ent\tAlpha_Run',
            '   12              \tAlpha_Run:',
            '   13              \t.frame\t$sp,32,$31\t\t# vars= 0',
            '   14 0000 0100023C \tlui\t$2,%hi(g_Foo) # high part',
            '   15 0004 0000448C \tlw\t$4,%lo(g_Foo)($2) # DEBUG: expand',
            '   16              \t#nop # DEBUG: ignored comment line',
            '   17 0008 01000324 \tli\t$3,1\t\t\t# 0x1',
            '   18 000c 02008310 \tbeq\t$4,$3,$L42',
            '   19 0010 21884000 \tmove\t$17,$2',
            '   20              \t$L42:',
            '   21              \t$L43:',
            '   22 0014 00001D27 \taddiu\t$sp,$sp,-16',
            '   23      AABBCCDD ',
            '   24 001c 0800E003 \tjr\t$31',
            '   25 0020 21F0C003 \taddu\t$fp,$30,$0',
            '   26              \t.end\tAlpha_Run',
        ])
        parsed = match_diff.read_listing(listing)
        self.assertEqual(list(parsed.keys()), ['Alpha_Run'])
        self.assertEqual(
            parsed['Alpha_Run'],
            [
                ('lui v0,%hi(g_Foo)', ()),
                ('lw a0,%lo(g_Foo)(v0)', ()),
                ('li v1,1', ()),
                ('beq a0,v1,$L42', ()),
                ('move s1,v0', ()),
                ('addiu sp,sp,-16', ('$L42', '$L43')),
                ('"', ()),
                ('jr ra', ()),
                ('addu s8,s8,zero', ()),
            ],
        )

    def test_read_listing_all_register_names_and_preserves_quotes_and_local_labels(self):
        listing = '\n'.join([
            '    1              \t.ent\tReg_Check',
            '    2              \tReg_Check:',
            '    3 0000 00000000 \top\t$0,$1,$2,$3,$4,$5,$6,$7',
            '    4 0004 00000000 \top\t$8,$9,$10,$11,$12,$13,$14,$15',
            '    5 0008 00000000 \top\t$16,$17,$18,$19,$20,$21,$22,$23',
            '    6 000c 00000000 \top\t$24,$25,$26,$27,$28,$29,$30,$31',
            '    7 0010 00000000 \tbeq\t$sp,$fp,$L1666 # "$1 not a comment # still text"',
            '    8 0014 00000000 \t.ascii\t"keep # hash" # strip this',
            '    9              \t.end\tReg_Check',
        ])
        parsed = match_diff.read_listing(listing)
        texts = [t for t, _ in parsed['Reg_Check']]
        self.assertEqual(texts[0], 'op zero,at,v0,v1,a0,a1,a2,a3')
        self.assertEqual(texts[1], 'op t0,t1,t2,t3,t4,t5,t6,t7')
        self.assertEqual(texts[2], 'op s0,s1,s2,s3,s4,s5,s6,s7')
        self.assertEqual(texts[3], 'op t8,t9,k0,k1,gp,sp,s8,ra')
        self.assertEqual(texts[4], 'beq sp,s8,$L1666')
        self.assertEqual(texts[5], '.ascii "keep # hash"')


class AlignAndMarksTests(unittest.TestCase):
    def test_inserted_instruction_shifts_branch_target_still_matches(self):
        base = 0x80020000
        # Retail:
        # 0: beq a0, v0, +1  -> target = base + 4 + 4 = base + 8 (idx 2)
        # 1: nop
        # 2: jr ra
        # 3: nop
        r_words = [BEQ(4, 2, 1), NOP, JR_RA, NOP]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]

        # Ours inserts an extra addiu before jr ra, so beq distance becomes +2 -> target = base + 12 (idx 3)
        o_words = [BEQ(4, 2, 2), NOP, ADDIU(2, 2, 1), JR_RA, NOP]

        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(pairs, [(0, 0), (1, 1), (None, 2), (2, 3), (3, 4)])
        row_marks = match_diff.marks(retail, o_words, pairs, base)
        self.assertEqual(row_marks, [' ', ' ', '>', ' ', ' '])

    def test_register_only_difference_marked_r(self):
        base = 0x80020100
        r_words = [ADDU(2, 4, 5), JR_RA]
        o_words = [ADDU(3, 4, 5), JR_RA]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]

        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(pairs, [(0, 0), (1, 1)])
        self.assertEqual(match_diff.marks(retail, o_words, pairs, base), ['r', ' '])

    def test_different_instruction_marked_bang(self):
        base = 0x80020200
        r_words = [ADDU(2, 4, 5), JR_RA]
        o_words = [SUBU(2, 4, 5), JR_RA]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]

        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(pairs, [(0, 0), (1, 1)])
        self.assertEqual(match_diff.marks(retail, o_words, pairs, base), ['!', ' '])

    def test_regimm_different_rt_marked_bang(self):
        base = 0x80020280
        r_words = [BLTZ(4, 1), NOP, JR_RA]
        o_words = [BGEZ(4, 1), NOP, JR_RA]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]

        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(match_diff.marks(retail, o_words, pairs, base), ['!', ' ', ' '])

    def test_branch_to_different_aligned_row_marked_b(self):
        base = 0x80020300
        # Retail jumps to idx 2 (offset +1); ours jumps to idx 3 (offset +2).
        r_words = [BEQ(4, 2, 1), NOP, ADDIU(2, 0, 1), JR_RA]
        o_words = [BEQ(4, 2, 2), NOP, ADDIU(2, 0, 1), JR_RA]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]

        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(pairs, [(0, 0), (1, 1), (2, 2), (3, 3)])
        self.assertEqual(match_diff.marks(retail, o_words, pairs, base), ['b', ' ', ' ', ' '])

    def test_jump_target_inside_and_outside_function(self):
        base = 0x80020400
        outside = 0x80030000
        # Shifted j inside function that lands on the same aligned pair -> ' '
        r_words = [J(base + 8), NOP, JR_RA]
        o_words = [J(base + 12), NOP, ADDIU(2, 0, 1), JR_RA]
        retail = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_words)]
        pairs = match_diff.align(r_words, o_words)
        self.assertEqual(match_diff.marks(retail, o_words, pairs, base), [' ', ' ', '>', ' '])

        # j to different outside addresses -> 'b'
        r_out = [J(outside), NOP]
        o_out = [J(outside + 4), NOP]
        retail_out = [(base + 4 * i, w, f'r{i}') for i, w in enumerate(r_out)]
        pairs_out = match_diff.align(r_out, o_out)
        self.assertEqual(match_diff.marks(retail_out, o_out, pairs_out, base), ['b', ' '])


class FormatDiffTests(unittest.TestCase):
    def test_exact_function_prints_no_differences(self):
        base = 0x80040000
        words = [ADDIU(2, 0, 7), JR_RA, NOP]
        retail = [(base + 4 * i, w, f'insn{i}') for i, w in enumerate(words)]
        listing = [(f'insn{i}', ()) for i in range(len(words))]

        out = match_diff.format_diff('Exact_Fn', retail, words, listing)
        self.assertEqual(
            out,
            'Exact_Fn  exact 3 of 3 words, size 0xc retail / 0xc ours, 0 differing rows\n'
            '   no differences',
        )

    def test_context_skipping_prints_ellipsis_and_labels(self):
        base = 0x80041000
        r_words = [ADDIU(2, 0, i) for i in range(10)]
        o_words = list(r_words)
        o_words[5] = ADDIU(3, 0, 5)  # register diff at row 5

        retail = [(base + 4 * i, w, f'addiu v0,zero,{i}') for i, w in enumerate(r_words)]
        listing = [
            (f'addiu v0,zero,{i}', ('$L5',) if i == 5 else ())
            for i in range(10)
        ]

        out = match_diff.format_diff('Ctx_Fn', retail, o_words, listing, context=1)
        lines = out.splitlines()
        self.assertEqual(
            lines[0],
            'Ctx_Fn  exact 9 of 10 words, size 0x28 retail / 0x28 ours, 1 differing rows',
        )
        self.assertEqual(lines[1], '   ...')
        self.assertIn('$L5:', out)
        self.assertEqual(lines[-1], '   ...')
        # Rows 4, 5, 6 visible (plus label line for row 5), rows 0..3 and 7..9 skipped.
        self.assertTrue(any(line.startswith('r 1014 ') for line in lines))
        self.assertFalse(any(line.startswith('  1000 ') for line in lines))
        self.assertFalse(any(line.startswith('  1024 ') for line in lines))


class CliTests(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmp.name)

    def tearDown(self):
        self._tmp.cleanup()

    def _run_cli(self, *args):
        return subprocess.run(
            [sys.executable, '-B', str(SCRIPT), *map(str, args)],
            capture_output=True,
            text=True,
            encoding='utf-8',
        )

    def _write_fixture(self):
        base = 0x80050000
        w0 = ADDIU(2, 0, 1)
        w1 = JR_RA
        w2 = NOP
        retail_path = self.tmp / 'retail.txt'
        retail_path.write_text(
            '\n'.join([
                '@80050000 Sample_Update',
                f'80050000 {_word_hex_le(w0)} addiu v0,zero,0x1',
                f'80050004 {_word_hex_le(w1)} jr ra',
                f'80050008 {_word_hex_le(w2)} _nop',
                '@80050010 Sample_Init',
                f'80050010 {_word_hex_le(w1)} jr ra',
                f'80050014 {_word_hex_le(w2)} _nop',
            ]),
            encoding='utf-8',
        )
        listing_path = self.tmp / 'build.lst'
        listing_path.write_text(
            '\n'.join([
                '    1              \t.ent\tSample_Update',
                '    2              \tSample_Update:',
                '    3 0000 01000224 \taddiu\t$2,$0,1',
                '    4 0004 0800E003 \tjr\t$31',
                '    5 0008 00000000 \tnop',
                '    6              \t.end\tSample_Update',
                '    7              \t.ent\tSample_Init',
                '    8              \tSample_Init:',
                '    9 0000 0800E003 \tjr\t$31',
                '   10 0004 00000000 \tnop',
                '   11              \t.end\tSample_Init',
            ]),
            encoding='utf-8',
        )
        words_path = self.tmp / 'words.json'
        words_path.write_text(
            json.dumps({
                'Sample_Update': {'address': base, 'words': [ADDIU(3, 0, 1), w1, w2]},
                'Sample_Init': {'address': base + 0x10, 'words': [w1, w2]},
            }),
            encoding='utf-8',
        )
        return retail_path, listing_path, words_path

    def test_cli_full_and_exact_output(self):
        retail_path, listing_path, words_path = self._write_fixture()
        res = self._run_cli(
            'Sample_Update',
            'Sample_Init',
            '--retail', retail_path,
            '--listing', listing_path,
            '--words', words_path,
            '--full',
        )
        self.assertEqual(res.returncode, 0, msg=res.stderr)
        self.assertIn('Sample_Update  exact 2 of 3 words, size 0xc retail / 0xc ours, 1 differing rows', res.stdout)
        self.assertIn('Sample_Init  exact 2 of 2 words, size 0x8 retail / 0x8 ours, 0 differing rows', res.stdout)
        self.assertIn('   no differences', res.stdout)

    def test_cli_unknown_name_exits_with_close_matches(self):
        retail_path, listing_path, words_path = self._write_fixture()
        res = self._run_cli(
            'Sample_Updat',
            '--retail', retail_path,
            '--listing', listing_path,
            '--words', words_path,
        )
        self.assertNotEqual(res.returncode, 0)
        self.assertIn('Sample_Updat', res.stderr)
        self.assertIn('Sample_Update', res.stderr)


if __name__ == '__main__':
    unittest.main()
