"""Unit tests for tools/psyq_object.py and tools/psyq_match_library.py."""
import struct
import sys
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))

import psyq_match_library as pm  # noqa: E402
import psyq_object as po  # noqa: E402

BASE = 0x80010000
SPAN = (BASE + 0x0100, BASE + 0x3000)

REL_CODES = {kind: code for code, kind in po.RELOCATIONS.items()}
OP_CODES = {op: code for code, op in po.OPERATORS.items()}

NOP = 0x00000000
JR_RA = 0x03E00008
JAL = 0x0C000000


def lui(rt, imm=0):
    return 0x3C000000 | ((rt & 31) << 16) | (imm & 0xFFFF)


def addiu(rt, rs, imm=0):
    return 0x24000000 | ((rs & 31) << 21) | ((rt & 31) << 16) | (imm & 0xFFFF)


def lw(rt, rs, imm=0):
    return 0x8C000000 | ((rs & 31) << 21) | ((rt & 31) << 16) | (imm & 0xFFFF)


def words_bytes(*words):
    return struct.pack(f'<{len(words)}I', *words)


def make_body(count, seed):
    """Build `count` realistic MIPS words (ending in jr ra; nop when count >= 2)."""
    if count < 2:
        return [addiu(2, 0, seed & 0xFFFF)] * count
    body = [addiu(4 + (i % 4), 4 + ((i + 1) % 4), (seed * 37 + i * 13 + 1) & 0x7FFF) for i in range(count - 2)]
    body += [JR_RA, NOP]
    return body


def _text(name):
    raw = name.encode('latin-1')
    return bytes([len(raw)]) + raw


def encode_expr(expr):
    """Encode an expression tree in LNK format (right operand first for binary operators)."""
    tag = expr[0]
    if tag == 'number':
        return struct.pack('<BI', 0, expr[1] & 0xFFFFFFFF)
    if tag == 'symbol':
        return struct.pack('<BH', 2, expr[1])
    if tag == 'section':
        return struct.pack('<BH', 4, expr[1])
    if tag == 'start':
        return struct.pack('<BH', 12, expr[1])
    if tag == 'end':
        return struct.pack('<BH', 22, expr[1])
    if tag in OP_CODES:
        return bytes([OP_CODES[tag]]) + encode_expr(expr[2]) + encode_expr(expr[1])
    raise ValueError(f'unsupported expression {expr!r}')


def rec_section(index, name, group=0, align=4):
    return struct.pack('<BHHB', 16, index, group, align) + _text(name)


def rec_switch(index):
    return struct.pack('<BH', 6, index)


def rec_bytes(raw):
    return struct.pack('<BH', 2, len(raw)) + raw


def rec_zeroes(size):
    return struct.pack('<BI', 8, size)


def rec_reloc(kind, offset, expr):
    code = REL_CODES[kind] if isinstance(kind, str) else kind
    return struct.pack('<BBH', 10, code, offset) + encode_expr(expr)


def rec_export(number, section, offset, name):
    return struct.pack('<BHHI', 12, number, section, offset) + _text(name)


def rec_import(number, name):
    return struct.pack('<BH', 14, number) + _text(name)


def rec_local(section, offset, name):
    return struct.pack('<BHI', 18, section, offset) + _text(name)


def rec_common(number, section, size, name):
    return struct.pack('<BHHI', 48, number, section, size) + _text(name)


def build_lnk(records, version=2, append_end=True):
    """Build the raw bytes of one PsyQ LNK object from encoded records."""
    end = b'\x00' if append_end else b''
    return b'LNK' + bytes([version]) + b''.join(records) + end


def build_lib(modules):
    """Build the raw bytes of one PsyQ LIB archive from [(name, obj_bytes, exports)]."""
    out = bytearray(b'LIB\x01')
    for entry in modules:
        name, obj_bytes = entry[0], entry[1]
        exports = entry[2] if len(entry) > 2 else ()
        export_blob = b''.join(_text(e) for e in exports) + b'\x00'
        offset = 20 + len(export_blob)
        size = offset + len(obj_bytes)
        out += name.encode('latin-1').ljust(8, b' ')[:8]
        out += struct.pack('<III', 0, offset, size)
        out += export_blob + obj_bytes
    return bytes(out)


def link_image(placements, externals=None, size=0x4000, base=BASE):
    """Link [(Object, {section_index_or_name: addr})] into a bytearray program image."""
    image = bytearray(size)
    symbols = dict(externals or {})
    resolved = []
    for obj, layout in placements:
        sec_addrs = {}
        for key, addr in layout.items():
            idx = key if isinstance(key, int) else obj.section(key).index
            sec_addrs[idx] = addr
            sec = obj.sections[idx]
            if sec.data:
                at = addr - base
                image[at:at + len(sec.data)] = sec.data
        for sym, (idx, off) in obj.exports.items():
            if idx in sec_addrs:
                symbols[sym] = sec_addrs[idx] + off
        resolved.append((obj, sec_addrs))

    for obj, sec_addrs in resolved:
        def lookup(variable, sec_addrs=sec_addrs, obj=obj):
            if variable[0] == 'section':
                return sec_addrs.get(variable[1])
            if variable[0] == 'symbol':
                if variable[1] in obj.exports:
                    idx, off = obj.exports[variable[1]]
                    if idx in sec_addrs:
                        return sec_addrs[idx] + off
                return symbols.get(variable[1])
            return None

        for idx, addr in sec_addrs.items():
            for rel in obj.sections[idx].relocations:
                val = po.evaluate(rel.value, lookup)
                if val is None:
                    raise ValueError(f'unresolved relocation {rel} in {obj.name}')
                field_val = {
                    po.REL32: val & 0xFFFFFFFF,
                    po.REL26: (val >> 2) & 0x03FFFFFF,
                    po.HI16: ((val + 0x8000) >> 16) & 0xFFFF,
                    po.LO16: val & 0xFFFF,
                    po.GP16: val & 0xFFFF,
                }[rel.kind]
                at = addr + rel.offset - base
                word = struct.unpack_from('<I', image, at)[0]
                mask = po.FIELD_MASK[rel.kind]
                word = (word & ~mask) | (field_val & mask)
                struct.pack_into('<I', image, at, word)
    return image


def simple_object(name, export_name, words, relocs=(), imports=(), data=None, data_relocs=()):
    """Build and parse a typical object with .text and optional .data."""
    recs = [rec_section(1, '.text')]
    if data is not None:
        recs.append(rec_section(2, '.data'))
    recs.append(rec_export(1, 1, 0, export_name))
    for num, sym in enumerate(imports, start=2):
        recs.append(rec_import(num, sym))
    recs.append(rec_switch(1))
    recs.append(rec_bytes(words_bytes(*words)))
    for kind, off, expr in relocs:
        recs.append(rec_reloc(kind, off, expr))
    if data is not None:
        recs.append(rec_switch(2))
        recs.append(rec_bytes(data))
        for kind, off, expr in data_relocs:
            recs.append(rec_reloc(kind, off, expr))
    return po.parse_object(build_lnk(recs), name)


class PsyqObjectTests(unittest.TestCase):
    """Tests for tools/psyq_object.py."""

    def test_01_parse(self):
        """Parse sections, exports, imports, common, locals, multi-chunk relocations, .bss, and addend."""
        raw = build_lnk([
            rec_section(1, '.text', align=4),
            rec_section(2, '.data', align=4),
            rec_section(3, '.bss', align=4),
            rec_export(1, 1, 0, 'main_fn'),
            rec_import(2, 'ext_fn'),
            rec_common(3, 3, 16, 'shared_buf'),
            rec_local(1, 8, 'helper_lbl'),
            rec_switch(1),
            rec_bytes(words_bytes(addiu(2, 0, 1), JAL)),
            rec_reloc(po.REL26, 4, ('symbol', 2)),
            rec_bytes(words_bytes(lui(4), addiu(4, 4), JR_RA, NOP)),
            rec_reloc(po.HI16, 0, ('+', ('symbol', 2), ('number', 8))),
            rec_reloc(po.LO16, 4, ('+', ('symbol', 2), ('number', 8))),
            rec_switch(2),
            rec_bytes(b'\x11\x22\x33\x44'),
            rec_switch(3),
            rec_zeroes(32),
        ])
        obj = po.parse_object(raw, 'sample')
        self.assertEqual(set(obj.sections), {1, 2, 3})
        self.assertEqual(obj.exports, {'main_fn': (1, 0)})
        self.assertEqual(obj.imports, {'ext_fn'})
        self.assertEqual(obj.common, {'shared_buf': (3, 16)})
        self.assertEqual(obj.locals, [('helper_lbl', 1, 8)])

        text = obj.section('.text')
        self.assertEqual(len(text.data), 24)
        self.assertEqual([r.offset for r in text.relocations], [4, 8, 12])
        self.assertEqual(text.relocations[1].simple, (('symbol', 'ext_fn'), 8))
        self.assertEqual(text.relocations[2].simple, (('symbol', 'ext_fn'), 8))

        bss = obj.section('.bss')
        self.assertEqual(bss.size, 32)
        self.assertEqual(len(bss.data), 0)

    def test_02_expressions(self):
        """Subtraction and division decode right-operand-first; simple() handles addends and rejects division."""
        raw = build_lnk([
            rec_section(1, '.text'),
            rec_import(1, 'sym'),
            rec_switch(1),
            rec_bytes(words_bytes(0, 0, 0, 0, 0)),
            rec_reloc(po.REL32, 0, ('-', ('number', 10), ('number', 3))),
            rec_reloc(po.REL32, 4, ('/', ('number', 20), ('number', 4))),
            rec_reloc(po.REL32, 8, ('+', ('symbol', 1), ('number', 8))),
            rec_reloc(po.REL32, 12, ('+', ('section', 1), ('number', 4))),
            rec_reloc(po.REL32, 16, ('/', ('symbol', 1), ('number', 4))),
        ])
        rels = po.parse_object(raw, 'exprs').section('.text').relocations
        self.assertEqual(po.evaluate(rels[0].value, lambda _v: None), 7)
        self.assertEqual(po.evaluate(rels[1].value, lambda _v: None), 5)
        self.assertEqual(po.simple(rels[2].value), (('symbol', 'sym'), 8))
        self.assertEqual(po.simple(rels[3].value), (('section', 1), 4))
        self.assertIsNone(po.simple(rels[4].value))

    def test_03_format_errors(self):
        """Unknown record, unknown relocation, unknown operator, and truncated file each raise FormatError."""
        unknown_record = build_lnk([bytes([99])])
        unknown_reloc = build_lnk([
            rec_section(1, '.text'),
            rec_switch(1),
            rec_bytes(words_bytes(NOP)),
            rec_reloc(99, 0, ('number', 0)),
        ])
        unknown_op = build_lnk([
            rec_section(1, '.text'),
            rec_switch(1),
            rec_bytes(words_bytes(NOP)),
            struct.pack('<BBHB', 10, REL_CODES[po.REL32], 0, 99),
        ])
        truncated = b'LNK\x02\x10\x01'

        for bad in (unknown_record, unknown_reloc, unknown_op, truncated):
            with self.assertRaises(po.FormatError):
                po.parse_object(bad, 'bad')

    def test_04_read_library(self):
        """read_library returns both modules and rejects impossible module sizes."""
        mod_a = build_lnk([rec_section(1, '.text'), rec_export(1, 1, 0, 'fn_a')])
        mod_b = build_lnk([rec_section(1, '.text'), rec_export(1, 1, 0, 'fn_b')])
        lib = build_lib([('MOD_A', mod_a, ['fn_a']), ('MOD_B', mod_b, ['fn_b'])])
        modules = po.read_library(lib)
        self.assertEqual(modules, [('MOD_A', mod_a), ('MOD_B', mod_b)])
        self.assertEqual(po.parse_object(modules[0][1], 'MOD_A').exports, {'fn_a': (1, 0)})
        self.assertEqual(po.parse_object(modules[1][1], 'MOD_B').exports, {'fn_b': (1, 0)})

        bad_size_small = b'LIB\x01' + b'BAD     ' + struct.pack('<III', 0, 24, 20)
        bad_size_overflow = b'LIB\x01' + b'BAD     ' + struct.pack('<III', 0, 20, 500)
        for bad in (bad_size_small, bad_size_overflow):
            with self.assertRaises(po.FormatError):
                po.read_library(bad)

    def test_05_template_masks(self):
        """template() zeroes only the relocated bits for every relocation kind and keeps all other bits 0xFF."""
        kinds = [po.REL32, po.REL26, po.HI16, po.LO16, po.GP16]
        words = [0x11223344, JAL, lui(4), addiu(4, 4), lw(5, 28), JR_RA]
        recs = [
            rec_section(1, '.text'),
            rec_import(1, 'target'),
            rec_switch(1),
            rec_bytes(words_bytes(*words)),
        ]
        for idx, kind in enumerate(kinds):
            recs.append(rec_reloc(kind, idx * 4, ('symbol', 1)))
        obj = po.parse_object(build_lnk(recs), 'masks')
        data, mask = po.template(obj.section('.text'))
        self.assertEqual(data, words_bytes(*words))
        expected = [~po.FIELD_MASK[k] & 0xFFFFFFFF for k in kinds] + [0xFFFFFFFF]
        actual = list(struct.unpack(f'<{len(words)}I', mask))
        self.assertEqual(actual, expected)


class PsyqMatchLibraryTests(unittest.TestCase):
    """Tests for tools/psyq_match_library.py."""

    def test_06_find(self):
        """find() locates an object despite differing relocated fields, finds duplicates, and skips unaligned hits."""
        words = [JAL, NOP, lui(4), addiu(4, 4), *make_body(8, seed=1)]
        obj = simple_object(
            'FIND', 'find_fn', words,
            relocs=[
                (po.REL26, 0, ('symbol', 2)),
                (po.HI16, 8, ('symbol', 2)),
                (po.LO16, 12, ('symbol', 2)),
            ],
            imports=['ext_target'],
        )
        addr1, addr2 = BASE + 0x0200, BASE + 0x0600
        image = link_image([(obj, {'.text': addr1})], externals={'ext_target': BASE + 0x2000})
        self.assertEqual(pm.find(obj, bytes(image), span=SPAN, base=BASE), [addr1])

        image2 = link_image(
            [(obj, {'.text': addr1}), (obj, {'.text': addr2})],
            externals={'ext_target': BASE + 0x2100},
        )
        self.assertEqual(pm.find(obj, bytes(image2), span=SPAN, base=BASE), [addr1, addr2])

        unaligned = bytearray(0x4000)
        unaligned[0x0202:0x0202 + len(obj.section('.text').data)] = obj.section('.text').data
        self.assertEqual(pm.find(obj, bytes(unaligned), span=SPAN, base=BASE), [])

    def test_07_changed_non_relocated_bits(self):
        """Changing a non-relocated byte, jal opcode, or lui register causes find() and match() to fail."""
        words = [JAL, NOP, lui(4), addiu(4, 4), *make_body(10, seed=2)]
        obj = simple_object(
            'MUT', 'mut_fn', words,
            relocs=[
                (po.REL26, 0, ('symbol', 2)),
                (po.HI16, 8, ('symbol', 2)),
                (po.LO16, 12, ('symbol', 2)),
            ],
            imports=['ext_fn'],
        )
        addr = BASE + 0x0200
        base_img = link_image([(obj, {'.text': addr})], externals={'ext_fn': BASE + 0x2200})

        # 1. Changed byte outside any relocation
        img_byte = bytearray(base_img)
        img_byte[addr - BASE + 20] ^= 0x01
        self.assertEqual(pm.find(obj, bytes(img_byte), span=SPAN, base=BASE), [])
        self.assertEqual(pm.match([(obj, [('4.7', 'LIBT', 'MUT')])], bytes(img_byte), span=SPAN, base=BASE).placed, {})

        # 2. Changed opcode of jal (non-relocated top 6 bits of REL26 word)
        img_jal = bytearray(base_img)
        w0 = struct.unpack_from('<I', img_jal, addr - BASE)[0]
        struct.pack_into('<I', img_jal, addr - BASE, (w0 & 0x03FFFFFF) | (2 << 26))
        self.assertEqual(pm.find(obj, bytes(img_jal), span=SPAN, base=BASE), [])
        self.assertEqual(pm.match([(obj, [('4.7', 'LIBT', 'MUT')])], bytes(img_jal), span=SPAN, base=BASE).placed, {})

        # 3. Changed register of lui (non-relocated bits 16..20 of HI16 word)
        img_lui = bytearray(base_img)
        w2 = struct.unpack_from('<I', img_lui, addr - BASE + 8)[0]
        struct.pack_into('<I', img_lui, addr - BASE + 8, w2 ^ (1 << 16))
        self.assertEqual(pm.find(obj, bytes(img_lui), span=SPAN, base=BASE), [])
        self.assertEqual(pm.match([(obj, [('4.7', 'LIBT', 'MUT')])], bytes(img_lui), span=SPAN, base=BASE).placed, {})

    def test_08_contradicting_addresses(self):
        """Contradicting jal targets reject a single object or keep only one of two conflicting objects."""
        # Inside one object: two jals to the same symbol patched to different targets
        words = [JAL, NOP, JAL, NOP, *make_body(10, seed=3)]
        obj = simple_object(
            'SELF_BAD', 'self_bad', words,
            relocs=[(po.REL26, 0, ('symbol', 2)), (po.REL26, 8, ('symbol', 2))],
            imports=['shared'],
        )
        addr = BASE + 0x0200
        img = link_image([(obj, {'.text': addr})], externals={'shared': BASE + 0x2000})
        struct.pack_into('<I', img, addr - BASE + 8, JAL | (((BASE + 0x2400) >> 2) & 0x03FFFFFF))
        with self.assertRaises(pm.Contradiction):
            pm.place(obj, addr, bytes(img), base=BASE)
        res = pm.match([(obj, [('4.7', 'LIBT', 'SELF_BAD')])], bytes(img), span=SPAN, base=BASE)
        self.assertEqual(res.placed, {})

        # Between two objects: both call 'shared', but their jal words point to different addresses
        obj_a = simple_object(
            'OBJ_A', 'fn_a', [JAL, NOP, *make_body(12, seed=4)],
            relocs=[(po.REL26, 0, ('symbol', 2))], imports=['shared'],
        )
        obj_b = simple_object(
            'OBJ_B', 'fn_b', [JAL, NOP, *make_body(10, seed=5)],
            relocs=[(po.REL26, 0, ('symbol', 2))], imports=['shared'],
        )
        addr_a, addr_b = BASE + 0x0200, BASE + 0x0400
        img2 = link_image(
            [(obj_a, {'.text': addr_a}), (obj_b, {'.text': addr_b})],
            externals={'shared': BASE + 0x2000},
        )
        struct.pack_into('<I', img2, addr_b - BASE, JAL | (((BASE + 0x2800) >> 2) & 0x03FFFFFF))
        res2 = pm.match(
            [(obj_a, [('4.7', 'LIBT', 'OBJ_A')]), (obj_b, [('4.7', 'LIBT', 'OBJ_B')])],
            bytes(img2), span=SPAN, base=BASE,
        )
        self.assertEqual(list(res2.placed), [addr_a])
        self.assertTrue(any(a == addr_b for a, _src, _reason in res2.rejected))

    def test_09_hi_lo_solve(self):
        """solve() handles negative low-half carry, rejects mismatched hi/lo against exact, and returns None for lo."""
        target = 0x8001F000
        hi = (target + 0x8000) >> 16
        lo = target & 0xFFFF
        self.assertEqual(pm.solve([(po.HI16, hi, 0), (po.LO16, lo, 0)]), target)

        with self.assertRaises(pm.Contradiction):
            pm.solve([('exact', 0x80011000, 0), (po.HI16, hi, 0), (po.LO16, lo, 0)])

        self.assertIsNone(pm.solve([(po.LO16, lo, 0)]))

    def test_10_changed_byte_in_data(self):
        """A modified .data byte raises Contradiction in strict place() and is reported in code_only=True."""
        words = [lui(4), addiu(4, 4), *make_body(10, seed=6)]
        data = bytes(range(16))
        obj = simple_object(
            'DAT', 'dat_fn', words,
            relocs=[(po.HI16, 0, ('section', 2)), (po.LO16, 4, ('section', 2))],
            data=data,
        )
        text_addr, data_addr = BASE + 0x0200, BASE + 0x3200
        img = link_image([(obj, {'.text': text_addr, '.data': data_addr})])
        img[data_addr - BASE + 5] ^= 0xFF

        with self.assertRaises(pm.Contradiction):
            pm.place(obj, text_addr, bytes(img), base=BASE)
        placed = pm.place(obj, text_addr, bytes(img), base=BASE, code_only=True)
        self.assertEqual(placed.different, [('.data', 5)])

    def test_11_short_objects(self):
        """Short objects: alone dropped; called Confirmed; gap-filling Confirmed; beside one Likely."""
        short_alone = simple_object('S_ALONE', 's_alone', make_body(4, seed=10))
        short_called = simple_object('S_CALL', 's_called', make_body(4, seed=11))
        short_gap = simple_object('S_GAP', 's_gap', make_body(4, seed=12))
        short_side = simple_object('S_SIDE', 's_side', make_body(4, seed=13))

        big1 = simple_object(
            'BIG1', 'big1_fn', [JAL, NOP, *make_body(10, seed=14)],
            relocs=[(po.REL26, 0, ('symbol', 2))], imports=['s_called'],
        )
        big2 = simple_object('BIG2', 'big2_fn', make_body(10, seed=15))

        big1_addr = BASE + 0x0200
        gap_addr = big1_addr + big1.section('.text').size
        big2_addr = gap_addr + short_gap.section('.text').size
        side_addr = big2_addr + big2.section('.text').size
        called_addr = BASE + 0x0800
        alone_addr = BASE + 0x0A00

        img = link_image([
            (big1, {'.text': big1_addr}),
            (short_gap, {'.text': gap_addr}),
            (big2, {'.text': big2_addr}),
            (short_side, {'.text': side_addr}),
            (short_called, {'.text': called_addr}),
            (short_alone, {'.text': alone_addr}),
        ])
        objs = [
            (big1, [('4.7', 'LIBA', 'BIG1')]),
            (big2, [('4.7', 'LIBA', 'BIG2')]),
            (short_alone, [('4.7', 'LIBA', 'S_ALONE')]),
            (short_called, [('4.7', 'LIBA', 'S_CALL')]),
            (short_gap, [('4.7', 'LIBA', 'S_GAP')]),
            (short_side, [('4.7', 'LIBA', 'S_SIDE')]),
        ]
        res = pm.match(objs, bytes(img), span=SPAN, base=BASE)
        self.assertNotIn(alone_addr, res.placed)
        self.assertEqual(res.confidence[called_addr][0], 'Confirmed')
        self.assertEqual(res.confidence[gap_addr][0], 'Confirmed')
        self.assertEqual(res.confidence[side_addr][0], 'Likely')

    def test_12_undefined_name_in_placed_object(self):
        """An undefined symbol pointing inside a placed object that lacks it is rejected (rule 4)."""
        target_obj = simple_object('TARGET', 'real_fn', make_body(12, seed=20))
        caller_obj = simple_object(
            'CALLER', 'caller_fn', [JAL, NOP, *make_body(10, seed=21)],
            relocs=[(po.REL26, 0, ('symbol', 2))], imports=['ghost_sym'],
        )
        target_addr, caller_addr = BASE + 0x0200, BASE + 0x0400
        img = link_image(
            [(target_obj, {'.text': target_addr}), (caller_obj, {'.text': caller_addr})],
            externals={'ghost_sym': target_addr + 8},
        )
        res = pm.match(
            [(target_obj, [('4.7', 'LIBT', 'TARGET')]), (caller_obj, [('4.7', 'LIBT', 'CALLER')])],
            bytes(img), span=SPAN, base=BASE,
        )
        self.assertIn(target_addr, res.placed)
        self.assertNotIn(caller_addr, res.placed)
        self.assertTrue(any(a == caller_addr for a, _src, _reason in res.rejected))

    def test_13_same_code_release_wins(self):
        """Of two objects with identical code and different names, the release fitting most objects wins (rule 6)."""
        helper1 = simple_object('H1', 'h1', make_body(10, seed=30))
        helper2 = simple_object('H2', 'h2', make_body(10, seed=31))
        shared_words = make_body(10, seed=32)
        shared_46 = simple_object('SH', 'name_from_46', shared_words)
        shared_47 = simple_object('SH', 'name_from_47', shared_words)

        a1, a2, a3 = BASE + 0x0200, BASE + 0x0300, BASE + 0x0400
        img = link_image([
            (helper1, {'.text': a1}),
            (helper2, {'.text': a2}),
            (shared_46, {'.text': a3}),
        ])
        objs = [
            (shared_47, [('4.7', 'LIBX', 'SH')]),
            (helper1, [('4.6', 'LIBX', 'H1')]),
            (helper2, [('4.6', 'LIBX', 'H2')]),
            (shared_46, [('4.6', 'LIBX', 'SH')]),
        ]
        res = pm.match(objs, bytes(img), span=SPAN, base=BASE)
        self.assertEqual(list(res.placed[a3].exports), ['name_from_46'])
        self.assertEqual(res.confidence[a3][0], 'Confirmed')

    def test_14_functions(self):
        """functions() finds exported, jal-called static, and padded functions, ignoring jump-table targets."""
        # Offset 0..24 (6 words): exported fn_pub; word 2 is jump-table target (mid-function), word 3 calls static_fn
        # Offset 24..36 (3 words): static_fn (called by jal at offset 12)
        # Offset 36..40 (1 word): zero padding after static_fn's jr ra; nop
        # Offset 40..52 (3 words): padded_fn (referenced by REL32 in .data after jr ra; nop + padding)
        words = [
            addiu(2, 0, 1),     # 0: fn_pub start
            addiu(3, 0, 2),     # 4
            addiu(4, 0, 3),     # 8: jump-table target (not a function start)
            JAL,                # 12: jal static_fn (offset 24)
            JR_RA,              # 16
            NOP,                # 20
            addiu(5, 0, 4),     # 24: static_fn start
            JR_RA,              # 28
            NOP,                # 32
            NOP,                # 36: zero padding
            addiu(6, 0, 5),     # 40: padded_fn start
            JR_RA,              # 44
            NOP,                # 48
        ]
        obj = simple_object(
            'FUNCS', 'fn_pub', words,
            relocs=[(po.REL26, 12, ('+', ('section', 1), ('number', 24)))],
            data=words_bytes(0, 0),
            data_relocs=[
                (po.REL32, 0, ('+', ('section', 1), ('number', 8))),
                (po.REL32, 4, ('+', ('section', 1), ('number', 40))),
            ],
        )
        self.assertEqual(
            pm.functions(obj),
            [(0, 24, 'fn_pub'), (24, 16, None), (40, 12, None)],
        )

    def test_15_relink_and_collisions(self):
        """relink() passes on a linked image, reports a hand-edited field, and collisions() is empty."""
        obj_a = simple_object(
            'MOD_A', 'fn_a', [JAL, NOP, lui(4), addiu(4, 4), *make_body(10, seed=40)],
            relocs=[
                (po.REL26, 0, ('symbol', 2)),
                (po.HI16, 8, ('section', 2)),
                (po.LO16, 12, ('section', 2)),
            ],
            imports=['fn_b'],
            data=b'\x01\x02\x03\x04\x05\x06\x07\x08',
        )
        obj_b = simple_object('MOD_B', 'fn_b', make_body(10, seed=41))
        addr_a, addr_b, data_a = BASE + 0x0200, BASE + 0x0400, BASE + 0x3200
        img = link_image([(obj_a, {'.text': addr_a, '.data': data_a}), (obj_b, {'.text': addr_b})])
        res = pm.match(
            [(obj_a, [('4.7', 'LIBT', 'MOD_A')]), (obj_b, [('4.7', 'LIBT', 'MOD_B')])],
            bytes(img), span=SPAN, base=BASE,
        )
        self.assertEqual(pm.collisions(res), [])
        equal, wrong, unknown = pm.relink(res, bytes(img), base=BASE)
        self.assertEqual(equal, 3)
        self.assertEqual(wrong, [])
        self.assertEqual(unknown, [])

        edited = bytearray(img)
        struct.pack_into('<I', edited, addr_a - BASE, JAL | (((addr_b + 4) >> 2) & 0x03FFFFFF))
        equal2, wrong2, unknown2 = pm.relink(res, bytes(edited), base=BASE)
        self.assertEqual(equal2, 2)
        self.assertEqual(wrong2, [(addr_a, 'MOD_A')])
        self.assertEqual(unknown2, [])

    def test_16_rows_and_format_csv(self):
        """rows() uses static_names; format_csv() emits COLUMNS header with LF line endings."""
        words = [
            JAL, NOP, *make_body(8, seed=50),
            *make_body(4, seed=51),
        ]
        static_off = 10 * 4
        obj = simple_object(
            'CSVMOD', 'pub_csv', words,
            relocs=[(po.REL26, 0, ('+', ('section', 1), ('number', static_off)))],
        )
        addr = BASE + 0x0200
        img = link_image([(obj, {'.text': addr})])
        res = pm.match([(obj, [('4.7', 'LIBC', 'CSVMOD')])], bytes(img), span=SPAN, base=BASE)
        table = pm.rows(res, static_names={addr + static_off: 'my_static_helper'})
        self.assertEqual([r['name'] for r in table], ['pub_csv', 'my_static_helper'])

        csv_text = pm.format_csv(table)
        self.assertNotIn('\r', csv_text)
        lines = csv_text.split('\n')
        self.assertEqual(lines[0], ','.join(pm.COLUMNS))
        self.assertEqual(lines[-1], '')
        self.assertIn('my_static_helper', lines[2])

    def test_17_version_mark_and_marks(self):
        """version_mark() and marks() decode b'Ps\\x01\\x00\\x00\\x00\\x47\\x00' as version '4.7'."""
        mark_bytes = b'Ps\x01\x00\x00\x00\x47\x00'
        self.assertEqual(pm.version_mark(mark_bytes), (1, '4.7'))

        obj = simple_object('VERMOD', 'ver_fn', make_body(10, seed=60), data=mark_bytes)
        text_addr, data_addr = BASE + 0x0200, BASE + 0x3300
        img = link_image([(obj, {'.text': text_addr, '.data': data_addr})])
        res = pm.match([(obj, [('4.7', 'LIBV', 'VERMOD')])], bytes(img), span=SPAN, base=BASE)
        self.assertEqual(pm.marks(res, bytes(img), base=BASE), [('VERMOD', data_addr, '4.7')])


if __name__ == '__main__':
    unittest.main()
