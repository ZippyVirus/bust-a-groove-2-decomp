"""What the units of every whole character share: the two dancers and the rest of the game's memory, and the callees.

A character's own file (strike.py) gives its variables, the arguments of each routine, and a list of its routines;
`units` makes one unit for each routine and side. The form is described in decomp/character_overlays/HOW_TO_ADD.md.

A callee outside the overlay is a stub: its name and arguments are compared, and what it writes is made up from its inputs
(`hashed`), so a wrong input shows in the memory as well. Calls between the character's own routines are real calls.
"""
import hashlib
from pathlib import Path
import random
import struct

import unicorn.mips_const as R

from _copies import disc_name
from overlay_units import CFLAGS

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/character_overlays_retail'
BASES = (0x801CC510, 0x801D3B64)               # where P1's and P2's overlay is loaded
CHARS = 19                                     # rows of the executable's tables

# free memory in the harness
ACTORS = [0x80150000 + 0x1600 * k for k in range(4)]        # P1, P1's companion, P2, P2's companion
NODES = [0x80158000 + 0x2400 * k for k in range(4)]         # 48 nodes of 0xB0 bytes each
LOCALS = [0x80161000 + 0x600 * k for k in range(4)]         # each node's rotation
TEX = (0x80164000, 0x80164100)
STAGE, SCRATCH = 0x80164200, 0x80164400
OT, PRIMS = 0x80165000, 0x8016A000
STATE_STUBS = 0x80172000                                    # what a state table points at: see `table`
CURRENT = 0x80173000                                        # stands for the GTE's matrix registers, as two digests
MATCH_SIDE = 0x8005FC18


def reg(uc, k):
    return uc.reg_read(getattr(R, f'UC_MIPS_REG_A{k}'))


def arg(uc, k):
    if k < 4:
        return reg(uc, k)
    return int.from_bytes(uc.mem_read((uc.reg_read(R.UC_MIPS_REG_SP) + 4 * k) & 0x1FFFFFFF, 4), 'little')


def read(uc, at, n):
    return bytes(uc.mem_read(at & 0x1FFFFFFF, n))


def write(uc, at, data):
    uc.mem_write(at & 0x1FFFFFFF, bytes(data))


def digest(*parts):
    return hashlib.blake2b(repr(parts).encode(), digest_size=32).digest()


def hashed(inputs, outputs, values=(), ret=None, current=False):
    """A callee that reads (argument, bytes) `inputs`, the plain arguments `values` and, if `current`, the matrix that was
    set last, and writes `outputs`."""
    def model(uc, _regs):
        h = digest(*(read(uc, arg(uc, k), n) for k, n in inputs), *(arg(uc, k) for k in values),
                   read(uc, CURRENT, 16) if current else b'')
        for i, (k, n) in enumerate(outputs):
            write(uc, arg(uc, k), h[i:i + n])
        return arg(uc, ret) if ret is not None else 0
    return model


def set_matrix(part, count):
    def model(uc, _regs):
        write(uc, CURRENT + 8 * part, digest(read(uc, arg(uc, 0), count))[:8])
        return 0
    return model


def set_poly(length, code):
    def model(uc, _regs):
        write(uc, arg(uc, 0) + 3, [length])
        write(uc, arg(uc, 0) + 7, [code])
        return 0
    return model


def set_semi_trans(uc, _regs):
    code = read(uc, arg(uc, 0) + 7, 1)[0]
    write(uc, arg(uc, 0) + 7, [code | 2 if arg(uc, 1) else code & 0xFD])
    return 0


def set_draw_tpage(uc, _regs):
    write(uc, arg(uc, 0) + 3, [1])
    write(uc, arg(uc, 0) + 4, struct.pack('<I', (0xE1000000 | arg(uc, 1) << 10 | arg(uc, 2) << 9 | arg(uc, 3) & 0x9FF)
                                          & 0xFFFFFFFF))
    return 0


def memset(uc, _regs):
    write(uc, arg(uc, 0), bytes([arg(uc, 1) & 0xFF]) * arg(uc, 2))
    return arg(uc, 0)


def copy_matrix(uc, _regs):
    write(uc, arg(uc, 0), read(uc, arg(uc, 1), 0x20))
    return 0


def depth(h):
    """A depth from two bytes of a digest and one that chooses: often one of the limits the callers test."""
    return ([0x5F, 0x60, 0x61, 0x105F, 0x1060] + [0x60 + (h[0] | h[1] << 8) % 0x1000] * 5)[h[2] % 10]


def rot_trans_pers(uc, _regs):
    """The same for one point."""
    h = digest(read(uc, arg(uc, 0), 6), read(uc, CURRENT, 16))
    for k in range(3):
        write(uc, arg(uc, 1 + k), h[4 * k:4 * k + 4])
    return depth(h[24:])


def rot_trans_pers4(uc, _regs):
    """Four screen points, p and flag from the four points; the depth is often one of the limits the callers test."""
    h = digest(*(read(uc, arg(uc, k), 6) for k in range(4)), read(uc, CURRENT, 16))
    for k in range(4):
        write(uc, arg(uc, 4 + k), h[4 * k:4 * k + 4])
    write(uc, arg(uc, 8), h[16:20])
    write(uc, arg(uc, 9), h[20:24])
    return depth(h[24:])


def project_points(uc, _regs):
    """PointList_Project: a screen point and a depth for each of `count` points. The callers add two depths."""
    points, screen, z, count = (arg(uc, k) for k in range(4))
    for k in range(count):
        h = digest(k, read(uc, points + 8 * k, 6), read(uc, CURRENT, 16))
        write(uc, screen + 4 * k, h[:4])
        write(uc, z + 4 * k, struct.pack('<i', 4 * depth(h[4:]) + h[7] % 4))
    return 0


def mesh_draw(uc, _regs):
    """Mesh_Draw: what it writes depends on the ordering table it is given, a global."""
    write(uc, arg(uc, 1), digest(read(uc, arg(uc, 0), 16), read(uc, 0x8006EE88, 4))[:16])
    return arg(uc, 1) + 16


def mem(n):
    return 'mem', n


# name: (retail address, each argument's width or what it points at[, what it does])
STUBS = {
    'memset': (0x8004B5CC, (32, 8, 32), memset),
    'rand': (0x8004B5DC, ()),
    'Sfx_Play': (0x8002D230, (32,) * 4),
    'Sfx_PlayInSlot': (0x8002D050, (32,) * 5),
    'Sfx_StopVoice': (0x8002D2DC, (32,)),
    'PointList_Project': (0x8001F278, (32, 32, 32, 32), project_points),
    'LoadImage': (0x80048234, (mem(8), mem(32))),
    'MoveImage': (0x800482F4, (mem(8), 32, 32)),
    'CompMatrix': (0x8004572C, (mem(0x20), mem(0x20), 32), hashed([(0, 0x20), (1, 0x20)], [(2, 0x20)], ret=2)),
    'Copy32Bytes': (0x8001F0C8, (32, mem(0x20)), copy_matrix),
    'SetColorMatrix': (0x80045FAC, (mem(0x12),)),
    'SetBackColor': (0x8004603C, (32, 32, 32)),
    # its last three arguments are work areas in the caller's frame, which C does not place
    'Mesh_Draw': (0x80029588, (32, 32, mem(0x20)), mesh_draw),
    'Object_BuildMatrices': (0x80013430, (32, mem(0x20), mem(12))),
    'ModelNode_DrawIfInFront': (0x80029D84, (32,)),
    'SetRotMatrix': (0x80045F4C, (mem(0x12),), set_matrix(0, 0x12)),
    'SetLightMatrix': (0x80045F7C, (mem(0x12),)),
    'SetTransMatrix': (0x80045FDC, (mem(0x20),), set_matrix(1, 0x20)),
    'RotMatrix': (0x8004633C, (mem(6), 32), hashed([(0, 6)], [(1, 0x12)], ret=1)),
    'RotMatrixYXZ': (0x800465CC, (mem(6), 32), hashed([(0, 6)], [(1, 0x12)], ret=1)),
    'RotMatrixX': (0x80046AEC, (32, mem(0x12)), hashed([(1, 0x12)], [(1, 0x12)], [0], ret=1)),
    'RotMatrixY': (0x80046C8C, (32, mem(0x12)), hashed([(1, 0x12)], [(1, 0x12)], [0], ret=1)),
    'RotMatrixZ': (0x80046E2C, (32, mem(0x12)), hashed([(1, 0x12)], [(1, 0x12)], [0], ret=1)),
    'RotMatrixZYX': (0x8001EEF8, (mem(0x28), 32), hashed([(0, 0x28)], [(1, 0x12)], ret=1)),
    'Matrix_ScaleColumns': (0x8001F110, (mem(0x12), mem(12)), hashed([(0, 0x12), (1, 12)], [(0, 0x12)])),
    'ScaleMatrix': (0x80045E0C, (mem(0x12), mem(12)), hashed([(0, 0x12), (1, 12)], [(0, 0x12)], ret=0)),
    'VectorNormal': (0x8004540C, (mem(12), 32), hashed([(0, 12)], [(1, 12)])),
    'VectorNormalSS': (0x8004543C, (mem(6), 32), hashed([(0, 6)], [(1, 6)])),
    'OuterProduct0': (0x80047B4C, (mem(12), mem(12), 32), hashed([(0, 12), (1, 12)], [(2, 12)])),
    'Gte_Dot': (0x80035C48, (mem(12), mem(12))),
    'TransposeMatrix': (0x800462FC, (mem(0x12), 32), hashed([(0, 0x12)], [(1, 0x12)], ret=1)),
    'MatrixNormal_1': (0x800478BC, (mem(0x12), 32), hashed([(0, 0x12)], [(1, 0x12)], ret=1)),
    'ratan2': (0x8004765C, (32, 32)),
    'ApplyMatrixSV': (0x80045D7C, (mem(0x12), mem(6), 32), hashed([(0, 0x12), (1, 6)], [(2, 6)], ret=2)),
    'ApplyMatrixLV': (0x8004588C, (mem(0x12), mem(12), 32), hashed([(0, 0x12), (1, 12)], [(2, 12)], ret=2)),
    'RotTransSV': (0x80047BAC, (mem(6), 32, 32), hashed([(0, 6)], [(1, 6), (2, 4)], current=True)),
    'RotTransPers': (0x800460AC, (mem(6), 32, 32, 32), rot_trans_pers),
    'RotTransPers4': (0x8004619C, (*[mem(6)] * 4, *[32] * 6), rot_trans_pers4),
    'GetTPage': (0x8004ACFC, (32,) * 4),
    'SetPolyFT4': (0x8004AE6C, (32,), set_poly(9, 0x2C)),
    'SetPolyGT3': (0x8004AE2C, (32,), set_poly(9, 0x34)),
    'SetPolyGT4': (0x8004AEAC, (32,), set_poly(12, 0x3C)),
    'SetLineG2': (0x8004AF2C, (32,), set_poly(4, 0x50)),
    'SetPolyG4': (0x8004AE8C, (32,), set_poly(8, 0x38)),
    'SetSemiTrans': (0x8004AD9C, (32, 32), set_semi_trans),
    'SetDrawTPage': (0x8004AF6C, (32, 32, 32, 16), set_draw_tpage),
    'PolyFT4_DrawScaledCentered_Exe': (0x8002D68C, (8, 8, 8, 16, 16, 8, 8, 16, 16, 16, 16, 32, 32, 32)),
    'Sprite3D_DrawFT4': (0x8002DDE4, (8, 8, 8, mem(6), 8, 8, 16, 16, 16, 16, 32, 32, 32)),
    'Tile_AddRect': (0x8002E96C, (mem(8), mem(4), 32)),
    'Effect_DancerPoint': (0x8002EFFC, (mem(6), 32, 32), hashed([(0, 6)], [(1, 6)], [2])),
    'Dancer_StartVibration': (0x800976AC, (32,)),
    'GameFlow_Empty76D4': (0x800976D4, (32,)),
    'GameFlow_Empty76DC': (0x800976DC, (32,)),
    'Stage11_Event3C1C': (0x801E3C1C, (32,)),
    'Stage11_Event3C78': (0x801E3C78, (32, mem(8), mem(16), 32)),
}


class State:
    """One starting state under construction: writes, and the callees' return values."""

    def __init__(self, rng):
        self.rng, self.blobs, self.rets = rng, [], {}

    def w(self, at, data):
        self.blobs.append((at, bytes(data)))

    def w8(self, at, v):
        self.w(at, [v & 0xFF])

    def w16(self, at, v):
        self.w(at, struct.pack('<H', v & 0xFFFF))

    def w32(self, at, v):
        self.w(at, struct.pack('<I', v & 0xFFFFFFFF))

    def random(self, at, n):
        self.w(at, self.rng.randbytes(n))


def world(st, side, cid):
    """Both dancers and their companions, their textures, the frame, the camera, the stage and the match."""
    rng = st.rng
    other = rng.choice((cid, rng.randrange(18), rng.randrange(18)))
    for k, at in enumerate(ACTORS):
        st.random(at, 0x15A0)
        st.w(at, [rng.choice((1, 1, 0)), rng.choice((1, 1, 0)), rng.choice((1, 1, 0)), rng.choice((1, 1, 0)),
                  cid if k >> 1 == side else other, (k >> 1) + 2 * (k & 1), rng.choice((0, 1)), rng.choice((0, 0, 1))])
        st.w32(at + 0x28, NODES[k])
        st.random(NODES[k], 48 * 0xB0)
        for n in range(48):
            st.w32(NODES[k] + 0xB0 * n + 0x28, LOCALS[k] + 0x20 * n)
        st.random(LOCALS[k], 0x600)
        for off in (0x810, 0x814, 0x818):
            st.w32(at + off, rng.randrange(-0x2000, 0x2000))
        st.w32(at + 0x14E4, rng.choice((0x55, 0x55, 0x1000, 0, rng.randrange(-0x10000, 0x10000))))
    for s in (0, 1):
        st.w32(0x80060E30 + 8 * s, ACTORS[2 * s])
        st.w32(0x80060E34 + 8 * s, rng.choice((ACTORS[2 * s + 1], ACTORS[2 * s + 1], 0)))
        st.random(TEX[s], 0xC0)
        st.w32(0x800548CC + 4 * (CHARS * s + cid), TEX[s])
        st.random(MATCH_SIDE + 0x32 * s, 0x32)
        st.w16(MATCH_SIDE + 0x32 * s + 0x24, rng.choice((2, 3, 0x40, 0x78, rng.randrange(0x7FFF), -0x40)))
        st.w(MATCH_SIDE + 0x32 * s + 0x2C, [rng.choice((0, 1, 2, 2)), rng.choice((0, 0, 1))])
    st.random(SCRATCH, 0x400)
    st.random(STAGE, 0xA0)
    st.w16(STAGE + 4, rng.choice((0x400, 0x400, 0x200, rng.randrange(0x1000))))
    st.w8(STAGE, rng.choice((11, 11, 0, 3, 12)))
    st.w32(0x8008A2C8, STAGE)
    st.w8(0x801EA08C, rng.choice((0, 1, 2, 0xFF)))
    st.random(OT, 0x4100)
    st.random(PRIMS, 0x6000)
    st.w32(0x8006EE88, OT)
    st.w32(0x80052E10, PRIMS)
    st.w32(0x8006EE78, rng.randrange(1 << 32))
    st.w32(0x8006EE80, rng.randrange(1 << 32))
    st.w32(0x8006EE8C, rng.choice((1, 1, 1, 2, 3, 0)))
    st.random(0x8005E4D0, 0x20)
    st.w32(0x80060E20, NODES[0] + 0x1000)
    st.w32(0x80060E28, NODES[2] + 0x1000)
    st.random(0x80060CB8, 4)
    st.w8(0x8005E7C4, rng.choice((0, 0, 0, 1)))
    st.w8(0x8005FBC8, rng.choice((0, 1)))
    st.w8(0x8005E524, rng.choice((0, 0, 1)))
    st.w8(0x8005FBA8, rng.choice((0, 0, 1, 3)))
    st.w16(0x8005E6A4, rng.choice((1, 2, 1, 2, 3, 4, 0)))
    st.rets['rand'] = [rng.choice((rng.randrange(0x8000), rng.randrange(0x8000), 0, 0x100, 0x7FFF)) for _ in range(211)]
    st.rets['GetTPage'] = [rng.randrange(0x10000)]
    st.rets['Stage11_Event3C78'] = [rng.choice((0, 1))]


def table(at, count, name):
    """Stubs for a table of the character's own routines at overlay offset `at`: the C would otherwise call retail's
    routines through it. (That the table itself is right is test_character_overlays.py's to check.)"""
    return {f'{name}_{k}': (STATE_STUBS + 16 * k, (32, 32)) for k in range(count)}


def units(folder, cid, routines, code_end, constants, state, arguments, returns=(), tables=(), undefined=None,
          gte=None, registers=None, nested=None, stubs=None):
    """One unit for each routine and side. `routines` {name: overlay offset}, in order, up to `code_end`; `constants` the
    offset of overlay.c's own read-only data; `state(st, base, side)` writes the character's variables;
    `arguments(name, rng, base, side)` gives one call's; `returns` the routines with a result; `tables` [(offset, count,
    stub name)]; `undefined` {routine: [(offset, bytes)]}, see tools/overlay_copies_diff.py; `gte` {routine: (start, end)},
    the overlay's GTE code that the routine runs; `registers` {routine: f(rng)}, the registers {name: value} a hand-written
    routine takes, and leaves its result in; `nested` {routine: the one it is written in}: a GNU C nested function has no
    entry of its own, so its unit runs the outer one; `stubs` more callees, or others in place of those in STUBS."""
    name = disc_name(folder)
    ends = [*list(routines.values())[1:], code_end]
    out = []
    for side, base in enumerate(BASES):
        for (routine, offset), end in zip(routines.items(), ends):
            def make(rng, routine=routine, base=base, side=side):
                st = State(random.Random(rng.randrange(1 << 64)))
                world(st, side, cid)
                state(st, base, side)
                for at, count, _name in tables:
                    for k in range(count):
                        st.w32(base + at + 4 * k, STATE_STUBS + 16 * k)
                regs = registers[routine](st.rng) if routine in (registers or {}) else {}
                return dict(mem=[], bytes=st.blobs, rets=st.rets, args=arguments((nested or {}).get(routine, routine), st.rng, base, side), regs=regs,
                            results=tuple(regs),
                            clobber=[st.rng.randrange(1 << 32) for _ in range(12)])
            callees = {**STUBS, **(stubs or {})}
            for at, count, label in tables:
                callees.update(table(at, count, label))
            more = {'gte': dict(ref=[tuple(base + at for at in gte[routine])])} if routine in (gte or {}) else {}
            if routine in (nested or {}):
                more['run'] = (base + routines[nested[routine]], nested[routine])
            out.append(dict(name=f'{routine}_P{side + 1}', symbol=routine, entry=base + offset, source=SRC / folder /
                            'overlay.c', ret=32 if routine in returns else 0, state=make, cflags=CFLAGS, stubs=callees,
                            overlay=f'{name} - Costume 1 - P{side + 1}', ovl_base=base,
                            undefined=[(base + at, n) for at, n in (undefined or {}).get(routine, ())],
                            character=folder, side=side, size=end - offset, constants=base + constants,
                            **more))
    return out
