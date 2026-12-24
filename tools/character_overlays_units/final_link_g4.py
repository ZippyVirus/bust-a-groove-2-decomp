"""prove_exe units: character-overlay routines the FINAL LINK rewrites, group 4 (Strike, Kelly, Comet). NEW CE
2026-11-27; notes/ce_census_20261126/HANDOFF.md (Final link).

    python tools/prove_exe.py --units FL_Strike_Event_C1_P1,... --states 1000 --modes retail,ce,final

decomp/character_overlays/final_link/<character>_<offset>.c: one C per routine, compiled at each copy's base (P1
801CC510, P2 801D3B64; costume 1 and 2 copies alike: for these three characters every copy is the same code relocated,
retail, prelink and disc, and CE keeps the costume-2 copies).

What the final link changed (tools/relayout.py apply; the C states it as `#if BAG2CE_LINKED`): the native_tables index
edit. CharTexSlots (800548CC, [2][19] pointers) moved to 8005E4C0 with 32 rows per side; every side * 76 multiply
chain became side << 7 (CHAR_ROWS 19 / 32). The row index is the character's own constant id (Strike 1, Comet 2,
Kelly 4), so the side axis carries the difference: every state draws side 0 or 1 and writes the slot pointer of both
sides (old address; final mode maps it to the new home). final_extra adds a decoy record pointer where a 19-row
reading of side 1 would land in the relinked table ([0][19 + id], a CE id's row), so a C that kept the vanilla stride
reads a different record and fails.
Stubs: MoveImage 800482F4 (the RECT as 8 bytes), the Game Flow callees 800976AC / 800976D4 / 800976DC (the last two
are 8 bytes apart, so the 12-byte stub of 800976D4 runs into 800976DC's: a call of D4 also records DC, the same on
both sides), the overlay callees outside the routines (Strike ovl+0x1C78 / 0x1CDC, Kelly ovl+0x27F8 / 0x2814 /
0x4A98, Comet ovl+0x47EC). Strike_Event runs the copy's own Strike_PaletteRowA / B (ovl+0x1D40 / 0x1DF0, proven here
on their own) for real.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FL = ROOT / 'src/character_overlays_retail/routines'
P1, P2 = 0x801CC510, 0x801D3B64
TEXSLOTS = 0x800548CC                   # CharTexSlots[2][19]
TEXSLOTS_FINAL = 0x8005E4C0             # relinked CharTexSlots[2][32] (tools/native_tables.py)
GAME_TYPE = 0x8005E6A4

CHR = 0x80150000
NODES = 0x80158000
N_NODES = 48
SLOTS = (0x8015C000, 0x8015C200)        # texture slot records for side 0 / 1
DECOY = 0x8015C400                      # a third record (final_extra)

MOVE_IMAGE = ('MoveImage', (0x800482F4, (('mem', 8), 32, 32)))
GF = {'Dancer_StartVibration': (0x800976AC, (32,)), 'GameFlow_Empty76D4': (0x800976D4, (32,)),
      'GameFlow_Empty76DC': (0x800976DC, (32,))}


def rbytes(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


def actor(rng, side, ident):
    a = rbytes(rng, 0x820)
    a[0] = rng.choice([1, 1, 1, 0, 2])
    a[4] = ident
    a[5] = side
    a[6] = rng.choice([0, 0, 1, rng.randrange(256)])                # costume
    a[7] = rng.choice([0, 0, 0, 1, rng.randrange(256)])             # Dance View
    a[0x28:0x2C] = NODES.to_bytes(4, 'little')
    return a


def tex_slots(rng, mem, own):
    blobs = []
    for s in range(2):
        mem.append((TEXSLOTS + 4 * (19 * s + own), SLOTS[s], 4))
        blobs.append((SLOTS[s], bytes(rbytes(rng, 0x100))))
    return blobs


def node_map(rng, maps, costume):
    """The Setup's map for the costume (mostly), a random one in range of the node list, or random bytes."""
    k = rng.random()
    if k < 0.6:
        m = list(maps[0 if costume == 0 else 1])
    elif k < 0.9:
        m = [rng.randrange(N_NODES) for _ in maps[0]]
    else:
        m = [rng.randrange(256) for _ in maps[0]]
    return m


def frame_byte(rng):
    return rng.choice([0, 1, 2, 0xFF, 0, 1, 0xFF, rng.randrange(256)])


def common(rng, own):
    mem, blobs = [], []
    side = rng.choice([0, 1])
    chr_ = actor(rng, side, own)
    blobs.append((CHR, bytes(chr_)))
    blobs.append((NODES, bytes(rbytes(rng, N_NODES * 0xB0))))
    blobs += tex_slots(rng, mem, own)
    mem.append((GAME_TYPE, rng.choice([1, 2, 1, 2, 0, 3, 4, 5, rng.randrange(0x10000)]), 2))
    return mem, blobs, chr_


def pick(rng, codes):
    """A handled code (mostly), a neighbour of one (the switch's compare-chain gaps), anything below 0x600, any word."""
    k = rng.random()
    if k < 0.5:
        return rng.choice(codes)
    if k < 0.65:
        return (rng.choice(codes) + rng.choice([-2, -1, 1, 2])) & 0xFFFFFFFF
    if k < 0.9:
        return rng.randrange(0x600)
    return rng.randrange(1 << 32)


def decoy_extra(own):
    """Final mode: a valid record pointer at the relinked table's [0][19 + own] (where a 19-row stride would read
    side 1's slot)."""
    def extra(rng, st):
        st = dict(st, mem=list(st['mem']), bytes=list(st['bytes']))
        st['mem'].append((TEXSLOTS_FINAL + 4 * (19 + own), DECOY, 4))
        st['bytes'].append((DECOY, bytes(rbytes(rng, 0x100))))
        return st
    return extra


# ---- Strike (id 1) -------------------------------------------------------------------------------------------------
STRIKE_MAPS = ([0x11, 0x15, 0x0F, 0x10, 0x16, 0x18, 0x13, 0x14, 0x17, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x29, 0x2B],
               [0x10, 0x14, 0x0E, 0x0F, 0x15, 0x17, 0x12, 0x13, 0x16, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x27, 0x29])
STRIKE_CODES = [0, 1, 2, 3, 4, 5, 6, 0xC9, 0xCA, 0x385, 0x386, 0x387, 0x44C, 0x44D, 0x44E, 0x44F, 0x450,
                0x456, 0x457, 0x458, 0x459, 0x45A, 0x45B, 0x45C, 0x45D]


def strike_data(rng, chr_):
    """ovl+0x3E10..0x3E32: the two row tables (retail {0B 0A} / {0C 0A}, sometimes other values), the selection and
    effect bytes, HandNode[16]."""
    d = bytearray(0x22)
    d[0:4] = bytes([0x0B, 0x0A, 0, 0]) if rng.random() < 0.7 else rbytes(rng, 4)
    d[4:8] = bytes([0x0C, 0x0A, 0, 0]) if rng.random() < 0.7 else rbytes(rng, 4)
    d[8], d[9], d[0xA] = frame_byte(rng), frame_byte(rng), frame_byte(rng)
    d[0xB:0x12] = rbytes(rng, 7)
    d[0x12:0x22] = bytes(node_map(rng, STRIKE_MAPS, chr_[6]))
    return bytes(d)


def strike_state(base, kind):
    def state(rng):
        mem, blobs, chr_ = common(rng, 1)
        blobs.append((base + 0x3E10, strike_data(rng, chr_)))
        blobs.append((base + 0x4A69, bytes(rbytes(rng, 2))))
        if kind == 'event':
            args = [CHR, pick(rng, STRIKE_CODES)]
        else:
            args = [CHR, rng.choice([0, 1, 0, 1, 2, 3, rng.randrange(256)])]
        return dict(mem=mem, bytes=blobs, args=args, clobber=clobber(rng), rets={})
    return state


# ---- Kelly (id 4) / Comet (id 2) -----------------------------------------------------------------------------------
KELLY_MAPS = ([0x16, 0x17, 0x1B, 0x1D, 0x19, 0x1A, 0x1C, 0x1E, 0x1F, 0x20, 0x0E, 0x08, 0x01, 0x00, 0x0F, 0x10, 0x11,
               0x21, 0x2E, 0x30],
              [0x12, 0x13, 0x17, 0x19, 0x15, 0x16, 0x18, 0x1A, 0x1B, 0x1C, 0x0D, 0x08, 0x01, 0x00, 0x0E, 0x0F, 0x10,
               0x1D, 0x2A, 0x2C])
KELLY_CODES = [0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
               0x385, 0x386, 0x387, 0x578, 0x579, 0x582, 0x583]
COMET_MAPS = ([0x10, 0x11, 0x15, 0x16, 0x13, 0x14, 0x17, 0x18, 0x1A, 0x19, 0x1B, 0x26, 0x28],
              [0x10, 0x12, 0x19, 0x1A, 0x15, 0x17, 0x1B, 0x1C, 0x1E, 0x1D, 0x1F, 0x2A, 0x2C])
COMET_CODES = [0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
               0x385, 0x386, 0x387, 0x4B0, 0x4B1]


def kelly_state(base):
    def state(rng):
        mem, blobs, chr_ = common(rng, 4)
        d = bytearray(0x1E)                       # ovl+0x626C..0x628A
        d[0], d[1], d[2] = frame_byte(rng), frame_byte(rng), frame_byte(rng)
        d[3:0xA] = rbytes(rng, 7)                 # +0x626F..0x6275: Kelly_Flag, Kelly_Shown and neighbours
        d[0xA:0x1E] = bytes(node_map(rng, KELLY_MAPS, chr_[6]))
        blobs.append((base + 0x626C, bytes(d)))
        return dict(mem=mem, bytes=blobs, args=[CHR, pick(rng, KELLY_CODES)], clobber=clobber(rng), rets={})
    return state


def comet_state(base):
    def state(rng):
        mem, blobs, chr_ = common(rng, 2)
        d = bytearray(0x16)                       # ovl+0x60B4..0x60CA
        d[0], d[1], d[2] = frame_byte(rng), frame_byte(rng), frame_byte(rng)
        d[3:9] = rbytes(rng, 6)                   # +0x60B7..0x60BC: Comet_Flag, Comet_Shown and neighbours
        d[9:0x16] = bytes(node_map(rng, COMET_MAPS, chr_[6]))
        blobs.append((base + 0x60B4, bytes(d)))
        return dict(mem=mem, bytes=blobs, args=[CHR, pick(rng, COMET_CODES)], clobber=clobber(rng), rets={})
    return state


UNITS = []
BOTH = ('Costume 1', 'Costume 2')


def add(name, source, char, off, own, state, stubs=None):
    for copy in BOTH:
        for base in (P1, P2):
            UNITS.append(dict(name=f'FL_{name}_{copy.replace("Costume ", "C")}_P{1 if base == P1 else 2}', symbol=name,
                              entry=base + off, source=FL / source, ret=0, state=state(base),
                              overlay=f'{char} - {copy} - P{1 if base == P1 else 2}', ovl_base=base,
                              stubs={**dict([MOVE_IMAGE]), **(stubs(base) if stubs else {})},
                              final_extra=decoy_extra(own)))


add('Strike_PaletteRowA', 'strike_1D40.c', 'Strike', 0x1D40, 1, lambda b: strike_state(b, 'row'))
add('Strike_PaletteRowB', 'strike_1DF0.c', 'Strike', 0x1DF0, 1, lambda b: strike_state(b, 'row'))
add('Strike_Event', 'strike_1EA0.c', 'Strike', 0x1EA0, 1, lambda b: strike_state(b, 'event'),
    stubs=lambda b: {**GF, 'Strike_Ovl1C78': (b + 0x1C78, (32, 32)), 'Strike_Ovl1CDC': (b + 0x1CDC, (32, 32))})
add('Kelly_Event', 'kelly_3FE4.c', 'Kelly', 0x3FE4, 4, kelly_state,
    stubs=lambda b: {**GF, 'Kelly_ResetFlag': (b + 0x27F8, (32,)), 'Kelly_Ovl2814': (b + 0x2814, (32,)),
                     'Kelly_PropState': (b + 0x4A98, (32, 32))})
add('Comet_Event', 'comet_3D50.c', 'Comet', 0x3D50, 2, comet_state,
    stubs=lambda b: {**GF, 'Comet_InitProps': (b + 0x47EC, (32, 32))})
