"""prove_exe units: character-overlay routines the final link rewrites, group 3 (Heat, Shorty, Hustle Kong, McLoad)
(NEW CE 2026-11-27).

Each routine reads the side's texture-slot record CharTexSlots[side][character] (800548CC, tools/native_tables.py
TABLES): the final link moves the table to its new home with 32 ids per side and rewrites the row arithmetic
side * 76 -> side * 128 (native_tables/save_block index edit). The C states the row count as CHAR_ROWS under
BAG2CE_LINKED. One C per routine (decomp/character_overlays/final_link/<character>_<offset>.c) compiled at each copy's
base (P1 801CC510, P2 801D3B64; costume 1 and 2: the same code, P2 the same code relocated). Only Heat ovl+0x2818 has a
prelink CE change (the stage-11 rider test reads stage object +3, tools/stage11_view.py; `#if BAG2CE`).

    python tools/prove_exe.py --units Heat_Ovl2FDC_C1_P1,... --states 1000 --modes retail,ce,final

State: an actor (random 0x1560 bytes; side 0/1, costume, cpu flag, node list pointer), a 48-node list (random), the
CharTexSlots rows (random pointers to four random 0x200-byte texture-slot records; in final mode the CE-only rows
19..31 / 19..26 too, so a 19-row stride reads different records), the stage object (kind and rider view 11 half the
time), the globals the routines read, and random overlay BSS with the state bytes from their real values (cell
states 0/1/2/0xFF, hand node numbers 0..47, glow phase 0/1/2/10, drop phase 0..3) or anything. Events: every case,
their neighbours and random values. Stubs (calls recorded with argument widths): overlay callees at base + offset,
MoveImage (the RECT it receives), the Game Flow event routines, the PsyQ GTE calls (CompMatrix writes a function of
its inputs to its output, which SetRotMatrix / SetTransMatrix then record; ApplyMatrixSV writes a function of its
inputs to its output vector), the stage-11 overlay's event routine 801E3C1C.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_overlays_retail/routines'
BASES = (0x801CC510, 0x801D3B64)
COPIES = ('Costume 1', 'Costume 2')
ACTORS, NODES, TEXS, AT, STAGE = 0x80150000, 0x80158000, 0x80160000, 0x80168000, 0x8016C000
NODE_COUNT = 48
TEX_TABLE = 0x800548CC
SCRATCH_N = 12


def _xor_model(n_out, n_in):
    """a GTE stand-in: writes n_out bytes at a2 = (bytes at a0) ^ (bytes at a1), deterministic on both sides"""
    def model(uc, regs):
        a = bytes(uc.mem_read(regs[0] & 0x1FFFFFFF, n_in))
        b = bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, n_in))
        uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x ^ y ^ 0x5A) for x, y in zip(a, b))[:n_out])
        return 0
    return model


GF = {'Dancer_StartVibration': (0x800976AC, (32,)), 'GameFlow_Event386': (0x800976D4, (32,)),
      'GameFlow_Event387': (0x800976DC, (32,))}
MOVE_IMAGE = {'MoveImage': (0x800482F4, (('mem', 8), 32, 32))}
GTE = {'CompMatrix': (0x8004572C, (32, 32, 32), _xor_model(0x20, 0x20)),
       'SetRotMatrix': (0x80045F4C, (('mem', 0x20),)), 'SetTransMatrix': (0x80045FDC, (('mem', 0x20),))}

# routine: (character, source, symbol, offset, overlay callees {name: (offset, widths)}, other stubs, events, kind)
ROUTINES = {
    'Heat_Ovl018C': ('Heat', 'heat_018C.c', 'Heat_StartFlame', 0x18C,
                     {'Heat_Ovl0004': (0x4, (32, 32)), 'Heat_Ovl092C': (0x92C, (32, 32))},
                     {'Stage11_Event': (0x801E3C1C, (32,))}, None, 'heat'),
    'Heat_Ovl2818': ('Heat', 'heat_2818.c', 'Heat_DrawHandGlow', 0x2818,
                     {'Heat_Ovl2B8C': (0x2B8C, (32, 32, 32, ('mem', 6)) + (32,) * 9)},
                     {**GTE, 'ApplyMatrixSV': (0x80045D7C, (32, 32, 32), _xor_model(6, 6))}, None, 'heat'),
    'Heat_Ovl2FDC': ('Heat', 'heat_2FDC.c', 'Heat_Event', 0x2FDC,
                     {'Heat_Ovl38FC': (0x38FC, (32, 32)), 'Heat_Ovl2784': (0x2784, (32, 32))},
                     {**MOVE_IMAGE, **GF},
                     [0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
                      0x385, 0x386, 0x387, 0x3E8, 0x3E9, 7, 0x64, 0x6B, 0xC8, 0xCB, 0x12C, 0x131, 0x384, 0x388, 0x3E7,
                      0x3EA, 0x103E8], 'heat'),
    'Shorty_Ovl1740': ('Shorty', 'shorty_1740.c', 'Shorty_DrawDrops', 0x1740,
                       {'Shorty_Ovl1DC8': (0x1DC8, (32,) * 14)}, GTE, None, 'shorty'),
    'Shorty_Ovl28E0': ('Shorty', 'shorty_28E0.c', 'Shorty_Event', 0x28E0,
                       {'Shorty_Ovl31C0': (0x31C0, (32, 32)), 'Shorty_Ovl23C4': (0x23C4, (32,))},
                       {**MOVE_IMAGE, **GF},
                       [0, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
                        0x385, 0x386, 0x387, 0x5DC, 0x5DD, 0x5DE, 1, 0x64, 0x6E, 0xC8, 0xCB, 0x12C, 0x131, 0x384,
                        0x388, 0x5DB, 0x5DF], 'shorty'),
    'HustleKong_Ovl2638': ('Hustle Kong', 'hustle_kong_2638.c', 'HustleKong_Event', 0x2638, {},
                           {**MOVE_IMAGE, **GF},
                           [0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0x385, 0x386, 0x387, 7, 0x64, 0x68, 0x384, 0x388],
                           'kong'),
    'McLoad_Ovl28FC': ('McLoad', 'mcload_28FC.c', 'McLoad_Event', 0x28FC,
                       {'McLoad_Ovl2664': (0x2664, (32, 32))}, {**MOVE_IMAGE, **GF},
                       [0, 0x65, 0x66, 0x67, 0x385, 0x386, 0x387, 0xA28, 0xA29, 1, 0x64, 0x68, 0x384, 0x388, 0xA27,
                        0xA2A], 'mcload'),
}


def rb(rng, n):
    return bytearray(rng.randrange(256) for _ in range(n))


def put(buf, off, value, n):
    buf[off:off + n] = (value & ((1 << 8 * n) - 1)).to_bytes(n, 'little')


def common(rng, mem, blobs):
    """actor, node list, texture-slot table and records, stage object, globals; returns (actor, nodes)"""
    add = lambda a, v, n: mem.append((a, v, n))
    actor = ACTORS + 4 * rng.randrange(0x400)
    nodes = NODES + 4 * rng.randrange(0x200)
    head = rb(rng, 0x1560)
    head[5] = rng.choice([0, 1])
    head[6] = rng.choice([0, 0, 1, 1, rng.randrange(256)])
    head[7] = rng.choice([0, 0, 1, rng.randrange(256)])
    put(head, 0x28, nodes, 4)
    if rng.random() < 0.4:
        put(head, 0x14F4, 0x1000, 4)
    blobs += [(actor, bytes(head)), (nodes, bytes(rb(rng, NODE_COUNT * 0xB0)))]
    texs = [TEXS + 0x400 * k + 4 * rng.randrange(0x40) for k in range(4)]
    for k in range(4):
        blobs.append((texs[k], bytes(rb(rng, 0x200))))
    for side in range(2):
        for col in range(19):
            add(TEX_TABLE + 4 * (19 * side + col), rng.choice(texs), 4)
    st = rb(rng, 0xA0)
    st[0] = rng.choice([11, 11, 0, 3, rng.randrange(256)])
    st[3] = rng.choice([11, 11, 0, rng.randrange(256)])
    stage = STAGE + 4 * rng.randrange(0x100)
    blobs.append((stage, bytes(st)))
    add(0x8008A2C8, stage, 4)                                        # g_StageObject
    add(0x801EA08C, rng.choice([0, 1, 0xFF, rng.randrange(256)]), 1)  # g_Stage11Side
    add(0x8005E6A4, rng.choice([0, 1, 2, 3, 5, rng.randrange(0x10000)]), 2)   # g_GameType
    add(0x8006EE78, rng.randrange(1 << 32), 4)                       # g_MatchTimer
    add(0x8006EE80, rng.randrange(1 << 32), 4)
    add(0x8006EE88, 0x80100000 + 4 * rng.randrange(0x4000), 4)       # g_OrderingTable
    add(0x8006EE8C, rng.choice([0, 1, 1, 2, 3, 4, rng.randrange(-3, 40), rng.randrange(1 << 32)]), 4)  # g_FrameStep
    add(0x8005E7C4, rng.choice([0, 0, 0, 1, rng.randrange(256)]), 1)  # g_PauseByte
    add(0x8005E4D0, rng.randrange(1 << 256), 32)                     # g_CameraMatrix
    return actor, nodes


def hand_node(rng):
    return rng.choice([rng.randrange(0x0E, 0x24), rng.randrange(NODE_COUNT)])


def make_state(kind, base, offset, events):
    def state(rng):
        mem, blobs = [], []
        actor, nodes = common(rng, mem, blobs)
        args = [actor, rng.choice(events) if events and rng.random() < 0.9 else rng.randrange(1 << 32)]
        if kind == 'heat':
            bss = rb(rng, 0x80)                                       # ovl+0x4E40..0x4EC0
            for k in range(3):
                bss[k] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
            for k in range(11):
                bss[9 + k] = hand_node(rng)                           # ovl+0x4E49 Heat_HandNode
            for k in range(3):                                        # ovl+0x4E70 slots: active
                put(bss, 0x30 + 0x14 * k, rng.choice([0, 0, 1, rng.randrange(0x10000)]), 2)
            blobs.append((base + 0x4E40, bytes(bss)))
            glow = rb(rng, 0x18)                                      # ovl+0x6428 tex slot, ovl+0x6430 glow
            put(glow, 0x10, rng.choice([0, 0x10, 0x7F, 0x80, 0x100, 0x8000, rng.randrange(0x10000)]), 2)
            glow[0x12] = rng.choice([0, 0x40, 0x41, 0xFF, rng.randrange(256)])
            glow[0x14] = rng.choice([0, 1, 2, 10, 3, rng.randrange(256)])
            blobs.append((base + 0x6428, bytes(glow)))
            blobs.append((base + 0x40F4, bytes(rb(rng, 8))))         # the glow offset SVECTOR
            if offset == 0x18C:
                args[1] = rng.choice([0, 1, 2, 3, 0x1000, rng.randrange(0x10000), rng.randrange(1 << 32)])
            elif offset == 0x2818:
                args = [actor]
        elif kind == 'shorty':
            bss = rb(rng, 0x280)                                      # ovl+0x52E0..0x5560
            for k in range(4):
                bss[k] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
            for k in range(3):                                        # ovl+0x539C dancers
                put(bss, 0xBC + 4 * k, ACTORS + 4 * rng.randrange(0x400), 4)
            bss[0x127] = rng.choice([10, 10, 0, rng.randrange(256)])  # ovl+0x5407
            for k in range(8):                                        # drops: +0x12 down flag
                bss[0x1BC + 0x14 * k + 0x12] = rng.choice([0, 0, 1, rng.randrange(256)])
            put(bss, 0x26C, rng.choice([0, 0x400, 0x7F0, 0x800, 0x801, rng.randrange(0x10000)]), 2)  # angle
            bss[0x26E] = rng.choice([0, 1, 2, 3, 4, rng.randrange(256)])                          # phase
            blobs.append((base + 0x52E0, bytes(bss)))
            if offset == 0x1740:
                at = AT + 4 * rng.randrange(0x100)
                blobs.append((at, bytes(rb(rng, 0x60))))
                args = [actor, at]
        elif kind == 'kong':
            bss = rb(rng, 8)                                          # ovl+0x39EC..0x39F4
            bss[0] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
            blobs.append((base + 0x39EC, bytes(bss)))
        elif kind == 'mcload':
            bss = rb(rng, 4)                                          # ovl+0x3BC4..0x3BC8
            bss[2] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
            blobs.append((base + 0x3BC4, bytes(bss)))
        return dict(mem=mem, bytes=blobs, args=args, rets={}, clobber=[rng.randrange(1 << 32) for _ in range(SCRATCH_N)])
    return state


_NEW = None


def final_extra(rng, st):
    """Final mode (NEW CE): the CE-only CharTexSlots rows (side 0 ids 19..31, side 1 ids 19..26 at the table's new
    home) hold random record pointers too, so a C with the 19-row stride reads a different record than the disc."""
    global _NEW
    if _NEW is None:
        sys.path.insert(0, str(ROOT / 'tools'))
        import prove_exe
        _NEW = prove_exe.linked(TEX_TABLE)
    st = dict(st, mem=list(st['mem']))
    for side, cols in ((0, range(19, 32)), (1, range(19, 27))):
        for col in cols:
            st['mem'].append((_NEW + 4 * (32 * side + col), TEXS + 0x400 * rng.randrange(4) + 4 * rng.randrange(0x40), 4))
    return st


UNITS = []
for prefix, (char, src, sym, off, calls, other, events, kind) in ROUTINES.items():
    for copy in COPIES:
        for side, base in enumerate(BASES):
            stubs = {n: (base + o, w) for n, (o, w) in calls.items()}
            stubs.update(other)
            UNITS.append(dict(name=f'{prefix}_{copy.replace("Costume ", "C")}_P{side + 1}', symbol=sym,
                              entry=base + off, source=SRC / src, ret=0, state=make_state(kind, base, off, events),
                              overlay=f'{char} - {copy} - P{side + 1}', ovl_base=base, stubs=stubs,
                              final_extra=final_extra))
