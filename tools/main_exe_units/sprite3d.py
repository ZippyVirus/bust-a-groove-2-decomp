"""main_exe_diff units: the six billboard routines (src/main_executable_retail/sprite3d.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'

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


# ---- the billboard routines 8002DB48 / 8002DDE4 / 8002E064 / 8002E2E4 / 8002E580 / 8002EC64 --------------------------
SPRITE_SRC = READABLE / 'sprite3d.c'
GTE_LIB = [(0x80045F4C, 0x80046030), (0x800460AC, 0x800460DC)]    # Set*Matrix, stsz3/stsxy3, RotTransPers
SPR_POS, SPR_PRIMS, SPR_OT = 0x80150000, 0x80158000, 0x80160000


def view_words(rng):
    """A camera-like MATRIX: rows near unit length, t with depth mostly in the billboard range."""
    m = [rng.randint(-0x300, 0x300) for _ in range(9)]
    for k in (0, 4, 8):
        m[k] = rng.choice([0x1000, 0xC00, -0x1000, rng.randint(-0x1000, 0x1000)])
    if rng.random() < .15:
        m = [rng.randint(-0x8000, 0x7FFF) for _ in range(9)]
    tr = [rng.randint(-0x600, 0x600), rng.randint(-0x600, 0x600), rng.choice([rng.randint(0x100, 0x4400),
                                                                              rng.randint(-0x8000, 0x10000)])]
    if rng.random() < .15:          # no rotation: SZ3 = t.z exactly, the billboards' depth limits (otz 0x60 / 0x105F)
        m = [0] * 9
        tr[2] = rng.choice([0x17C, 0x17F, 0x180, 0x183, 0x417C, 0x417F, 0x4180, 0x4183])
    return m, tr


def sprite_state(rng, rotated=False):
    st = St(rng)
    regs = gte_regs(rng, h=rng.choice([0x180, 0x180, 0x200, rng.randrange(0x10000)]))
    m, tr = view_words(rng)
    c = dict(regs['gte_c'])
    c[0], c[1] = (m[0] & 0xFFFF) | (m[1] & 0xFFFF) << 16, (m[2] & 0xFFFF) | (m[3] & 0xFFFF) << 16
    c[2], c[3], c[4] = (m[4] & 0xFFFF) | (m[5] & 0xFFFF) << 16, (m[6] & 0xFFFF) | (m[7] & 0xFFFF) << 16, m[8] & 0xFFFF
    c[5], c[6], c[7] = (x & 0xFFFFFFFF for x in tr)
    c[31] = rng.choice([0, 0, 0, 0x1000, 0x80001000, rng.randrange(1 << 32)])
    regs['gte_c'] = sorted(c.items())
    m2, tr2 = view_words(rng)
    st.b(0x8005E4D0, struct.pack('<9hH3i', *m2, rng.randrange(0x10000), *tr2))
    st.b(SPR_POS, struct.pack('<4h', *(rng.randint(-0x400, 0x400) for _ in range(3)), rng.randrange(-0x8000, 0x8000)))
    st.m(0x8006EE84, rng.choice([0x180, 0x180, 0x100, 0x200, rng.randint(1, 0x7FFF), -rng.randint(1, 0x7FFF)]), 4)
    st.m(0x80052E10, SPR_PRIMS, 4)
    st.m(0x8005E560, rng.choice([0, 0x200, -0x100, rng.randrange(1 << 32)]), 4)
    st.b(SPR_PRIMS, rng.randbytes(0x30))
    st.b(SPR_OT, rng.randbytes(0x4400))
    wh = lambda: rng.choice([rng.randint(1, 0x80), rng.randint(-0x80, 0x100), rng.randrange(1 << 32)])
    args = [rng.randrange(1 << 32), rng.randrange(1 << 32), rng.randrange(1 << 32), SPR_POS,
            rng.randrange(1 << 32), rng.randrange(1 << 32), rng.randrange(1 << 32), wh(), wh(), rng.randrange(1 << 32),
            rng.choice([0x1000, 0x800, 0x2000, rng.randint(0, 0x4000), rng.randrange(1 << 32)])]
    if rotated:
        args.append(rng.choice([0, 0x400, 0x800, rng.randrange(0x10000), rng.randrange(1 << 32)]))
    args += [rng.choice([0, 0, 1, 2, 3, 4, rng.randrange(1 << 32)]), SPR_OT]
    return st.done(args, magic=rng.choice([0x66666667, 0x4CCCCCCE, rng.randrange(1 << 32)]),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **regs)

UNITS = [
    dict(name='Sprite3D_DrawFT4Cam', entry=0x8002DB48, source=SPRITE_SRC, ret=0, state=sprite_state, stubs={}, gte=dict(ref=[(0x8002DB48, 0x8002DDE4)], native=GTE_LIB)),
    dict(name='Sprite3D_DrawFT4', entry=0x8002DDE4, source=SPRITE_SRC, ret=0, state=sprite_state, stubs={}, gte=dict(ref=[(0x8002DDE4, 0x8002E064)], native=GTE_LIB)),
    dict(name='Sprite3D_DrawFT4Mirror', entry=0x8002E064, source=SPRITE_SRC, ret=0, state=sprite_state, stubs={}, gte=dict(ref=[(0x8002E064, 0x8002E2E4)], native=GTE_LIB)),
    dict(name='Sprite3D_DrawFT4Base', entry=0x8002E2E4, source=SPRITE_SRC, ret=0, state=sprite_state, stubs={}, gte=dict(ref=[(0x8002E2E4, 0x8002E580)], native=GTE_LIB)),
    dict(name='Sprite3D_DrawFT4Rotated', entry=0x8002E580, source=SPRITE_SRC, ret=0,
         state=lambda r: sprite_state(r, True), stubs={}, gte=dict(ref=[(0x8002E580, 0x8002E96C)], native=GTE_LIB)),
    dict(name='Sprite3D_DrawFT4Standing', entry=0x8002EC64, source=SPRITE_SRC, ret=0, state=sprite_state, stubs={}, gte=dict(ref=[(0x8002EC64, 0x8002EFFC)], native=GTE_LIB)),
]
