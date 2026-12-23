"""main_exe_diff units: projection of a point list (src/main_executable_retail/point_list.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
SCRATCH = 0x1F800000

# ---- state helpers ----------------------------------------------------------------------------------------------------
class St:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes_ = rng, [], []

    def m(self, a, v, n):
        self.mem.append((a, v & ((1 << 8 * n) - 1), n))

    def b(self, a, data):
        self.bytes_.append((a, bytes(data)))

    def done(self, args, **kw):
        return dict(mem=self.mem, bytes=self.bytes_, args=args, **kw)


def s16(rng, lo=-0x8000, hi=0x7FFF):
    return rng.randint(lo, hi) & 0xFFFF


def gte_regs(rng, h=None):
    """Plausible GTE registers: a rotation matrix of unit-ish rows (or random), translation, light/colour matrices,
    BK/FC, the screen offset and H (the game's 0x180, or random), DQA/DQB, ZSF3/4; random data registers."""
    c = []
    for r in range(5):                                   # rotation
        c.append((r, rng.choice([rng.randrange(1 << 32), (s16(rng, -0x1000, 0x1000) | s16(rng, -0x1000, 0x1000) << 16)])))
    for r in (5, 6, 7):                                  # TR
        c.append((r, rng.choice([rng.randint(-0x4000, 0x4000), rng.randint(0, 0x8000), rng.randrange(1 << 32)])))
    for r in range(8, 21):                               # light, BK, light colour
        c.append((r, rng.choice([rng.randrange(1 << 32), s16(rng, -0x1000, 0x1000) | s16(rng, -0x1000, 0x1000) << 16,
                                 rng.randint(0, 0x1000)])))
    for r in (21, 22, 23):                               # FC
        c.append((r, rng.choice([rng.randint(0, 0xFF0), rng.randrange(1 << 32)])))
    c += [(24, rng.choice([0x1000000, 0x1400000, rng.randrange(1 << 32)])),
          (25, rng.choice([0x780000, 0x800000, rng.randrange(1 << 32)])),
          (26, h if h is not None else rng.choice([0x180, 0x200, 0x100, rng.randrange(0x10000)])),
          (27, rng.choice([rng.randrange(0x10000), 0xFFFF - 0x80])), (28, rng.randrange(1 << 32)),
          (29, rng.randrange(0x10000)), (30, rng.randrange(0x10000))]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(gte_c=c, gte_d=d)


def svec_words(rng, n, extra=2, span=0x2000):
    out = bytearray()
    for _ in range(n + extra):
        out += struct.pack('<4h', *(rng.randint(-span, span) for _ in range(3)), rng.randint(-0x8000, 0x7FFF))
    return out


# ---- Mesh_TransformVertices 80035F60 -----------------------------------------------------------------------------------
VERTS, XY, Z = 0x80150000, 0x80158000, 0x8015C000

# ---- PointList_Project 8001F278 ---------------------------------------------------------------------------------------
PL_SRC = READABLE / 'point_list.c'

# the PsyQ GTE helpers it calls, run natively on both sides (same bytes in every image) on the same model
GTE_HELPERS = [(0x80045FFC, 0x80046010), (0x8004601C, 0x80046030), (0x800460AC, 0x800460DC), (0x80047BDC, 0x80047C08)]


def point_list_state(rng):
    st = St(rng)
    n = rng.choice([2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, rng.randint(2, 0x60)])
    span = rng.choice([0x100, 0x1000, 0x7FFF])
    st.b(VERTS, svec_words(rng, n, 3, span))
    xy, z = rng.choice([(XY, Z), (XY, Z), (SCRATCH, SCRATCH + 0x200)])
    st.b(XY, rng.randbytes(4 * n + 16))
    st.b(Z, rng.randbytes(4 * n + 16))
    regs = gte_regs(rng)
    regs['gte_c'].append((31, rng.randrange(1 << 32)))
    return st.done([VERTS, xy, z, n], scratch=rng.randbytes(0x400),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **regs)

UNITS = [
    dict(name='PointList_Project', entry=0x8001F278, source=PL_SRC, ret=0, state=point_list_state, stubs={},
         gte=dict(ref=[(0x8001F278, 0x8001F450)], native=GTE_HELPERS)),
]
