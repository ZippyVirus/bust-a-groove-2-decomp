"""main_exe_diff units: pose matrix blend and clip root offset (src/main_executable_retail/pose_blend.c).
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


# ---- Pose_BlendMatrix 80012140 (helpers 800120CC Pose_LerpRow, 800122E0 Pose_NormalizeRow) ------------------------
POSE_SRC = READABLE / 'pose_blend.c'
MA, MB, MOUT = 0x80150000, 0x80151000, 0x80152000


def matrix_bytes(rng, pose=True):
    def row():
        if rng.random() < .85:
            return [rng.randint(-0x1000, 0x1000) for _ in range(3)]
        return [rng.choice((-0x8000, 0x7FFF, 0, 1, -1, rng.randrange(-0x8000, 0x8000))) for _ in range(3)]
    flag = 0x80000000 if pose and rng.random() < .12 else rng.randrange(1 << 32)
    return struct.pack('<9hH', *(row() + row() + row()), rng.randrange(0x10000)) + struct.pack('<I', flag) +         rng.randbytes(8)


def blend_state(rng):
    st = St(rng)
    n = rng.choice([0, 1, 2, 3, 5, 8, -1]) if rng.random() < .3 else rng.randint(1, 8)
    for k in range(max(n, 0) + 1):
        st.b(MA + 0x20 * k, matrix_bytes(rng))
        st.b(MB + 0x20 * k, matrix_bytes(rng))
    st.b(MOUT, rng.randbytes(0x20 * (max(n, 0) + 1)))
    t = rng.choice((0, 0x1000, 0x800, 1, 0xFFF)) if rng.random() < .25 else rng.randint(0, 0x1000)
    st.b(0x80010000 - 0x100, rng.randbytes(0x100))        # what an index below the rsqrt table reads
    return st.done([MA, MB, MOUT, t, n & 0xFFFFFFFF], scratch=rng.randbytes(0x400),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


def lerp_state(rng):
    st = St(rng)
    for a in (MA, MB, MOUT):
        st.b(a, matrix_bytes(rng))
    t = rng.choice([0, 0x1000, 0x800, rng.randint(0, 0x1000), rng.randrange(1 << 32)])
    return st.done([MA, MB, t, (0x1000 - t) & 0xFFFFFFFF, MOUT], scratch=rng.randbytes(0x400), **gte_regs(rng))


# ---- Clip_RootOffset 800128CC -----------------------------------------------------------------------------------------
ACTOR, CLIPS, STAGE_REC, ROOT_OUT = 0x80150000, 0x80156000, 0x8015D000, 0x8015E000
STAGE_PTR, ADDED_TRACK, ROBO_TINY = 0x8008A2C8, 0x80052684, 0x801DB8DC


def root_state(rng):
    st = St(rng)
    actor = bytearray(rng.randbytes(0x1560))          # 'mem' is written before 'bytes': fields go into the blob
    struct.pack_into('<I', actor, 0x824, CLIPS)
    struct.pack_into('<I', actor, 0x154C, rng.randint(0, 3))
    actor[5] = rng.choice([0, 1, 2, 3, rng.randrange(256)])
    actor[7] = rng.choice([0, 0, 1, rng.randrange(256)])
    st.b(ACTOR, actor)
    for k in range(4):
        st.m(CLIPS + 4 * k, CLIPS + 0x100 + 0x20 * k, 4)
        st.m(CLIPS + 0x100 + 0x20 * k + 6, rng.choice([0, 1, 2, 3, 4, 5, 8, 0xFF]), 1)
    st.m(STAGE_PTR, STAGE_REC, 4)
    st.m(STAGE_REC, rng.choice([11, 11, 0, 0, 5, rng.randrange(256)]), 1)
    track = rng.choice([0xC6, 0xC6, 0, 0xC5, rng.randrange(256)])
    st.m(ADDED_TRACK, track, 1)
    st.b(ROBO_TINY, bytes(rng.choice([0, 0, 1, rng.randrange(256)]) for _ in range(256)))
    st.b(ROOT_OUT, rng.randbytes(16))
    return st.done([ACTOR, rng.randrange(1 << 32), rng.randrange(1 << 32), ROOT_OUT,
                    rng.choice([0, 1, 7, 8, 9, 0x40, rng.randrange(1 << 16), rng.randrange(1 << 32)])],
                   rets={'Clip_SampleRoot': [rng.randrange(1 << 32)]}, track=track,
                   clobber=[rng.randrange(1 << 32) for _ in range(12)])

UNITS = [
    dict(name='Pose_LerpRow', entry=0x800120CC, source=POSE_SRC, ret=0, state=lerp_state, stubs={},
         gte=dict(ref=[(0x800120CC, 0x80012140)])),
    dict(name='Pose_BlendMatrix', entry=0x80012140, source=POSE_SRC, ret=0, state=blend_state, stubs={},
         gte=dict(ref=[(0x800120CC, 0x800123E8)])),
    dict(name='Clip_RootOffset', entry=0x800128CC, source=POSE_SRC, ret=0, state=root_state,
         stubs={'Clip_SampleRoot': (0x800126B8, (32, 32, 32, 32))}),
]
