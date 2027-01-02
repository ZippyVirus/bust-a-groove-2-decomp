"""Kitty-N's event routine (id 7), from the time when her pieces were single files; it goes when her whole overlay is done.

  KittyN_Event        P1 ovl+0x2ED4 (801CF3E4), P2 ovl+0x269C (801D6200; the smaller P2 build)  CharOverlay_Event[side][7]

State (free RAM 80150000..80157E60): the actor (random bytes; side 0/1, costume byte, the +7 byte, the node list pointer,
scales near 1.0), 30 random nodes, all 38 CharTexSlots entries pointing at random records, the variables the routine
reads, g_GameType 1..5. It calls itself (event 0 sends six events), on both sides.

Stubs (recorded calls, argument widths; ('mem', n) records the bytes a pointer argument points at): the InitProps routines,
MoveImage 800482F4, Dancer_StartVibration 800976AC and the empty 800976D4 / 800976DC.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_overlays_retail/routines'
BASES = (0x801CC510, 0x801D3B64)
COPIES = ('Costume 1', 'Costume 2')

ACTOR, NODES, PROPS, POSESRC = 0x80150000, 0x80152000, 0x80154000, 0x80155000
TEX = 0x80156000
TEX_TABLE, PROP_TABLE = 0x800548CC, 0x80060E20
NODE = 0xB0
CE_IDS = range(19, 27)


def _rb(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


GF = {'Dancer_StartVibration': (0x800976AC, (32,)), 'GameFlow_76D4': (0x800976D4, (32,)),
      'GameFlow_76DC': (0x800976DC, (32,))}


# ---- state -------------------------------------------------------------------------------------------------------
def _nodes(rng, count, src_pool):
    b = _rb(rng, count * NODE)
    for k in range(count):
        struct.pack_into('<I', b, k * NODE + 0x28, POSESRC + 4 * rng.randrange(0x3B))
        for j in range(3):                                       # scale near 1.0, translation +-0x1000
            struct.pack_into('<i', b, k * NODE + 8 + 4 * j, rng.choice([0x1000, rng.randrange(0x400, 0x2000),
                                                                      rng.randrange(-0x8000, 0x8000)]))
    return b


def base_state(rng, base, ovl_data):
    """ovl_data: [(ovl offset, bytes)] for the copy's own data / BSS."""
    mem, blobs = [], []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    a = _rb(rng, 0x1600)
    a[5] = rng.randrange(2)
    a[6] = rng.choice([0, 0, 1, 1, rng.randrange(256)])
    a[7] = rng.choice([0, 0, 1, rng.randrange(256)])
    struct.pack_into('<I', a, 0x28, NODES)
    a[0x80A] = rng.choice([12, 25, rng.randrange(30)])
    for k in range(3):
        for off in (0x14E4, 0x1504, 0x1514):
            struct.pack_into('<i', a, off + 4 * k, rng.choice([0x1000, rng.randrange(0x800, 0x2000),
                                                               rng.randrange(-0x100000, 0x100000)]))
        struct.pack_into('<i', a, 0x14F4 + 4 * k, rng.choice([0x1000, 0x1000, rng.randrange(0x800, 0x2000)]))
    blobs += [(ACTOR, a), (NODES, _nodes(rng, 30, POSESRC)), (PROPS, _nodes(rng, 4, POSESRC)),
              (POSESRC, _rb(rng, 0x100)), (TEX, _rb(rng, 54 * 0x90))]
    for off, data in ovl_data:
        blobs.append((base + off, data))
    for s in range(2):                                           # g_PropObjects[side][0..1]
        add(PROP_TABLE + 8 * s, PROPS + 2 * NODE * s, 4)
        add(PROP_TABLE + 8 * s + 4, POSESRC + 4 * rng.randrange(0x40), 4)
        for i in range(19):                                      # CharTexSlots[side][id]
            add(TEX_TABLE + 76 * s + 4 * i, TEX + 0x90 * (19 * s + i), 4)
    add(0x8005E6A4, rng.choice([1, 2, 3, 4, 4, 5, rng.randrange(0x10000)]), 2)   # g_GameType
    return mem, blobs


def final_extra(rng, st):
    """Final mode (NEW CE): CharTexSlots rows for the CE ids 19..26 of both sides (32-row table at its new home)."""
    import prove_exe
    new = prove_exe.linked(TEX_TABLE)
    st = dict(st, mem=list(st['mem']))
    for s in range(2):
        for k, i in enumerate(CE_IDS):
            st['mem'].append((new + 128 * s + 4 * i, TEX + 0x90 * (38 + k), 4))
    return st


UNITS = []


def _add(name, src, sides, state, stubs_fn, overlay):
    for copy in COPIES:
        for side, base in enumerate(BASES):
            off = sides[side]
            UNITS.append(dict(name=f'{name}_{copy.replace("Costume ", "C")}_P{side + 1}', symbol=name,
                              entry=base + off, source=SRC / src, ret=0,
                              state=(lambda b: (lambda rng: state(rng, b)))(base),
                              overlay=f'{overlay} - {copy} - P{side + 1}', ovl_base=base, stubs=stubs_fn(base, side),
                              final_extra=final_extra))


# ---- KittyN_Event (P1 ovl+0x2ED4, P2 ovl+0x269C) ------------------------------------------------------------------
EVENTS = [0, 1, 2, 3, 4, 5, 6, 7, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
          0x385, 0x386, 0x387, 0x708, 0x709, 0x70A, 0x70B, 0x712, 0x713, 0x71C, 0x71D,
          0x385, 0x386, 0x387, 0x385, 0x386, 0x387]
GAPS = [8, 0x64, 0x6B, 0xC8, 0xCB, 0x100, 0x12C, 0x131, 0x384, 0x388, 0x707, 0x70C, 0x711, 0x714, 0x71B, 0x71E,
        0x726, 0x800]                         # values between the handled events (the compare chain's fall-throughs)


def _event(rng):
    return rng.choice(EVENTS + EVENTS + GAPS + [0, 0, rng.randrange(0x800), rng.randrange(1 << 32)])


KITTY_BSS = (0x6458, 0x4058)                 # P1 build, P2 build


def kitty_event_state(rng, base):
    d = _rb(rng, 16)
    for k in range(3):                                           # icon states (0, 1, 2, 0xFF)
        d[k] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
    mem, blobs = base_state(rng, base, [(KITTY_BSS[BASES.index(base)], d)])
    return dict(mem=mem, bytes=blobs, args=[ACTOR, _event(rng)], clobber=[rng.randrange(1 << 32) for _ in range(12)])


_add('KittyN_Event', 'kitty_n_2ED4.c', (0x2ED4, 0x269C), kitty_event_state,
     lambda base, side: {'KittyN_InitProps' if side == 0 else 'KittyN_P2_InitProps':
                         (base + (0x3608, 0x2DD0)[side], (32, 32)), 'MoveImage': (0x800482F4, (('mem', 8), 32, 32)), **GF}, 'Kitty-N')
