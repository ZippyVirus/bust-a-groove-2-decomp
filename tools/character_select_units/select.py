"""overlay_diff units for Character Select (src/character_select_retail/), one per routine of retail_ledger.csv
that the C defines.

The stubs of a routine are the targets of every `jal` in its retail bytes (plus the state handler table for the
routine that calls through it), with argument widths read from the C prototypes. A state is one random but
self-consistent select screen: indices stay inside their tables, everything else is arbitrary.
"""
import csv
import re
import struct
from pathlib import Path
import main_exe_diff as m
import overlay_diff

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_select_retail'
HEADERS = [ROOT / 'include/bag2_select_externals.h', ROOT / 'include/bag2_select_functions.h']

LEDGER = {}
with (ROOT / 'decomp/character_select/retail_ledger.csv').open(encoding='utf-8', newline='') as f:
    for r in csv.DictReader(f):
        LEDGER[r['name']] = (int(r['address'], 16), int(r['bytes']))

WIDTHS = {'u8': 8, 's8': 8, 'char': 8, 'u16': 16, 's16': 16, 'short': 16}
PROTOTYPE = re.compile(r'^([\w ]+?[\s\*]+)(\w+)\s*\(([^;{]*)\)\s*;\s*/\*\s*(80[0-9A-F]{6})\s*\*/', re.M | re.S)


def width(param):
    if '*' in param:
        return 32
    return WIDTHS.get((param.split() or ['int'])[0].replace('const', '').strip() or 'int', 32)


PROTOS = {}                                   # name -> (address, argument widths, return width)
for header in HEADERS:
    for result, name, params, address in PROTOTYPE.findall(header.read_text(encoding='utf-8')):
        params = [p.strip() for p in params.split(',') if p.strip() not in ('', 'void')]
        ret = 0 if result.strip() == 'void' else width(result.strip())
        PROTOS[name] = (int(address, 16), tuple(width(p) for p in params), ret)
BY_ADDRESS = {v[0]: k for k, v in PROTOS.items()}

IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['character_select'])


def word(a):
    return struct.unpack_from('<I', IMAGE, a & 0x1FFFFF)[0]


def callees(name):
    start, size = LEDGER[name]
    out = {}
    for a in range(start, start + size, 4):
        w = word(a)
        if w >> 26 == 3:                      # jal
            t = 0x80000000 | (w & 0x3FFFFFF) << 2
            n = BY_ADDRESS.get(t)
            if n is None:
                raise SystemExit(f'{name}: retail calls {t:08X}, which has no prototype')
            out[n] = (t, PROTOS[n][1])
    return out


# ---- states --------------------------------------------------------------------------------------------------
SCREEN, GROUP, CURSORS, PANELS = 0x80096CBC, 0x80096CEC, 0x80096EFC, 0x80096F5C
COUNTER, TEXT = 0x80096F80, 0x80096F8C
OT, OT_TOP, PRIMS = 0x80150000, 0x80151000, 0x80158000
SPRITE_TABLES = ((0x80096160, 19), (0x800964F0, 13), (0x80096760, 4), (0x80096820, 11))


class State:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes = rng, [], {}
        r = rng.randint
        pick = rng.choice

        def block(address, size):
            self.bytes[address] = bytearray(rng.randbytes(size))

        block(SCREEN, 0x28)
        block(GROUP, 0x204)
        block(CURSORS, 0x60)
        block(PANELS, 0x24)
        block(TEXT, 0x40)
        block(PRIMS, 0x800)
        block(OT, 0x400)
        block(OT_TOP, 0x20)
        game = pick([1, 2, 2, 3, 4, 5])
        active = r(0, 1)
        self.m(0x8005E6A4, game, 2)
        self.m(0x8005E7B4, r(0, 40), 4)
        self.m(0x8005E6CC, r(0, 100), 4)
        self.m(0x8005FBB8, active, 1)
        for side in range(2):
            self.m(0x8005FB90 + 4 * side, r(0, 17), 4)
            self.m(0x8005FB58 + side, r(0, 1), 1)
            self.m(0x8005FBBC + side, r(0, 2), 1)
        self.m(0x8005FB56, r(0, 11), 2)
        for a in (0x8005FB4C, 0x8005FB71):
            self.m(a, pick([0, 0, 1]), 1)
        self.m(0x8005FB50, r(0, 3), 1)
        self.m(0x8005FC7C, r(0, 16), 1)
        for i in range(68):
            self.m(0x800526AC + i, r(0, 23), 1)
        for i in range(26):
            self.m(0x8004F667 + i, pick([0, 1]), 1)
        self.m(0x8008A350, pick([-1, 0, 13, 14]), 2)
        self.m(0x8006EE8C, r(1, 4), 4)
        self.m(0x8006EE88, OT, 4)
        self.m(0x8006EE74, OT_TOP, 4)
        self.m(0x80052E10, PRIMS, 4)
        for side in range(2):
            for off in (0, 2):
                self.m(0x8005FD60 + 8 * side + off,
                       pick([0, 0, 0x10, 0x20, 0x40, 0x100, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, rng.getrandbits(16)]), 2)
        self.m(COUNTER, r(0, 0x7FFF), 4)
        self.screen(0, r(0, 6), 4)
        self.screen(4, pick([0, 1, 15, 16, 17, 30, 31, 32, r(0, 40)]), 4)
        self.screen(8, pick([0, 14, 15, 16, 17, 18, 19, r(0, 30)]), 4)
        self.screen(0x25, pick([0, 0, 1]), 1)
        self.screen(0x26, r(0, 7), 1)
        for i in range(18):
            icon = 0xC + 0x1C * i
            for k in range(4):
                self.put(GROUP, icon + 0x14 + k, r(1, 18) if rng.random() < 0.8 else 0, 1)
            self.put(GROUP, icon + 0x19, r(0, 3), 1)
            self.put(GROUP, icon + 0x1A, i, 1)
        for i in range(3):
            c = 0x20 * i
            self.put(CURSORS, c + 0, GROUP, 4)
            self.put(CURSORS, c + 4, PANELS + 12 * i, 4)
            for k in range(8):
                self.put(CURSORS, c + 8 + k, r(0, 14), 1)
                self.put(CURSORS, c + 0x10 + k, r(1, 3), 1)
            self.put(CURSORS, c + 0x18, pick([0, 1, 7, 8, 9, 10, 99, r(0, 20)]), 1)
            self.put(CURSORS, c + 0x19, i if i < 2 else r(0, 1), 1)
            self.put(CURSORS, c + 0x1A, r(0, 11 if i == 2 else 17), 1)
            self.put(CURSORS, c + 0x1B, r(0, 11 if i == 2 else 17), 1)
            self.put(CURSORS, c + 0x1C, r(0, 1), 1)
            self.put(CURSORS, c + 0x1D, r(0, 11), 1)
            self.put(CURSORS, c + 0x1E, r(0, 3), 1)
            self.put(CURSORS, c + 0x1F, r(0, 2), 1)
        # the sprite tables the loaders fill at run time (+00 name pointer stays)
        for table, count in SPRITE_TABLES:
            for i in range(count):
                base = table + 48 * i
                data = bytearray(rng.randbytes(44))
                struct.pack_into('<hh', data, 0x10 - 4, r(1, 256), r(1, 256))
                self.bytes[base + 4] = data

    def m(self, address, value, n):
        self.mem.append((address, value & ((1 << 8 * n) - 1), n))

    def put(self, block, off, value, n):
        self.bytes[block][off:off + n] = (value & ((1 << 8 * n) - 1)).to_bytes(n, 'little')

    def screen(self, off, value, n):
        self.put(SCREEN, off, value, n)

    def done(self, args):
        rng = self.rng
        rets = {n: [rng.choice([0, 1, 2, rng.randint(0, 0x3F), rng.randint(0, 0xFFFF)]) for _ in range(32)]
                for n in PROTOS}
        rets['strlen'] = [rng.randint(1, 5) for _ in range(8)]
        rets['IsBpeMagic'] = [0, 1]
        rets['Archive_LoadEntry'] = [rng.randint(1, 0x4000)]
        return dict(mem=self.mem, bytes=list(self.bytes.items()), args=args, rets=rets,
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])


def cursor(rng):
    return CURSORS + 0x20 * rng.randrange(2)


def anyarg(rng):
    return rng.choice([rng.randint(0, 0xFF), rng.randint(-0x200, 0x200), rng.getrandbits(32)])


def rect_args(rng, n):
    return [rng.getrandbits(8) for _ in range(3)] + [rng.randint(-200, 500) for _ in range(n - 3)]


def ot(rng):
    return OT + 4 * rng.randrange(64)


def vectors(st):
    """Three s16 pairs for the motion helpers."""
    for a in (0x80160000, 0x80160010, 0x80160020):
        st.bytes[a] = bytearray(st.rng.randbytes(8))
    return [0x80160000, 0x80160010, 0x80160020]


ARGS = {
    'ScreenFade_UpdateExit': lambda rng, st: [rng.randint(0, 40), rng.randint(0, 4), rng.randint(-1, 0x30)],
    'CharacterSelect_TryCommit': lambda rng, st: [],
    'CommandMode_Input': lambda rng, st: [cursor(rng)],
    'CharacterCursor_Input': lambda rng, st: [cursor(rng)],
    'Cursor_MarkIcon': lambda rng, st: [cursor(rng)],
    'Portrait_Upload': lambda rng, st: [cursor(rng)],
    'PlayerPanel_Draw': lambda rng, st: [cursor(rng)],
    'PlayerPanel_DrawDecided': lambda rng, st: [cursor(rng)],
    'PlayerPanel_DrawChoosing': lambda rng, st: [cursor(rng), 0x80160000, rng.getrandbits(8)],
    'PlayerPanel_DrawCommandMode': lambda rng, st: [cursor(rng), 0x80160000],
    'StageCursor_Input': lambda rng, st: [CURSORS + 0x40],
    'StagePreview_Upload': lambda rng, st: [CURSORS + 0x40],
    'IconGrid_ClearCursorBits': lambda rng, st: [GROUP],
    'IconGrid_Draw': lambda rng, st: [GROUP],
    'IconGroup_SetPosition': lambda rng, st: [GROUP, anyarg(rng), anyarg(rng)],
    'CharacterCursor_Init': lambda rng, st: [cursor(rng), rng.randint(0, 17), GROUP, rng.randint(0, 1),
                                             rng.randint(0, 3), rng.randint(0, 99), PANELS],
    'IconGrid_Initialize': lambda rng, st: [GROUP + 0xC, 0x80160000, 0x80096A30, rng.getrandbits(16),
                                            rng.getrandbits(16), rng.getrandbits(8), rng.getrandbits(8)],
    'IconGrid_DrawCursor': lambda rng, st: [anyarg(rng), anyarg(rng), rng.randint(0, 1), rng.randint(0, 1)],
    'NameLabel_Draw': lambda rng, st: [rng.randint(0, 1), rng.randint(0, 17), rng.randint(-99, 99),
                                       rng.randint(-99, 99), rng.choice([0x1000, 0x1000, rng.randint(0x400, 0x2000)]),
                                       rng.getrandbits(8)],
    'StagePanel_DrawPreview': lambda rng, st: [PANELS + 24],
    'StagePanel_DrawName': lambda rng, st: [rng.randint(0, 11)],
    'CenterEmblem_Draw': lambda rng, st: [anyarg(rng), anyarg(rng)],
    'Profile_FormatText': lambda rng, st: [rng.randint(0, 17)],
    'FormatDecimal': lambda rng, st: [rng.choice([-2, -1, rng.randint(-3, 3), rng.randint(0, 9999),
                                                  rng.randint(-0x8000, 0x7FFF)]), 0x80160000, 8],
    'Heading_Draw': lambda rng, st: [anyarg(rng), anyarg(rng), rng.randint(0, 1)],
    'PlayerTag_Draw': lambda rng, st: [cursor(rng), rng.randint(-200, 200), rng.randint(-200, 200),
                                       rng.randint(0, 0x2000), rng.randint(0, 0x2000)],
    'CommandModeLabel_Draw': lambda rng, st: [cursor(rng), rng.randint(-99, 99), rng.randint(-99, 99),
                                              rng.choice([0x80, rng.randint(0, 0x100)]),
                                              rng.choice([0x80, rng.randint(0, 0x100)])],
    'Sprite_DrawWaveStrips': lambda rng, st: rect_args(rng, 3) + [
        rng.randint(-99, 400), rng.randint(-99, 200), rng.getrandbits(8), rng.getrandbits(8), rng.getrandbits(16),
        rng.randint(1, 256), rng.randint(1, 240), rng.getrandbits(16), rng.randint(0, 3), rng.randint(1, 8),
        rng.randint(-20, 20), ot(rng)],
    'PolyFT4_DrawRect': lambda rng, st: rect_args(rng, 7) + [
        rng.getrandbits(8), rng.getrandbits(8), rng.getrandbits(16), rng.getrandbits(8), rng.getrandbits(8),
        rng.getrandbits(16), rng.randint(0, 3), ot(rng)],
    'PolyFT4_DrawScaledCentered': lambda rng, st: rect_args(rng, 5) + [
        rng.getrandbits(8), rng.getrandbits(8), rng.getrandbits(16), rng.randint(0, 256), rng.randint(0, 240),
        rng.getrandbits(16), rng.randint(0, 0x2000), rng.randint(0, 3), ot(rng)],
    'PolyFT4_DrawRotScaled': lambda rng, st: rect_args(rng, 5) + [
        rng.getrandbits(8), rng.getrandbits(8), rng.getrandbits(16), rng.randint(0, 256), rng.randint(0, 240),
        rng.getrandbits(16), rng.randint(0, 0x2000), rng.getrandbits(16), rng.randint(0, 3), ot(rng)],
    'Tile_Draw': lambda rng, st: rect_args(rng, 7) + [rng.randint(0, 4), ot(rng)],
    'LineG2_Draw': lambda rng, st: [rng.getrandbits(8) for _ in range(6)] + [
        rng.randint(-200, 500) for _ in range(4)] + [rng.randint(0, 4), ot(rng)],
    'Motion_AccelToward': lambda rng, st: vectors(st) + [rng.randint(-99, 99), rng.randint(-99, 99)],
    'Motion_EaseToward': lambda rng, st: vectors(st)[:2],
    'Motion_DecayVelocity': lambda rng, st: vectors(st)[:1],
}


def state_for(name):
    def make(rng):
        st = State(rng)
        args = ARGS.get(name, lambda rng, st: [])(rng, st)
        return st.done(args)
    return make


def defined():
    """routine name -> source file that defines it."""
    out = {}
    for source in sorted(SRC.glob('*.c')):
        for name in re.findall(r'^[A-Za-z][\w \*]*?\b(\w+)\([^;{]*\)\s*\{', source.read_text(encoding='utf-8'), re.M):
            if name in LEDGER:
                out[name] = source
    return out


UNITS = []
for _name, _source in defined().items():
    _stubs = callees(_name)
    if _name == 'CharacterSelect_Update':      # calls SelectStateHandlers[state] through the table
        for _i in range(7):
            _a = word(0x80096A78 + 4 * _i)
            _stubs[f'handler_{_i}'] = (_a, ())
    UNITS.append(dict(name=_name, entry=LEDGER[_name][0], source=_source, state=state_for(_name), stubs=_stubs,
                      ret=PROTOS[_name][2],
                      cflags=['-fno-inline', '-fno-inline-small-functions', '-fno-inline-functions-called-once',
                              '-fno-ipa-sra', '-fno-ipa-cp', '-fno-ipa-ra', '-fno-ipa-icf', '-fno-ipa-pure-const']))
