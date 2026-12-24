"""prove_exe units: character-overlay routines the FINAL LINK rewrites, group 5 (Pander, Sushi Boy, Michael Doi, Chichi and
Sally, the character endings' host module). NEW CE 2026-11-27; notes/ce_census_20261126/HANDOFF.md (Final link).

    python tools/prove_exe.py --units FL_EndingHost_Event_BiO,FL_Pander_DrawGlow_C1_P1,... --states 1000 \
        --modes retail,ce,final

decomp/character_overlays/final_link/<module>_<offset>.c: one C per routine, compiled at each copy's base (P1 801CC510,
P2 801D3B64; costume 1 and 2 copies alike, the same offsets on both sides) and run against the retail copy (BAG2CE 0),
the CE prelink copy (BAG2CE 1) and the disc's copy (BAG2CE 1 + BAG2CE_LINKED 1, externs and state through the relink
map). No routine here differs between retail and prelink.

  Pander_DrawGlow        ovl+0x223C  (no caller in retail USA)       Pander_RingStep  ovl+0x2670  Pander_DrawRing ovl+0x27B4
  SushiBoy_DrawTrail     ovl+0x144   SushiBoy_SetRow ovl+0x3DB8      SushiBoy_Event   ovl+0x3E64  (CharOverlay_Event[s][13])
  MichaelDoi_Event       ovl+0x1A8C  (CharOverlay_Event[s][15])      ChichiSally_DrawLight ovl+0x2A58
  EndingHost_Event       ovl+0x180C of the ending host module (base 801D3B64; CharOverlay_Event[1][18] = 801D5370)

What the final link changed (tools/relayout.py apply, "native_tables/save_block index edit"): every routine reads
CharTexSlots[side][own row] (800548CC, [2][19] pointers; Pander 6, Sushi Boy 13, Chichi 14, Doi 15, the ending host
18); the table moved to its new home with 32 rows per side and the relink rewrote each side * 76 chain to side << 7
(5 words per read; the host has 17 reads, 85 words). The rows are constants, so the side axis carries the difference:
states draw side 0 and 1 (Chichi reads side & 1: other values too) and fill all 38 entries with fabricated records;
final_extra also fills the CE-only rows 19..26 of both sides (they exist only on the disc). The C states the change as
CHAR_ROWS 19 / 32 (`#if BAG2CE_LINKED`).

Ending host copies: the retail DBI children of the twelve '<character> Ending Host' modules are byte-identical modules;
eleven exist in prelink and on the disc and each is proven in all three references. 'Pander Ending Host' is retired in
CE (row 410 holds the Strike (1G) package, tools/strike1_studio.py RETIRED): it has no CE or disc copy, so it is not a
unit here (prove_exe.py cannot skip a mode per unit); its retail module equals the Bi-O host byte for byte (all twelve
retail modules compared 2026-11-27 through prove_exe.overlay_copy), so the retail Bi-O proof covers its bytes.

Stubs (recorded calls with argument widths; ('mem', n) records what a pointer argument points at): MoveImage 800482F4
(the RECT), the overlay callees outside the routine (EndingHost_Ovl2248, Pander_Ovl2670 / 27B4 / 2BB0), the Game Flow
callees Dancer_StartVibration 800976AC and the empty 800976D4 / 800976DC (8 bytes apart: the 12-byte stub of 76D4
runs into 76DC's, the same on both sides), Sprite3D_DrawFT4 8002DDE4 (position as 6 bytes), the libgte routines with
models (unicorn has no COP2): ApplyMatrixSV computes m * v >> 12, CompMatrix writes a deterministic mix of its inputs,
RotTransPers4 8004619C returns the state's scripted otz / sxy / p / flag (an oracle table with a call counter, both in
compared RAM); SetRotMatrix / SetTransMatrix record the matrix. Memcpy_Fast 8001F038, SetPolyGT4 8004AEAC and
SetSemiTrans 8004AD9C run natively (same bytes in every image).

Known limit: Pander_DrawGlow begins with a test of the caller's $v1 (an uninitialised local); the runner enters every
routine with v1 = 0x0BADF00D, so its 2 <= v1 < 4 branch (calls of ovl+0x2670 / ovl+0x27B4) is not executed here.
"""
import struct

import unicorn.mips_const as UCR
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_overlays_retail/routines'
P1, P2 = 0x801CC510, 0x801D3B64
BASES = (P1, P2)
COPIES = ('Costume 1', 'Costume 2')
HOSTS = ('Bi-O', 'Capoeira', 'Comet', 'Heat', 'Hiro', 'Kelly', 'Kitty-N', 'Robo-Z Gold', 'Shorty', 'Strike', 'Tsutomu')

ACTOR, NODES, OBJ_A, OBJ_B = 0x80150000, 0x80152000, 0x80154000, 0x80156000
OBJ_NODES, TEX, PRIMS, OT = 0x80158000, 0x8015A000, 0x8015C000, 0x8015D000
DANCERS = [0x80162000 + 0x1800 * k for k in range(4)]      # Chichi's g_DancerObjects[2][2] targets
DANCER_NODES = 0x80168000
ORACLE = 0x8016F000
TEX_TABLE, DANCER_TABLE = 0x800548CC, 0x80060E30
MATCH_TIMER, FRAME_STEP, ORDER_TABLE, PRIM_NEXT, GAME_TYPE = 0x8006EE78, 0x8006EE8C, 0x8006EE88, 0x80052E10, 0x8005E6A4
NODE = 0xB0
CE_IDS = range(19, 27)


def _rb(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


# ---- libgte models (identical on both sides: only their inputs can differ, and those are recorded) ---------------
def apply_sv(uc, regs):
    m = struct.unpack('<9h', _rd(uc, regs[0], 18))
    v = struct.unpack('<3h', _rd(uc, regs[1], 6))
    _wr(uc, regs[2], struct.pack('<3H', *[(sum(m[3 * i + j] * v[j] for j in range(3)) >> 12) & 0xFFFF
                                         for i in range(3)]))
    return regs[2]


def comp_matrix(uc, regs):
    m0, m1 = _rd(uc, regs[0], 32), _rd(uc, regs[1], 32)
    _wr(uc, regs[2], bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(m0, m1))))
    return regs[2]


ORACLE_N = 8                            # RotTransPers4 results: counter word, then 8 x {sxy0..3, p, flag, otz}


def rot_trans_pers4(uc, regs):
    sp = uc.reg_read(UCR.UC_MIPS_REG_SP)
    stack = struct.unpack('<6I', _rd(uc, sp + 16, 24))   # sxy0..3, p, flag pointers
    n = struct.unpack('<I', _rd(uc, ORACLE, 4))[0]
    _wr(uc, ORACLE, struct.pack('<I', (n + 1) & 0xFFFFFFFF))
    rec = struct.unpack('<6iI', _rd(uc, ORACLE + 4 + 28 * (n % ORACLE_N), 28))
    for k in range(6):
        _wr(uc, stack[k], struct.pack('<i', rec[k]))
    return rec[6]


MOVE_IMAGE = ('MoveImage', (0x800482F4, (('mem', 8), 32, 32)))
GF = {'Dancer_StartVibration': (0x800976AC, (32,)), 'GameFlow_Empty76D4': (0x800976D4, (32,)),
      'GameFlow_Empty76DC': (0x800976DC, (32,))}
SPRITE_W = (32, 32, 32, ('mem', 6)) + (32,) * 9
GTE = {'ApplyMatrixSV': (0x80045D7C, (('mem', 32), ('mem', 6), 0), apply_sv),
       'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 0), comp_matrix),
       'SetRotMatrix': (0x80045F4C, (('mem', 32),)),
       'SetTransMatrix': (0x80045FDC, (('mem', 32),))}


# ---- state pieces ------------------------------------------------------------------------------------------------
def _scale(rng):
    return rng.choice([0x1000, 0x1000, rng.randrange(0x800, 0x2000), rng.randrange(-0x100000, 0x100000)])


def actor(rng, nodes=NODES, side=None):
    a = _rb(rng, 0x1600)
    a[5] = rng.randrange(2) if side is None else side
    a[6] = rng.choice([0, 0, 1, 1, 1, rng.randrange(256)])
    a[7] = rng.choice([0, 0, 1, rng.randrange(256)])
    struct.pack_into('<I', a, 0x28, nodes)
    for off in (0x14E8, 0x14F8, 0x1508):
        struct.pack_into('<i', a, off, _scale(rng))
    return a


def nodes(rng, count=30):
    b = _rb(rng, count * NODE)
    for k in range(count):                       # world matrix entries of modest size (the models multiply them)
        for j in range(9):
            struct.pack_into('<h', b, k * NODE + 0x2C + 2 * j, rng.choice([0x1000, 0, rng.randrange(-0x1000, 0x1000)]))
    return b


def tex_state(rng, mem, blobs):
    """All 38 CharTexSlots entries (old addresses; final mode maps them to the new home) -> fabricated records."""
    blobs.append((TEX, _rb(rng, 54 * 0x90)))
    for s in range(2):
        for i in range(19):
            mem.append((TEX_TABLE + 76 * s + 4 * i, TEX + 0x90 * (19 * s + i), 4))


def final_extra(rng, st):
    """Final mode (NEW CE): CharTexSlots rows for the CE ids 19..26 of both sides (32-row table at its new home)."""
    import prove_exe
    new = prove_exe.linked(TEX_TABLE)
    st = dict(st, mem=list(st['mem']))
    for s in range(2):
        for k, i in enumerate(CE_IDS):
            st['mem'].append((new + 128 * s + 4 * i, TEX + 0x90 * (38 + k), 4))
    return st


def face(rng, top):
    return rng.choice(list(range(top + 1)) + [0xFF, 0xFF, rng.randrange(256)])


# ---- event handlers (ending host, Sushi Boy, Michael Doi) ----------------------------------------------------------
HOST_CODES = ([0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0xC9, 0xCA, 0x12D, 0x12E, 0x12F, 0x130]
              + list(range(0x708, 0x710)) + [0x712, 0x713, 0x714, 0x715, 0x716, 0x717, 0x71C, 0x71D, 0x71E])
HOST_GAPS = [7, 0x64, 0x6B, 0xC8, 0xCB, 0x12C, 0x131, 0x707, 0x710, 0x711, 0x718, 0x71B, 0x71F, 0x800]
CHAR_CODES = [0, 1, 2, 3, 4, 5, 6, 0x65, 0x66, 0x67, 0xC9, 0xCA, 0x385, 0x386, 0x387, 0x8FC, 0x8FD]
CHAR_GAPS = [7, 0x64, 0x68, 0xC8, 0xCB, 0x384, 0x388, 0x8FB, 0x8FE]


def event_state(rng, codes, gaps, bss):
    """bss: [(address, bytes)] of the copy's face / hand bytes."""
    mem, blobs = [], []
    blobs += [(ACTOR, actor(rng)), (NODES, nodes(rng))]
    tex_state(rng, mem, blobs)
    blobs += bss
    mem.append((GAME_TYPE, rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(0x10000)]), 2))
    code = rng.choice(codes * 3 + gaps + [rng.randrange(0x1000), rng.randrange(1 << 32)])
    return dict(mem=mem, bytes=blobs, args=[ACTOR, code], clobber=clobber(rng))


def host_state(rng):
    b = _rb(rng, 0x60)                           # ovl+0x578C..0x57EC
    b[0], b[1], b[2] = face(rng, 5), face(rng, 5), face(rng, 4)
    return event_state(rng, HOST_CODES, HOST_GAPS, [(P2 + 0x578C, b)])


def sushi_event_state(base):
    def state(rng):
        f = _rb(rng, 4)
        f[0], f[1] = face(rng, 2), face(rng, 1)
        return event_state(rng, CHAR_CODES, CHAR_GAPS, [(base + 0x53A0, f), (base + 0x5470, _rb(rng, 4))])
    return state


def doi_event_state(base):
    def state(rng):
        f = _rb(rng, 8)
        f[0], f[1] = face(rng, 2), face(rng, 1)
        return event_state(rng, CHAR_CODES, CHAR_GAPS, [(base + 0x2F78, f)])
    return state


# ---- Pander --------------------------------------------------------------------------------------------------------
def pander_obj(rng):
    o = actor(rng, OBJ_NODES)
    struct.pack_into('<I', o, 0, rng.choice([0x10101, 0x10101, 0x10101 | rng.randrange(256) << 24,
                                             0x10100, 0x20101, rng.randrange(1 << 32)]))
    return o


def pander_glow_state(base):
    def state(rng):
        mem, blobs = [], []
        a = actor(rng)
        a[6] = rng.choice([1, 1, 1, 0, 2, rng.randrange(256)])
        a[0x80A] = rng.randrange(30)
        blobs += [(ACTOR, a), (OBJ_A, pander_obj(rng)), (OBJ_B, pander_obj(rng)), (OBJ_NODES, nodes(rng))]
        tex_state(rng, mem, blobs)
        blobs.append((base + 0x36E0, _rb(rng, 0x20)))                   # cells and the two offsets
        bss = _rb(rng, 0x10)                                              # ovl+0x4640..0x4650
        pa, pb = rng.choice([(OBJ_A, OBJ_B), (OBJ_A, OBJ_B), (OBJ_B, OBJ_A), (OBJ_A, OBJ_A)])
        struct.pack_into('<II', bss, 0, pa, pb)
        blobs.append((base + 0x4640, bss))
        mem.append((MATCH_TIMER, rng.randrange(1 << 32), 4))
        mem.append((ORDER_TABLE, OT + 4 * rng.randrange(0x400), 4))
        # retail tests the caller's $v1 (an uninitialised local) first: both paths, 2 <= v1 < 4 draws the ring
        v1 = rng.choice([0, 1, 2, 3, 3, 4, -1, rng.randrange(1 << 32)])
        return dict(mem=mem, bytes=blobs, args=[ACTOR], clobber=clobber(rng), regs={'v1': v1})
    return state


def ring(rng):
    r = _rb(rng, 0x50)                                                   # ovl+0x45E4..0x4634
    r[0x4A] = rng.choice([1, 1, 1, 0, 2, rng.randrange(256)])
    for k in range(8):                                                   # points around the centre
        struct.pack_into('<h', r, 8 + 8 * k, rng.choice([rng.randrange(-0x400, 0x400), rng.randrange(-0x8000, 0x8000)]))
        struct.pack_into('<h', r, 12 + 8 * k, rng.choice([rng.randrange(-0x400, 0x400), rng.randrange(-0x8000, 0x8000)]))
    return r


def ring_step_state(base):
    def state(rng):
        mem, blobs = [], []
        blobs.append((ACTOR, actor(rng)))
        tex_state(rng, mem, blobs)
        blobs.append((base + 0x45E4, ring(rng)))
        return dict(mem=mem, bytes=blobs, args=[ACTOR], clobber=clobber(rng))
    return state


def oracle(rng):
    b = bytearray(struct.pack('<I', rng.randrange(1 << 32)))
    for _ in range(ORACLE_N):
        otz = rng.choice([0x5F, 0x60, 0x61, 0x105F, 0x1060, 0, 0xFFFFFFFF] + [rng.randrange(0x60, 0x1060)] * 8)
        flag = rng.choice([0, 0, 0, 0x1000, -1, rng.randrange(-(1 << 31), 1 << 31)])
        b += struct.pack('<4iiiI', *[rng.randrange(-(1 << 31), 1 << 31) for _ in range(5)], flag, otz)
    return b


def draw_ring_state(base):
    def state(rng):
        mem, blobs = [], []
        blobs.append((ACTOR, actor(rng)))
        tex_state(rng, mem, blobs)
        blobs += [(base + 0x45E4, ring(rng)), (PRIMS, _rb(rng, 9 * 0x34)), (OT, _rb(rng, 0x4000)), (ORACLE, oracle(rng))]
        mem += [(PRIM_NEXT, PRIMS, 4), (ORDER_TABLE, OT, 4)]
        return dict(mem=mem, bytes=blobs, args=[ACTOR], clobber=clobber(rng))
    return state


# ---- Sushi Boy -----------------------------------------------------------------------------------------------------
def sushi_trail_state(base):
    def state(rng):
        mem, blobs = [], []
        blobs += [(ACTOR, actor(rng)), (NODES, nodes(rng))]
        tex_state(rng, mem, blobs)
        blobs.append((base + 0x4638, _rb(rng, 8)))                     # head offset
        d = _rb(rng, 0xD0)                                               # ovl+0x53A0..0x5470
        struct.pack_into('<H', d, 6, rng.choice([0, 0x7E8, 0x7FF, 0x800, 0x7F0, rng.randrange(0x800),
                                                 rng.randrange(0x10000)]))
        trail = base + 0x53B0
        end = rng.choice([6, 6, 6, 1, 2, 4])                             # elements 1..end-1 are linked
        for i in range(6):
            o = 0x10 + 32 * i
            struct.pack_into('<I', d, o + 0x1C, trail + 32 * (i + 1) if i + 1 < end else 0)
            lead = i - 1 if i and rng.random() < 0.9 else rng.randrange(6)
            struct.pack_into('<I', d, o + 0x18, trail + 32 * lead)
        blobs.append((base + 0x53A0, d))
        mem.append((FRAME_STEP, rng.choice([0, 1, 2, 3, 4, rng.randrange(1 << 32)]), 4))
        mem.append((ORDER_TABLE, OT + 4 * rng.randrange(0x400), 4))
        return dict(mem=mem, bytes=blobs, args=[ACTOR], clobber=clobber(rng))
    return state


def sushi_row_state(base):
    def state(rng):
        mem, blobs = [], []
        blobs.append((ACTOR, actor(rng)))
        tex_state(rng, mem, blobs)
        blobs.append((base + 0x5398, _rb(rng, 16)))
        row = rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(256)])
        blobs.append((base + 0x5472, bytes([row])))
        which = rng.choice([0, 1, 2, 3, 4, 5, row, row, row | 0x100, rng.randrange(256)])
        return dict(mem=mem, bytes=blobs, args=[ACTOR, which], clobber=clobber(rng))
    return state


# ---- Chichi and Sally ----------------------------------------------------------------------------------------------
def chichi_state(base):
    def state(rng):
        mem, blobs = [], []
        a = actor(rng)
        a[5] = rng.choice([0, 1, 0, 1, 2, 3, rng.randrange(256)])
        blobs.append((ACTOR, a))
        tex_state(rng, mem, blobs)
        for k in range(4):
            blobs.append((DANCERS[k], actor(rng, DANCER_NODES + 0x100 * k)))
            mem.append((DANCER_TABLE + 4 * k, DANCERS[k], 4))
        blobs.append((DANCER_NODES, nodes(rng, 8)))
        blobs.append((base + 0x358C, _rb(rng, 16)))
        lights = _rb(rng, 8)
        for k in range(2):
            struct.pack_into('<h', lights, 4 * k, rng.choice([0, 0, 8, 0x78, 0x80, 0x80, rng.randrange(0x81),
                                                              rng.randrange(-0x8000, 0x8000)]))
            lights[4 * k + 2] = rng.choice([0, 1, 1, rng.randrange(256)])
        blobs.append((base + 0x47A0, lights))
        t = rng.randrange(1 << 32)
        mem.append((MATCH_TIMER, rng.choice([t & ~0x70, t, t]), 4))
        mem.append((FRAME_STEP, rng.choice([0, 1, 2, 3, 4, rng.randrange(1 << 32)]), 4))
        mem.append((ORDER_TABLE, OT + 4 * rng.randrange(0x400), 4))
        k = rng.choice([0, 1, 0, 1, 0x10000, 0x10001])
        return dict(mem=mem, bytes=blobs, args=[ACTOR, k], clobber=clobber(rng))
    return state


# ---- units ---------------------------------------------------------------------------------------------------------
UNITS = []


def _add(name, src, char, off, state, stubs):
    for copy in COPIES:
        for side, base in enumerate(BASES):
            UNITS.append(dict(name=f'FL_{name}_{copy.replace("Costume ", "C")}_P{side + 1}', symbol=name,
                              entry=base + off, source=SRC / src, ret=0, state=state(base),
                              overlay=f'{char} - {copy} - P{side + 1}', ovl_base=base, stubs=stubs(base),
                              final_extra=final_extra))


_add('Pander_DrawGlow', 'pander_223C.c', 'Pander', 0x223C, pander_glow_state,
     lambda b: {**GTE, 'Pander_Ovl2670': (b + 0x2670, (32,)), 'Pander_Ovl27B4': (b + 0x27B4, (32,)),
                'Pander_Ovl2BB0': (b + 0x2BB0, (32, 32, 32, ('mem', 6)) + (32,) * 9)})
_add('Pander_RingStep', 'pander_2670.c', 'Pander', 0x2670, ring_step_state, lambda b: dict([MOVE_IMAGE]))
_add('Pander_DrawRing', 'pander_27B4.c', 'Pander', 0x27B4, draw_ring_state,
     lambda b: {**{k: GTE[k] for k in ('CompMatrix', 'SetRotMatrix', 'SetTransMatrix')},
                'RotTransPers4': (0x8004619C, (('mem', 6),) * 4 + (32,) * 6, rot_trans_pers4)})
_add('SushiBoy_DrawTrail', 'sushi_boy_0144.c', 'Sushi Boy', 0x144, sushi_trail_state,
     lambda b: {**GTE, 'Sprite3D_DrawFT4': (0x8002DDE4, SPRITE_W)})
_add('SushiBoy_SetRow', 'sushi_boy_3DB8.c', 'Sushi Boy', 0x3DB8, sushi_row_state, lambda b: dict([MOVE_IMAGE]))
_add('SushiBoy_Event', 'sushi_boy_3E64.c', 'Sushi Boy', 0x3E64, sushi_event_state,
     lambda b: {**dict([MOVE_IMAGE]), **GF})
_add('MichaelDoi_Event', 'michael_doi_1A8C.c', 'Michael Doi', 0x1A8C, doi_event_state,
     lambda b: {**dict([MOVE_IMAGE]), **GF})
_add('ChichiSally_DrawLight', 'chichi_sally_2A58.c', 'Chichi and Sally', 0x2A58, chichi_state,
     lambda b: {**dict([MOVE_IMAGE]), **GTE, 'Sprite3D_DrawFT4': (0x8002DDE4, SPRITE_W)})

for host in HOSTS:
    UNITS.append(dict(name=f'FL_EndingHost_Event_{host.replace("-", "").replace(" ", "")}', symbol='EndingHost_Event',
                      entry=P2 + 0x180C, source=SRC / 'ending_host_180C.c', ret=0, state=host_state,
                      overlay=f'{host} Ending Host', ovl_base=P2,
                      stubs={**dict([MOVE_IMAGE]), 'EndingHost_Ovl2248': (P2 + 0x2248, (32, 32))},
                      final_extra=final_extra))
