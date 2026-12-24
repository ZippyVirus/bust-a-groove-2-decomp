"""prove_exe units: Hiro and Kitty-N overlay routines the final link rewrites (NEW CE 2026-11-27, final-link group 2).

decomp/character_overlays/final_link/<character>_<offset>.c, one C per routine compiled at each copy's base (P1
801CC510, P2 801D3B64; costume 1 and 2 copies alike), run against the retail copy (BAG2CE 0), the CE prelink copy
(BAG2CE 1) and the disc's copy (BAG2CE 1 + BAG2CE_LINKED 1, externs and state through the relink map).

Every routine here reads CharTexSlots[actor side][own id] (800548CC, [2][19] pointers to 0x90-byte VRAM-spot records),
whose side stride the final link rewrites 19 -> 32 (tools/native_tables.py). The id is a constant (Hiro 8, Kitty-N 7),
so the rewritten index is the side row: states use side 0 and 1. In final mode final_extra also fills the CE-only
rows 19..26 of both sides with fabricated records (they exist only on the disc); nothing correct reads them, a wrong
stride or id would.

  Hiro_PropEvent      ovl+0x124  (P1 801CC634, P2 801D3C88)  events 0x712..0x726 from Hiro_Event
  Hiro_SmokeAnimate   ovl+0x920  (P1 801CCE30, P2 801D4484)  JPN smoke animation (no caller in retail USA)
  Hiro_SmokeFrame     ovl+0xF30  (P1 801CD440, P2 801D4A94)  JPN smoke frame copy (no caller in retail USA)
  Hiro_Event          ovl+0x3654 (P1 801CFB64, P2 801D71B8)  CharOverlay_Event[side][8]
  KittyN_Event        P1 ovl+0x2ED4 (801CF3E4), P2 ovl+0x269C (801D6200; the smaller P2 build)  CharOverlay_Event[side][7]

State (free RAM 80150000..8016FFFF): the actor (random bytes; side 0/1, costume byte, the +7 byte, the node list
pointer, scales near 1.0), 30 random nodes whose +0x28 pose sources point into a random block, both sides' prop
objects at 80060E20/28 (two random nodes each), all 38 CharTexSlots entries pointing at random records, the overlay
data and BSS the routines read (random, with the state bytes drawn from the values the code tests), g_GameType 1..5,
g_Paused 0/1, g_FrameStep 0..4, the camera matrix, a primitive buffer and an ordering table. Hiro_Event and
KittyN_Event recurse into themselves (event 0 sends six events): the recursion runs on both sides.

Stubs (recorded calls, argument widths; ('mem', n) records the bytes a pointer argument points at, 0 = a stack
pointer): overlay callees outside the routine (Hiro_Event / Hiro_PropEvent / the InitProps routines), MoveImage
800482F4 (VRAM I/O), the libgte routines (unicorn has no COP2) with models: ApplyMatrixLV 8004588C and ApplyMatrixSV
80045D7C compute m * v >> 12, CompMatrix 8004572C writes a deterministic mix of its inputs, RotTransPers 800460AC
returns the state's scripted otz / sxy / flag (ORACLE); SetRotMatrix / SetTransMatrix record the matrix. The Game
Flow callees Dancer_StartVibration 800976AC and the empty 800976D4 / 800976DC are stubs. Copy32Bytes 8001F0C8,
SetPolyGT4 8004AEAC and SetSemiTrans 8004AD9C run natively (plain memory writes, same bytes in every image).
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_overlays_retail/routines'
BASES = (0x801CC510, 0x801D3B64)
COPIES = ('Costume 1', 'Costume 2')

ACTOR, NODES, PROPS, POSESRC = 0x80150000, 0x80152000, 0x80154000, 0x80155000
TEX, PRIMS, OT, ORACLE = 0x80156000, 0x80158000, 0x8015C000, 0x8016F000
TEX_TABLE, PROP_TABLE = 0x800548CC, 0x80060E20
NODE = 0xB0
CE_IDS = range(19, 27)


def _rb(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


# ---- libgte models (identical on both sides: only their inputs can differ, and those are recorded) ---------------
def _mv(uc, regs, vfmt, n):
    m = struct.unpack('<9h', _rd(uc, regs[0], 18))
    v = struct.unpack('<' + vfmt, _rd(uc, regs[1], struct.calcsize('<' + vfmt)))[:3]
    return [(sum(m[3 * i + j] * v[j] for j in range(3)) >> 12) for i in range(3)]


def apply_lv(uc, regs):
    _wr(uc, regs[2], struct.pack('<3I', *[x & 0xFFFFFFFF for x in _mv(uc, regs, '3i', 3)]))
    return regs[2]


def apply_sv(uc, regs):
    _wr(uc, regs[2], struct.pack('<3H', *[x & 0xFFFF for x in _mv(uc, regs, '3h', 3)]))
    return regs[2]


def comp_matrix(uc, regs):
    m0, m1 = _rd(uc, regs[0], 32), _rd(uc, regs[1], 32)
    _wr(uc, regs[2], bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(m0, m1))))
    return regs[2]


def rot_trans_pers(uc, regs):
    sxy, flag, otz = struct.unpack('<IiI', _rd(uc, ORACLE, 12))
    _wr(uc, regs[1], struct.pack('<I', sxy))
    _wr(uc, regs[2], struct.pack('<I', otz & 0x3F))
    _wr(uc, regs[3], struct.pack('<i', flag))
    return otz


MOVE_IMAGE = ('MoveImage', (0x800482F4, (('mem', 8), 32, 32)))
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
              (POSESRC, _rb(rng, 0x100)), (TEX, _rb(rng, 54 * 0x90)), (PRIMS, _rb(rng, 0x40)),
              (OT - 0x200, _rb(rng, 0x4400)), (ORACLE, _rb(rng, 16))]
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


# ---- Hiro_PropEvent (ovl+0x124) ----------------------------------------------------------------------------------
def hiro_data(rng):
    """Hiro's overlay data and BSS (ovl+0x5070..0x5140), with the state bytes the code tests."""
    d = _rb(rng, 0xD0)
    o = lambda off: off - 0x5070
    for off in (0x50B8, 0x50B9):                                 # icon states (0, 1, 2, 0xFF)
        d[o(off)] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
    d[o(0x5127)] = rng.choice([0, 1, 1, rng.randrange(256)])     # PropFlight.started
    d[o(0x5128 + 0xD)] = rng.choice([0, 1, 5, 10, 11, 12, 20, 0x15, 0x15, rng.randrange(256)])   # smoke frame
    d[o(0x5128 + 0xC)] = rng.choice([0, 1, 2, rng.randrange(256)])                              # smoke count
    d[o(0x5128 + 0xE)] = rng.choice([0, 1, 1, rng.randrange(256)])                              # smoke state
    struct.pack_into('<h', d, o(0x5128 + 8), rng.choice([0, 3, 4, 5, rng.randrange(-0x8000, 0x8000)]))  # timer
    d[o(0x5138)] = rng.choice([0, 1, rng.randrange(256)])        # last smoke frame
    return [(0x5070, d)]


def prop_event_state(rng, base):
    mem, blobs = base_state(rng, base, hiro_data(rng))
    ev = rng.choice([0x712, 0x713, 0x714, 0x71C, 0x71D, 0x71F, 0x726, rng.randrange(0x710, 0x728),
                     rng.randrange(-0x8000, 0x8000)])
    return dict(mem=mem, bytes=blobs, args=[ACTOR, ev & 0xFFFFFFFF], clobber=[rng.randrange(1 << 32) for _ in range(12)])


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


_add('Hiro_PropEvent', 'hiro_0124.c', (0x124, 0x124), prop_event_state,
     lambda base, side: {'Hiro_Event': (base + 0x3654, (32, 32)),
                         'ApplyMatrixLV': (0x8004588C, (('mem', 32), ('mem', 12), 0), apply_lv),
                         'MoveImage': MOVE_IMAGE[1]}, 'Hiro')


# ---- Hiro_SmokeAnimate (ovl+0x920) -------------------------------------------------------------------------------
def smoke_animate_state(rng, base):
    mem, blobs = base_state(rng, base, hiro_data(rng))
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    add(0x8005E7C4, rng.choice([0, 0, 1, rng.randrange(256)]), 1)          # g_Paused
    add(0x8006EE8C, rng.choice([0, 1, 2, 3, 4, rng.randrange(1 << 32)]), 4)  # g_FrameStep
    add(0x80052E10, PRIMS, 4)                                               # g_PrimNext
    add(0x8006EE88, OT, 4)                                                  # g_OrderingTable
    blobs.append((0x8005E4D0, _rb(rng, 32)))                                # g_CameraView
    otz = rng.choice([0x5F, 0x60, 0x61, 0x105F, 0x1060, 0, 0xFFFFFFFF, rng.randrange(1 << 32)] +
                     [rng.randrange(0x60, 0x1060)] * 10)
    flag = rng.choice([0, 0, 0, 0x1000, -1, rng.randrange(-(1 << 31), 1 << 31)])
    blobs.append((ORACLE, struct.pack('<IiI', rng.randrange(1 << 32), flag, otz)))
    return dict(mem=mem, bytes=blobs, args=[ACTOR], clobber=[rng.randrange(1 << 32) for _ in range(12)])


_add('Hiro_SmokeAnimate', 'hiro_0920.c', (0x920, 0x920), smoke_animate_state,
     lambda base, side: {'ApplyMatrixSV': (0x80045D7C, (('mem', 32), ('mem', 8), 32), apply_sv),
                         'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 0), comp_matrix),
                         'SetRotMatrix': (0x80045F4C, (('mem', 32),)),
                         'SetTransMatrix': (0x80045FDC, (('mem', 32),)),
                         'RotTransPers': (0x800460AC, (('mem', 8), 0, 0, 0), rot_trans_pers)}, 'Hiro')


# ---- Hiro_SmokeFrame (ovl+0xF30) ---------------------------------------------------------------------------------
def smoke_frame_state(rng, base):
    mem, blobs = base_state(rng, base, hiro_data(rng))
    which = rng.choice([0, 1, 0, 1, 2, rng.randrange(256), rng.randrange(1 << 32)])
    return dict(mem=mem, bytes=blobs, args=[ACTOR, which], clobber=[rng.randrange(1 << 32) for _ in range(12)])


_add('Hiro_SmokeFrame', 'hiro_0F30.c', (0xF30, 0xF30), smoke_frame_state,
     lambda base, side: {'MoveImage': MOVE_IMAGE[1]}, 'Hiro')


# ---- Hiro_Event (ovl+0x3654) and KittyN_Event (P1 ovl+0x2ED4, P2 ovl+0x269C) ------------------------------------
EVENTS = [0, 1, 2, 3, 4, 5, 6, 7, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130,
          0x385, 0x386, 0x387, 0x708, 0x709, 0x70A, 0x70B, 0x712, 0x713, 0x71C, 0x71D,
          0x385, 0x386, 0x387, 0x385, 0x386, 0x387]
GAPS = [8, 0x64, 0x6B, 0xC8, 0xCB, 0x100, 0x12C, 0x131, 0x384, 0x388, 0x707, 0x70C, 0x711, 0x714, 0x71B, 0x71E,
        0x726, 0x800]                         # values between the handled events (the compare chain's fall-throughs)


def _event(rng):
    return rng.choice(EVENTS + EVENTS + GAPS + [0, 0, rng.randrange(0x800), rng.randrange(1 << 32)])


def hiro_event_state(rng, base):
    mem, blobs = base_state(rng, base, hiro_data(rng))
    return dict(mem=mem, bytes=blobs, args=[ACTOR, _event(rng)], clobber=[rng.randrange(1 << 32) for _ in range(12)])


_add('Hiro_Event', 'hiro_3654.c', (0x3654, 0x3654), hiro_event_state,
     lambda base, side: {'Hiro_PropEvent': (base + 0x124, (32, 16)), 'Hiro_InitProps': (base + 0x3D50, (32, 32)),
                         'MoveImage': MOVE_IMAGE[1], **GF}, 'Hiro')

KITTY_BSS = (0x6458, 0x4058)                 # P1 build, P2 build


def kitty_event_state(rng, base):
    d = _rb(rng, 16)
    for k in range(3):                                           # icon states (0, 1, 2, 0xFF)
        d[k] = rng.choice([0, 1, 2, 0xFF, rng.randrange(256)])
    mem, blobs = base_state(rng, base, [(KITTY_BSS[BASES.index(base)], d)])
    return dict(mem=mem, bytes=blobs, args=[ACTOR, _event(rng)], clobber=[rng.randrange(1 << 32) for _ in range(12)])


_add('KittyN_Event', 'kitty_n_2ED4.c', (0x2ED4, 0x269C), kitty_event_state,
     lambda base, side: {'KittyN_InitProps' if side == 0 else 'KittyN_P2_InitProps':
                         (base + (0x3608, 0x2DD0)[side], (32, 32)), 'MoveImage': MOVE_IMAGE[1], **GF}, 'Kitty-N')
