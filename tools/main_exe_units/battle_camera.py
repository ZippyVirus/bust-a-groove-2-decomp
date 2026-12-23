"""main_exe_diff units: the result shot and attack-target camera (src/main_executable_retail/battle_camera.c).
"""

import struct
from pathlib import Path
from unicorn.mips_const import UC_MIPS_REG_SP
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
CAM_SRC = READABLE / 'battle_camera.c'
ACTOR, COMP, OTHER, OTHER_COMP = 0x80150000, 0x80152000, 0x80154000, 0x80156000
NODES = 0x80158000                                   # 4 x 0x1000 (23 nodes of 0xB0)
STAGE, SHOT, WINNER, RING = 0x8015D000, 0x8015D100, 0x8015D200, 0x8015D300
CLIPS = 0x8015D400                                   # pose tables (+0x824 pointers, +0x828 lengths)
MSCRIPT = 0x8016F000                                 # RotMatrix model bytes
STAGE_PTR, STAGE11_SIDE, DANCERS = 0x8008A2C8, 0x801EA08C, 0x80060E30
NODE = 0xB0


# ---- models (identical on both sides: they depend only on their inputs and the state's script) ---------------------
def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def rot_matrix(uc, regs):
    v = _rd(uc, regs[0], 6)
    s = _rd(uc, MSCRIPT, 32)
    _wr(uc, regs[1], bytes((x + v[i % 6]) & 0xFF for i, x in enumerate(s)))
    return regs[1]


def apply_sv(uc, regs):
    m = struct.unpack('<9h', _rd(uc, regs[0], 18))
    v = struct.unpack('<3h', _rd(uc, regs[1], 6))
    _wr(uc, regs[2], struct.pack('<3H', *[(sum(m[3 * i + j] * v[j] for j in range(3)) >> 12) & 0xFFFF
                                         for i in range(3)]))
    return regs[2]


def camera_target(uc, regs):
    """Actor_GetCameraTarget(actor, out): the actor's root words (+0x14B8..) stand in for its centre."""
    _wr(uc, regs[1], _rd(uc, regs[0] + 0x14B8, 12))
    return 0


def pose_sample(uc, regs):
    """Pose_SampleRoot(actor, clip, data, out, frame): a function of clip, data and frame."""
    sp = uc.reg_read(UC_MIPS_REG_SP)
    frame = struct.unpack('<I', _rd(uc, sp + 16, 4))[0]
    a1, a2 = regs[1], regs[2]
    out = [(a1 * 0x101 + frame) & 0xFFFFFFFF, (a2 ^ (frame * 3)) & 0xFFFFFFFF, (a1 * 7 - a2 + frame) & 0xFFFFFFFF]
    _wr(uc, regs[3], struct.pack('<3I', *out))
    return 0


RESULT_STUBS = {'Actor_GetCameraTarget': (0x80014068, (32, 32), camera_target), 'Random': (0x80018068, ()),
                'Pose_SampleRoot': (0x800128CC, (32, 32, 32, 32, 32), pose_sample),
                'Camera_PlaySlot': (0x80014328, (32, 32, ('mem', 16))),
                'Camera_DefaultResultShot': (0x80014584, ())}
ATTACK_STUBS = {'Actor_GetCameraTarget': (0x80014068, (32, 32), camera_target),
                'RotMatrix': (0x8001EEF8, (('mem', 6), 0), rot_matrix),
                'ApplyMatrixSV': (0x80045D7C, (('mem', 32), ('mem', 6), 0), apply_sv)}

# ---- state pieces ----------------------------------------------------------------------------------------------
class St:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes, self.rets = rng, [], [], {}

    def m(self, a, v, n):
        self.mem.append((a, v & ((1 << 8 * n) - 1), n))

    def b(self, a, data):
        self.bytes.append((a, bytes(data)))

    def done(self, args, **kw):
        return dict(mem=self.mem, bytes=self.bytes, args=args, rets=self.rets,
                    clobber=[self.rng.randrange(1 << 32) for _ in range(12)], **kw)


def put(buf, off, fmt, v):
    fmt = fmt.upper()                                     # store the masked value unsigned
    struct.pack_into('<' + fmt, buf, off, v & ((1 << 8 * struct.calcsize(fmt)) - 1))


def nodes(rng):
    n = bytearray(rng.getrandbits(8 * 0x1000).to_bytes(0x1000, 'little'))
    for k in range(23):
        for off in (0x2E, 0x34, 0x3A):
            put(n, k * NODE + off, 'h', rng.randrange(-0x800, 0x800))
        for off in (0x40, 0x44, 0x48):
            put(n, k * NODE + off, 'i', rng.choice([rng.randrange(-0x4000, 0x4000), rng.randrange(-1 << 31, 1 << 31)]))
    return n


def actor(rng, st, addr, side, nodes_addr, kind=None, fx=None):
    a = bytearray(rng.getrandbits(8 * 0x1800).to_bytes(0x1800, 'little'))
    put(a, 0, 'B', rng.choice([1, 1, 1, 0, 2]))
    put(a, 4, 'B', kind if kind is not None else rng.choice([10, 10, 0, 5, 12, 17, rng.randrange(18)]))
    put(a, 5, 'B', side)
    put(a, 7, 'B', rng.choice([0, 0, 1, rng.randrange(256)]))
    put(a, 0x28, 'I', nodes_addr)
    put(a, 0x80A, 'B', rng.randrange(23))
    for off in (0x810, 0x814, 0x818, 0x14BC, 0x1528, 0x1538, 0x14B8, 0x14C0, 0x14D8, 0x14DC, 0x14E0):
        put(a, off, 'i', rng.choice([rng.randrange(-0x8000, 0x8000), rng.randrange(-1 << 31, 1 << 31)]))
    put(a, 0x1518, 'i', rng.choice([0x1000, rng.randrange(0x800, 0x2000), rng.randrange(-1 << 31, 1 << 31)]))
    put(a, 0x1544, 'H', rng.choice([0, 0x1000, 0x1000, rng.randrange(0x10000)]))
    put(a, 0x154C, 'i', rng.choice([0x5D, 0x5D, 3, rng.randrange(0, 0x60), rng.randrange(1 << 32)]))
    put(a, 0x1554, 'I', rng.choice([0, 5, 14, 15, 16, 100, rng.randrange(1 << 32)]))
    if fx:
        fx(a)
    st.b(addr, a)
    st.b(nodes_addr, nodes(rng))
    return a


def dancers(rng, st, side, kind=None, fx=None, comp_active=None):
    """The dancer at ACTOR (on `side`), its companion, the other side's dancer and companion."""
    here = [ACTOR, COMP]
    there = [OTHER, OTHER_COMP]
    actor(rng, st, ACTOR, side, NODES, kind, fx)
    c = bytearray(rng.getrandbits(8 * 0x1800).to_bytes(0x1800, 'little'))
    put(c, 0, 'B', comp_active if comp_active is not None else rng.choice([1, 1, 0, 2]))
    put(c, 5, 'B', side | 2)
    put(c, 0x28, 'I', NODES + 0x1000)
    put(c, 0x80A, 'B', rng.randrange(23))
    for off in (0x810, 0x818):
        put(c, off, 'i', rng.choice([rng.randrange(-0x8000, 0x8000), rng.randrange(-1 << 31, 1 << 31)]))
    st.b(COMP, c)
    st.b(NODES + 0x1000, nodes(rng))
    actor(rng, st, OTHER, side ^ 1, NODES + 0x2000)
    has_comp = rng.random() < 0.6
    rows = {side: [ACTOR, COMP if has_comp else 0], side ^ 1: [OTHER, OTHER_COMP if rng.random() < 0.3 else 0]}
    st.b(OTHER_COMP, rng.getrandbits(8 * 0x1800).to_bytes(0x1800, 'little'))
    for s in range(2):
        st.m(DANCERS + 8 * s, rows[s][0], 4)
        st.m(DANCERS + 8 * s + 4, rows[s][1], 4)


def stage(rng, st):
    kind = rng.choice([11, 11, 0, 5, 2, rng.randrange(256)])
    view = rng.choice([11, 11, 0, kind, rng.randrange(256)])
    s = bytearray(rng.getrandbits(8 * 16).to_bytes(16, 'little'))
    put(s, 0, 'B', kind)
    put(s, 3, 'B', view)
    put(s, 4, 'h', rng.choice([0x100, 0x80, 0x200, rng.randrange(-0x8000, 0x8000)]))
    st.b(STAGE, s)
    st.m(STAGE_PTR, STAGE, 4)
    st.m(STAGE11_SIDE, rng.choice([0, 1, 0xFF, 0, 1, 0xFF, rng.randrange(256)]), 1)


# ---- units: the camera -----------------------------------------------------------------------------------------
def clip_tables(rng, a):
    put(a, 0x824, 'I', CLIPS)
    put(a, 0x828, 'I', CLIPS + 0x400)


def result_state(rng):
    st = St(rng)
    side = rng.randrange(2)
    dancers(rng, st, side, fx=lambda a: clip_tables(rng, a))
    # the other dancer uses the same tables
    st.b(OTHER + 0x824, struct.pack('<II', CLIPS, CLIPS + 0x400))
    for s, a in ((side, ACTOR), (side ^ 1, OTHER)):
        st.b(a + 7, bytes([rng.choice([0, 1, 1, rng.randrange(256)])]))
        st.b(a + 0x154C, struct.pack('<I', rng.randrange(0, 0xC0)))
    st.b(CLIPS, b''.join(struct.pack('<I', rng.randrange(1 << 32)) for _ in range(0x100)))
    st.b(CLIPS + 0x400, b''.join(struct.pack('<H', rng.randrange(0x10000)) for _ in range(0x100)))
    for s in range(2):
        st.m(0x801CC4F8 + 2 * s, rng.choice([0x8C, 0x8D, 0x8E, 0x8F, rng.randrange(0x8C, 0x90),
                                             rng.randrange(0x2E, 0xB0)]), 2)
    stage(rng, st)
    st.b(STAGE, bytes([rng.choice([5, 5, 11, 11, 0, 2, rng.randrange(256)])]))   # the real kind (camera code)
    st.m(0x8005FB89, rng.choice([1, 2, 1, 2, 0, 3, rng.randrange(256)]), 1)
    st.m(0x8005E528, rng.randrange(1 << 32), 4)
    st.b(SHOT, rng.getrandbits(128).to_bytes(16, 'little'))
    st.b(WINNER, rng.getrandbits(32).to_bytes(4, 'little'))
    st.rets['Random'] = [rng.randrange(1 << 32) for _ in range(3)]
    return st.done([WINNER, SHOT])


def attack_state(rng):
    st = St(rng)
    side = rng.randrange(2)
    dancers(rng, st, side)
    # g_DancerObjects[0][0] / [1][0] in side order (the routine indexes by owner)
    stage(rng, st)
    st.m(0x8005FC36, rng.choice([0, 0, 1, rng.randrange(0x10000)]), 2)
    st.m(0x8005FC68, rng.choice([0, 0, 1, rng.randrange(0x10000)]), 2)
    st.m(0x8005E525, rng.choice([1, 2, 1, 2, 3, 0, rng.randrange(256)]), 1)
    st.m(0x8005E44E, rng.choice([1, 5, 30, 0, 0xFF, rng.randrange(256)]), 1)
    st.m(0x8005E560, rng.randrange(1 << 32), 4)
    st.m(0x8005E3C8, rng.getrandbits(8 * 32), 32)                  # eye and target
    st.m(0x8005E4F0, rng.getrandbits(8 * 16), 16)
    st.m(0x8005E550, rng.getrandbits(8 * 16), 16)
    st.b(MSCRIPT, rng.getrandbits(8 * 32).to_bytes(32, 'little'))
    return st.done([])

UNITS = [
    dict(name='Camera_StartResultShot', entry=0x8001525C, source=CAM_SRC, ret=0, state=result_state,
         stubs=RESULT_STUBS),
    dict(name='Camera_UpdateAttackTarget', entry=0x800163DC, source=CAM_SRC, ret=0, state=attack_state,
         stubs=ATTACK_STUBS),
]
