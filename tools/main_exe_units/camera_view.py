"""main_exe_diff units: the camera view matrix (src/main_executable_retail/camera_view.c).
"""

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


# ---- Clip_RootOffset 800128CC -----------------------------------------------------------------------------------------
ACTOR, CLIPS, STAGE_REC, ROOT_OUT = 0x80150000, 0x80156000, 0x8015D000, 0x8015E000
STAGE_PTR, ADDED_TRACK, ROBO_TINY = 0x8008A2C8, 0x80052684, 0x801DB8DC

# ---- Camera_BuildView 80017A50 ----------------------------------------------------------------------------------------
CAM_SRC = READABLE / 'camera_view.c'
APPLY_MATRIX_LV = (0x8004588C, 0x80045A00)         # PsyQ ApplyMatrixLV (MVMVA), run natively on the model
DANCER_OBJS, DANCER_A = 0x80060E30, 0x80154000


def camera_state(rng):
    st = St(rng)
    small = lambda: rng.choice([0, 0, 1, 2, 3, rng.randrange(256)])
    for k in range(3):
        st.m(0x8005E538 + 4 * k, rng.choice([rng.randint(-0x8000, 0x8000), rng.randrange(1 << 32)]), 4)
    st.m(0x8005E4C4, rng.choice([0, 1, rng.randrange(256)]), 1)
    st.m(0x8005E548, s16(rng), 2)
    st.m(0x8005E530, rng.randrange(1 << 64), 8)                    # angles
    st.m(0x8005E500, rng.randrange(1 << 256), 32)                  # g_CameraRot (RotMatrix rewrites it)
    st.m(0x8005E4D0, rng.randrange(1 << 256), 32)                  # g_CameraView (Copy32Bytes rewrites it)
    st.m(0x8005E560, rng.choice([0, rng.randint(-0x1000, 0x1000), rng.randrange(1 << 32)]), 4)
    st.m(0x8005E4C0, rng.choice([0, rng.randint(-0x400, 0x400)]), 4)
    st.m(0x8005FC36, rng.choice([0, 0, 1, s16(rng)]), 2)
    st.m(0x8005FC68, rng.choice([0, 0, 1, s16(rng)]), 2)
    stage = bytearray(rng.randbytes(0x60))
    stage[0] = rng.choice([11, 11, 11, 5, 5, 0, rng.randrange(256)])
    st.b(STAGE_REC, stage)
    st.m(STAGE_PTR, STAGE_REC, 4)
    st.m(0x801EA08C, rng.choice([0, 1, 0xFF, rng.randrange(256)]), 1)
    st.m(0x8005FB4A, small(), 1)
    st.m(0x8005FBCA, rng.choice([0, 1, small()]), 1)
    st.m(0x8005FB89, small(), 1)
    st.m(0x8005E6A4, rng.choice([1, 1, 2, 3, 4, s16(rng)]), 2)
    st.m(0x8005FC81, rng.choice([0, 1, small()]), 1)
    st.m(0x8005FBB0, rng.choice([0, 1, 1, 2, small()]), 1)
    for k in range(-2, 2):                                          # (s8)(side ^ 1) is -2..1
        obj = DANCER_A + 0x2000 * (k + 2)
        st.m(DANCER_OBJS + 8 * k, obj, 4)
        st.b(obj + 0x14C4, rng.randbytes(0x20))
    st.m(0x8005E3E8, rng.choice([0, 0, 1, rng.randrange(256)]), 1)
    st.m(0x8005E3EA, rng.choice([0, 0, 1, s16(rng)]), 2)
    st.m(0x8005E4CC, rng.choice([0, 0, 1, rng.randrange(1 << 32)]), 4)
    regs = gte_regs(rng)
    return st.done([], scratch=rng.randbytes(0x400), aspect=rng.choice([0x199A, 0x1334, rng.randrange(0x10000)]),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **regs)

UNITS = [
    dict(name='Camera_BuildView', entry=0x80017A50, source=CAM_SRC, ret=0, state=camera_state,
         stubs={'Camera_ConcatTargetInverse': (0x80017DE8, (('mem', 0x20),))},
         gte=dict(ref=[(0x80017A50, 0x80017DE8)], native=[APPLY_MATRIX_LV])),
]
