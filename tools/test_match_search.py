"""Unit tests for tools/match_search.py."""

from pathlib import Path
import sys
import tempfile
import unittest

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import match_search  # noqa: E402


def _rtype(rs: int, rt: int, rd: int, shamt: int, funct: int) -> int:
    return ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | ((rd & 0x1F) << 11) | ((shamt & 0x1F) << 6) | (funct & 0x3F)


def _itype(op: int, rs: int, rt: int, imm: int) -> int:
    return ((op & 0x3F) << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | (imm & 0xFFFF)


def _jtype(op: int, target_addr: int) -> int:
    return ((op & 0x3F) << 26) | ((target_addr >> 2) & 0x03FFFFFF)


# Synthetic MIPS instruction constructors (no game data).
NOP = 0x00000000
ADDU = lambda rd, rs, rt: _rtype(rs, rt, rd, 0, 0x21)
JR_RA = _rtype(31, 0, 0, 0, 0x08)
ADDIU = lambda rt, rs, imm: _itype(0x09, rs, rt, imm)
LW = lambda rt, rs, imm: _itype(0x23, rs, rt, imm)
BEQ = lambda rs, rt, offset_words: _itype(0x04, rs, rt, offset_words)
JAL = lambda target_addr: _jtype(0x03, target_addr)


class PenaltyTests(unittest.TestCase):
    def test_identical_words_score_zero(self):
        words = [ADDIU(2, 0, 1), ADDU(2, 2, 4), JR_RA, NOP]
        self.assertEqual(match_search.penalty(words, list(words)), 0)

    def test_register_diff_cheaper_than_inserted_instruction(self):
        retail = [ADDU(2, 4, 5), JR_RA, NOP]
        reg_diff = [ADDU(3, 4, 5), JR_RA, NOP]
        inserted = [ADDU(2, 4, 5), ADDIU(6, 0, 1), JR_RA, NOP]

        p_reg = match_search.penalty(retail, reg_diff)
        p_ins = match_search.penalty(retail, inserted)
        self.assertGreater(p_reg, 0)
        self.assertLess(p_reg, p_ins)

    def test_branch_and_stack_immediates_cheaper_than_jal_diff(self):
        retail = [BEQ(4, 5, 1), LW(2, 29, 0x10), JAL(0x80090000), JR_RA]
        branch_diff = [BEQ(4, 5, 2), LW(2, 29, 0x10), JAL(0x80090000), JR_RA]
        stack_diff = [BEQ(4, 5, 1), LW(2, 29, 0x14), JAL(0x80090000), JR_RA]
        jal_diff = [BEQ(4, 5, 1), LW(2, 29, 0x10), JAL(0x80090010), JR_RA]

        self.assertLess(match_search.penalty(retail, branch_diff), match_search.penalty(retail, stack_diff))
        self.assertLess(match_search.penalty(retail, stack_diff), match_search.penalty(retail, jal_diff))


class SpanAndHunkTests(unittest.TestCase):
    def test_func_span_skips_prototype_and_extracts_exact_body(self):
        src = (
            'void Alpha(s32 x);\n'
            '\n'
            'void Alpha(s32 x) {\n'
            '    if (x) {\n'
            '        return;\n'
            '    }\n'
            '}\n'
            '\n'
            's32 Beta(void)\n'
            '{\n'
            '    return 1;\n'
            '}'
        )
        a0, a1 = match_search.func_span(src, 'Alpha')
        self.assertEqual(src[a0:a1], 'void Alpha(s32 x) {\n    if (x) {\n        return;\n    }\n}\n')

        b0, b1 = match_search.func_span(src, 'Beta')
        self.assertEqual(src[b0:b1], 's32 Beta(void)\n{\n    return 1;\n}')

        with self.assertRaises(KeyError):
            match_search.func_span(src, 'Missing')

    def test_preprocessed_spans_and_strip_gcc_extensions(self):
        pre = (
            'typedef int s32;\n'
            'static inline s32 Helper(s32 x) { return x; }\n'
            'void __attribute__((noinline)) Alpha(s32 a) {\n'
            '    s32 s = "ignored } brace";\n'
            '}\n'
            'void Beta(void) { Alpha(1); }\n'
        )
        spans = match_search.preprocessed_spans(pre)
        self.assertEqual(set(spans.keys()), {'Helper', 'Alpha', 'Beta'})
        _s, open_b, end = spans['Alpha']
        self.assertTrue(pre[open_b:end].startswith('{'))
        self.assertTrue(pre[open_b:end].endswith('}'))

    def test_hunk_and_merge_non_overlapping_and_overlapping(self):
        base = '\n'.join([
            'void Foo(void) {',
            '    s32 a = 1;',
            '    s32 b = 2;',
            '    s32 c = 3;',
            '    a = a + b;',
            '}',
        ])
        v1 = base.replace('s32 a = 1;', 's16 a = 1;')
        v2 = base.replace('a = a + b;', 'a = b + a;')
        v3 = base.replace('s32 a = 1;', 'u32 a = 1;')

        h1 = match_search.hunk(base, v1)
        h2 = match_search.hunk(base, v2)
        h3 = match_search.hunk(base, v3)

        # Non-overlapping h1 and h2 both merge cleanly.
        merged = match_search.merge_hunks(base, [h1, h2])
        self.assertIn('s16 a = 1;', merged)
        self.assertIn('a = b + a;', merged)

        # Overlapping h3 (same line as h1) is skipped when h1 comes first.
        merged_overlap = match_search.merge_hunks(base, [h1, h3, h2])
        self.assertIn('s16 a = 1;', merged_overlap)
        self.assertNotIn('u32 a = 1;', merged_overlap)
        self.assertIn('a = b + a;', merged_overlap)


class RewriteTests(unittest.TestCase):
    def test_rewrite_local_types_and_split_multi_decl(self):
        fn = (
            'void F(void) {\n'
            '    s32 x = 0;\n'
            '    s16 a, b;\n'
            '    s32 *p = 0;\n'
            '}\n'
        )
        type_muts = list(match_search.rewrite_local_types(fn))
        labels = [k for k, _ in type_muts]
        self.assertIn('type x:u16', labels)
        self.assertIn('types a, b:s32', labels)
        self.assertFalse(any('p:' in k for k in labels))

        split_muts = list(match_search.rewrite_split_multi_decl(fn))
        self.assertEqual(len(split_muts), 1)
        self.assertIn('    s16 a;\n    s16 b;\n', split_muts[0][1])

    def test_rewrite_inline_local_positive_and_negatives(self):
        ok_fn = (
            'void F(void) {\n'
            '    Foo *p = &g_State;\n'
            '    s32 k = a + 1;\n'
            '    p->x = k;\n'
            '}\n'
        )
        muts = dict(match_search.rewrite_inline_local(ok_fn))
        self.assertIn('inline p', muts)
        self.assertIn('g_State.x = k;', muts['inline p'])
        self.assertIn('inline k', muts)
        self.assertIn('p->x = (a + 1);', muts['inline k'])

        # Negative: reassigned local must not be inlined.
        reassigned = (
            'void F(void) {\n'
            '    s32 k = 1;\n'
            '    k += 2;\n'
            '    g_Out = k;\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_inline_local(reassigned)), [])

        # Negative: address-taken local must not be inlined.
        addr_taken = (
            'void F(void) {\n'
            '    s32 k = 1;\n'
            '    Take(&k);\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_inline_local(addr_taken)), [])

        # Negative: variable read in initialiser is modified later.
        mutated_dep = (
            'void F(s32 a) {\n'
            '    s32 old = a;\n'
            '    a = 5;\n'
            '    g_Out = old;\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_inline_local(mutated_dep)), [])

    def test_rewrite_split_local_init_positive_and_negative(self):
        ok_fn = (
            'void F(void) {\n'
            '    s32 a = 1;\n'
            '    s32 b;\n'
            '    b = a;\n'
            '}\n'
        )
        muts = dict(match_search.rewrite_split_local_init(ok_fn))
        self.assertIn('split a', muts)
        self.assertIn('    s32 a;\n    s32 b;\n    a = 1;\n    b = a;\n', muts['split a'])

        # Negative: next declaration depends on `a`.
        dep_fn = (
            'void F(void) {\n'
            '    s32 a = 1;\n'
            '    s32 b = a + 2;\n'
            '    g_Out = b;\n'
            '}\n'
        )
        self.assertNotIn('split a', dict(match_search.rewrite_split_local_init(dep_fn)))

    def test_rewrite_swap_independent_statements(self):
        fn = (
            'void F(Foo *p) {\n'
            '    s32 a;\n'
            '    s32 b;\n'
            '    a = 1;\n'
            '    b = 2;\n'
            '    p->x = a;\n'
            '    p->y = b;\n'
            '}\n'
        )
        muts = [x for _k, x in match_search.rewrite_swap_statements(fn)]
        self.assertTrue(any('    b = 2;\n    a = 1;\n' in x for x in muts))
        self.assertTrue(any('    p->y = b;\n    p->x = a;\n' in x for x in muts))

    def test_rewrite_swap_blocks_dependent_statements(self):
        cases = [
            # RAW dependency
            'void F(void) {\n    s32 a;\n    s32 b;\n    a = 1;\n    b = a;\n}\n',
            # WAR dependency
            'void F(void) {\n    s32 a;\n    s32 b;\n    b = a;\n    a = 1;\n}\n',
            # WAW dependency
            'void F(void) {\n    s32 a;\n    a = 1;\n    a = 2;\n}\n',
            # Increment dependency
            'void F(void) {\n    s32 a;\n    s32 b;\n    a++;\n    b = a;\n}\n',
            # Pointer reassignment vs dereference
            'void F(Foo *p, Foo *q) {\n    p->x = 1;\n    p = q;\n}\n',
            # Potentially aliasing pointers
            'void F(Foo *p, Foo *q) {\n    p->x = 1;\n    q->x = 2;\n}\n',
            # Declaration must not swap with statement (C89)
            'void F(void) {\n    s32 a = 1;\n    g_Out = 2;\n}\n',
        ]
        for fn in cases:
            swaps = [x for k, x in match_search.rewrite_swap_statements(fn) if k == 'swap']
            # Filter out swapping the two empty declarations `s32 a;` / `s32 b;`
            body_swaps = [
                x for x in swaps
                if 's32 b;\n    s32 a;' not in x
            ]
            self.assertEqual(body_swaps, [], msg=f'unexpectedly swapped:\n{fn}\n->\n{body_swaps}')

    def test_rewrite_swap_blocks_observable_calls_but_allows_pure_local(self):
        # Global write must not cross a call.
        global_call = (
            'void F(void) {\n'
            '    g_Flag = 1;\n'
            '    DoWork();\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_swap_statements(global_call)), [])

        # Pointer write must not cross a call.
        ptr_call = (
            'void F(Foo *p) {\n'
            '    p->x = 1;\n'
            '    DoWork();\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_swap_statements(ptr_call)), [])

        # Address-taken local must not cross a call.
        addr_call = (
            'void F(void) {\n'
            '    s32 x;\n'
            '    Take(&x);\n'
            '    x = 1;\n'
            '    DoWork();\n'
            '}\n'
        )
        muts = [x for _, x in match_search.rewrite_swap_statements(addr_call)]
        self.assertFalse(any('    DoWork();\n    x = 1;\n' in x for x in muts))

        # Pure non-address-taken local independent of the call may swap.
        pure_local = (
            'void F(s32 y) {\n'
            '    s32 x;\n'
            '    x = y + 1;\n'
            '    DoWork();\n'
            '}\n'
        )
        muts = [x for _, x in match_search.rewrite_swap_statements(pure_local)]
        self.assertTrue(any('    DoWork();\n    x = y + 1;\n' in x for x in muts))

    def test_rewrite_swap_does_not_split_braceless_bodies(self):
        braceless_if = (
            'void F(s32 c) {\n'
            '    s32 a;\n'
            '    s32 b;\n'
            '    if (c)\n'
            '        a = 1;\n'
            '    b = 2;\n'
            '}\n'
        )
        swaps = [x for _, x in match_search.rewrite_swap_statements(braceless_if) if 's32 b;\n    s32 a;' not in x]
        self.assertEqual(swaps, [])

        braceless_if_comment = (
            'void F(s32 c) {\n'
            '    s32 a;\n'
            '    s32 b;\n'
            '    if (c) /* comment */\n'
            '    a = 1;\n'
            '    b = 2;\n'
            '}\n'
        )
        swaps = [
            x for _, x in match_search.rewrite_swap_statements(braceless_if_comment)
            if 's32 b;\n    s32 a;' not in x
        ]
        self.assertEqual(swaps, [])

        braceless_for = (
            'void F(s32 n) {\n'
            '    s32 i;\n'
            '    s32 a;\n'
            '    s32 b;\n'
            '    for (i = 0; i < n; i++)\n'
            '    a = 1;\n'
            '    b = 2;\n'
            '}\n'
        )
        swaps = [x for _, x in match_search.rewrite_swap_statements(braceless_for) if 'b = 2;\n    a = 1;' in x]
        self.assertEqual(swaps, [])

        single_line_if = (
            'void F(s32 c) {\n'
            '    s32 a;\n'
            '    s32 b;\n'
            '    if (c) a = 1;\n'
            '    b = 2;\n'
            '}\n'
        )
        swaps = [x for _, x in match_search.rewrite_swap_statements(single_line_if) if 'b = 2;\n    if (c)' in x]
        self.assertEqual(swaps, [])

    def test_rewrite_chained_assign(self):
        fn = (
            'void F(void) {\n'
            '    a = b = 0;\n'
            '}\n'
        )
        muts = dict(match_search.rewrite_chained_assign(fn))
        self.assertIn('chain swap', muts)
        self.assertIn('    b = a = 0;\n', muts['chain swap'])
        self.assertIn('unchain', muts)
        self.assertIn('    a = 0;\n    b = 0;\n', muts['unchain'])

        # Negative: call in RHS must not be unchained (would call twice).
        call_fn = 'void F(void) {\n    a = b = MakeVal();\n}\n'
        muts_call = dict(match_search.rewrite_chained_assign(call_fn))
        self.assertIn('chain swap', muts_call)
        self.assertNotIn('unchain', muts_call)

    def test_rewrite_commutative_and_associativity(self):
        fn = (
            'void F(void) {\n'
            '    x = a + b;\n'
            '    y = a + b * c;\n'
            '    z = a + b - c;\n'
            '    w = a + (b - c);\n'
            '    q = a + (b ? c : d);\n'
            '}\n'
        )
        comm = [x for _, x in match_search.rewrite_commutative(fn)]
        self.assertTrue(any('    x = b + a;\n' in x for x in comm))
        # Must not break precedence in `a + b * c`.
        self.assertFalse(any('    y = b + a * c;\n' in x for x in comm))

        assoc = list(match_search.rewrite_associativity(fn))
        self.assertTrue(any(k == 'assoc' and '    z = a + (b - c);\n' in x for k, x in assoc))
        self.assertTrue(any(k == 'unassoc' and '    w = a + b - c;\n' in x for k, x in assoc))
        # Must not drop parens around ternary operator.
        self.assertFalse(any('    q = a + b ? c : d;\n' in x for _, x in assoc))

    def test_rewrite_remove_cast_and_expand_compound(self):
        fn = (
            'void F(void) {\n'
            '    x = (s16)y;\n'
            '    x += z + 1;\n'
            '}\n'
        )
        uncast = list(match_search.rewrite_remove_cast(fn))
        self.assertEqual(len(uncast), 1)
        self.assertIn('    x = y;\n', uncast[0][1])

        expand = list(match_search.rewrite_expand_compound(fn))
        self.assertEqual(len(expand), 1)
        self.assertIn('    x = x + (z + 1);\n', expand[0][1])

    def test_rewrite_tail_duplicate_positive_and_negative(self):
        ok_fn = (
            'void F(s32 c) {\n'
            '    if (c) {\n'
            '        a = 1;\n'
            '    } else {\n'
            '        a = 2;\n'
            '    }\n'
            '    b = a;\n'
            '}\n'
        )
        muts = list(match_search.rewrite_tail_duplicate(ok_fn))
        self.assertEqual(len(muts), 1)
        expected = (
            'void F(s32 c) {\n'
            '    if (c) {\n'
            '        a = 1;\n'
            '        b = a;\n'
            '    } else {\n'
            '        a = 2;\n'
            '        b = a;\n'
            '    }\n'
            '}\n'
        )
        self.assertEqual(muts[0][1], expected)

        # Negative: early return in one arm prevents tail duplication.
        early_ret = (
            'void F(s32 c) {\n'
            '    if (c) {\n'
            '        return;\n'
            '    } else {\n'
            '        a = 2;\n'
            '    }\n'
            '    b = a;\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_tail_duplicate(early_ret)), [])

    def test_rewrite_flip_comparison_positive_and_negative(self):
        ok_fn = (
            'void F(s32 a, s32 b) {\n'
            '    if (a < b) {\n'
            '        g_Out = 1;\n'
            '    }\n'
            '}\n'
        )
        muts = list(match_search.rewrite_flip_comparison(ok_fn))
        self.assertEqual(len(muts), 1)
        self.assertIn('    if (b > a) {\n', muts[0][1])

        neg_fn = (
            'void F(s32 a, s32 b) {\n'
            '    if (a < b && b < 10) {\n'
            '        g_Out = 1;\n'
            '    }\n'
            '    if (GetA() < GetB()) {\n'
            '        g_Out = 2;\n'
            '    }\n'
            '}\n'
        )
        self.assertEqual(list(match_search.rewrite_flip_comparison(neg_fn)), [])


class ApplyAndCliTests(unittest.TestCase):
    def test_apply_improvements_skips_modified_functions(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / 'unit.c'
            orig_a = 'void A(void) {\n    x = 1;\n}\n'
            orig_b = 'void B(void) {\n    y = 2;\n}\n'
            # Simulate user editing B while search ran.
            edited_b = 'void B(void) {\n    y = 99;\n}\n'
            src.write_text(orig_a + '\n' + edited_b, encoding='utf-8', newline='\n')

            applied, skipped = match_search.apply_improvements(
                src,
                originals={'A': orig_a, 'B': orig_b},
                improved={'A': 'void A(void) {\n    x = 10;\n}\n', 'B': 'void B(void) {\n    y = 20;\n}\n'},
            )
            self.assertEqual(applied, ['A'])
            self.assertEqual(skipped, ['B'])
            result = src.read_text(encoding='utf-8')
            self.assertIn('x = 10;', result)
            self.assertIn('y = 99;', result)

    def test_cli_parser_defaults_and_flags(self):
        parser = match_search.build_parser()
        args = parser.parse_args(['game_flow_retail', 'FnA', 'FnB', '--minutes', '5', '--workers', '4', '--apply'])
        self.assertEqual(args.program, 'game_flow_retail')
        self.assertEqual(args.names, ['FnA', 'FnB'])
        self.assertEqual(args.minutes, 5.0)
        self.assertEqual(args.workers, 4)
        self.assertTrue(args.apply)
        self.assertIsNone(args.source)


if __name__ == '__main__':
    unittest.main()
