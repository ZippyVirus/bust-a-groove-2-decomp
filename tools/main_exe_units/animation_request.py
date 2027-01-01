"""main_exe_diff unit: Actor_RequestClip 80027B10 with its nested node walker Model_ScreenMatrices 80027AB0
(src/main_executable_retail/animation_request.c).

State (one dancer's request as play makes it). Fixed free RAM 0x80150000..0x8016FFFF holds the fabricated records;
the controllers, flags and globals sit at their retail addresses:

  controllers     g_SideAnimCtrl 80060CC8 (4 x 0x4C); a0 = the side's main controller (callers pass
                  &g_SideAnimCtrl[side * 2]); +0 = the actor; blend words, root rows, word_38 random; queued clip a
                  byte (mostly 0..7, the two-part indexes, else any); wait -5..300 (mode 0 counts it down);
                  queued_param 0xF8000000 or 1..2000
  actor           ACTOR, random bytes then: kind (raw id) weighted to 5 / 6 / 10 / 14 / 12 / 13, else 0..17; side 0/1;
                  fall_armed / companion_shown 0/1; node indexes 0..22; positions and offsets +-0x1000; node world
                  height -0x2000..0x6000 (the landing height then spans < -100, -100..499 and >= 500); scale
                  0x800..0x2000 (never 0: retail traps on a zero divisor); cur_clip from the values the tables test
                  (substitution 'when' clips, 0x45/0x46, 0x7E..0x87) or 0..140; pair_blend 0..0x1800; 30 pose-cache
                  matrices, about a third marked unused (t[0] = 0x80000000)
  partner         g_DancerObjects[side][1]: always present for ids 5 / 6 / 10 / 14 (they create one), else NULL half the
                  time; active 0/1 (mostly 1); the other side's entries point at other random actors
  clip tables     one shared clip length table (u16 x 256, 1..600) and descriptor table (frames 1..400, often < 4)
  globals         g_GameType 1..5, g_FrameStep 0..4, g_floor_hidden -1/0/1, the five pair flag pairs 0/1,
                  g_StageObject (kind 11 half the time, scale 0x80..0x200), g_Stage11Side 0/1, the four hand-node
                  bytes 18..22 (after nodes 14 / 17 that get them as a child, so the tree never loops), g_CameraView / g_PairTarget random
  arguments       mode 0 / 1 / 5 (callers) and rarely 2; clip from every range (logical 0..42, 43..49, 50..99, states
                  100..199 with the dance-start / staged / 0x84 / 106 entries weighted, two-part 200..207, 208..299,
                  >= 300, rarely -1); speed 0x1000 or random; clip_param 0xF8000000, 0, 1..20 or 1..3000

Excluded (documented): mode 0 with ids 10 / 14 while cur_clip is 0x84 / 0x85 -- retail then reads s3 / fp still
holding the caller's registers; only other ids ever play 0x84 / 0x85 (ids 10 / 14 get 0x86 / 0x87), so play never
reaches it.

Stubs (recorded calls with argument widths): Actor_SetClip 8002ABA8 (the clip start, its own routine);
CompMatrix 8004572C, SetColorMatrix 80045FAC, SetBackColor 8004603C, LoadAverage12 800479DC (PsyQ GTE: unicorn has no
COP2); Model_DrawTreeEntry 80029D4C, Actor_DrawShadow
8002BBB8 (draw paths). Stack-pointer arguments are recorded with width 0 (frames differ); instead the models copy
what they receive into LOG (compared RAM): the shadow scale vector and matrix.
CompMatrix writes a deterministic function of its inputs to m2; LoadAverage12 writes (v0 * p0 + v1 * p1) >> 12
(a model, not the GTE's exact saturation: it only has to depend on its inputs). Copy32Bytes 8001F0C8 and
Pose_CopyValidMatrices 800135AC run natively (plain memory copies).
"""
import struct
from pathlib import Path

from unicorn.mips_const import UC_MIPS_REG_SP

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/animation_request.c'

CTRL_BASE = 0x80060CC8
DANCERS = 0x80060E30
FLAGS = 0x80060CA8                       # CA8 follows, CAA swapped, CAC rejoin, CAE centre, CB0 staged (2 bytes each)
ACTOR, PARTNER, OTHER0, OTHER1 = 0x80150000, 0x80152000, 0x80154000, 0x80156000
NODES_A, NODES_P = 0x80158000, 0x8015A000
CLIPLEN, DESCTAB, DESCS = 0x8015C000, 0x8015C400, 0x8015C800
STAGE = 0x8015D000
LOG = 0x8016F000
ACTOR_SIZE, NODE = 0x1600, 0xB0
SUBST_WHEN = [0x0B, 0x0A, 0x09, 0x08, 0x1A, 0x19, 0x18, 0x17, 0x27, 0x26]


def _rand_bytes(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def _s32(rng, lo, hi):
    return rng.randrange(lo, hi) & 0xFFFFFFFF


def _actor(rng, kind, side, nodes):
    a = _rand_bytes(rng, ACTOR_SIZE)
    put = lambda off, fmt, v: struct.pack_into('<' + fmt, a, off, v)
    put(0x0, 'B', rng.choice([1, 1, 1, 0]))
    put(0x3, 'B', rng.choice([0, 1, 1]))
    put(0x4, 'B', kind)
    put(0x5, 'B', side)
    put(0x8, 'B', rng.choice([0, 1, 1]))
    put(0x28, 'I', nodes)
    for k in range(30):                                        # pose cache, some entries unused
        if rng.random() < 0.3:
            put(0x3EC + 32 * k + 0x14, 'I', 0x80000000)
    for off in (0x80A, 0x80C, 0x80D):
        put(off, 'B', rng.randrange(23))
    for k in range(3):
        put(0x810 + 4 * k, 'I', _s32(rng, -0x1000, 0x1000))
        put(0x14B8 + 4 * k, 'I', _s32(rng, -0x1000, 0x1000))
        put(0x1524 + 4 * k, 'I', _s32(rng, -0x800, 0x800))
        put(0x14E4 + 4 * k, 'I', rng.randrange(0x800, 0x2000))
        put(0x14F4 + 4 * k, 'I', rng.randrange(0x800, 0x1800))
        put(0x1504 + 4 * k, 'I', rng.randrange(0x800, 0x1800))
    put(0x828, 'I', CLIPLEN)
    put(0x82C, 'I', DESCTAB)
    put(0x1546, 'H', rng.choice([0x1000, 0x1000, rng.randrange(0, 0x1000), rng.randrange(0x1000, 0x1800)]))
    put(0x154C, 'I', rng.choice([0, 0, 1, 2, rng.randrange(3, 12), rng.choice(SUBST_WHEN), 0x45, 0x46,
                                 rng.randrange(0x7E, 0x88), rng.randrange(0, 141)]))
    return a


def _nodes(rng, base):
    n = _rand_bytes(rng, 32 * NODE)
    free = [0x94, 0x98]                                         # open link fields; every link goes to a later node
    for k in range(32):
        struct.pack_into('<iii', n, k * NODE + 0x40, rng.randrange(-0x1000, 0x1000), rng.randrange(-0x2000, 0x6000),
                         rng.randrange(-0x1000, 0x1000))
        struct.pack_into('<II', n, k * NODE + 0x94, 0, 0)
        if 0 < k < 23:
            struct.pack_into('<I', n, free.pop(rng.randrange(len(free))), base + k * NODE)
            free += [k * NODE + 0x94, k * NODE + 0x98]
    return n


def _clip(rng):
    r = rng.random()
    if r < 0.22:
        return rng.randrange(0, 43)
    if r < 0.27:
        return rng.randrange(43, 50)
    if r < 0.37:
        return rng.randrange(50, 100)
    if r < 0.72:
        return rng.choice([rng.randrange(100, 200), rng.randrange(160, 165), rng.randrange(180, 186),
                           rng.randrange(190, 196), 187, 197, 106, rng.randrange(100, 200)])
    if r < 0.88:
        return rng.randrange(200, 208)
    if r < 0.94:
        return rng.randrange(208, 300)
    if r < 0.99:
        return rng.randrange(300, 400)
    return -1


def state(rng):
    mem, data = [], []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    kind = rng.choice([5, 6, 10, 10, 10, 14, 14, 14, 12, 13, rng.randrange(0, 18)])
    side = rng.randrange(2)
    mode = rng.choice([0, 0, 0, 1, 1, 1, 1, 1, 5, 5, 2])
    a = _actor(rng, kind, side, NODES_A)
    if mode == 0 and kind in (10, 14) and struct.unpack_from('<I', a, 0x154C)[0] in (0x84, 0x85):
        struct.pack_into('<I', a, 0x154C, 0x86 + side)          # excluded combination (see module doc)
    has_partner = kind in (5, 6, 10, 14) or rng.random() < 0.5
    p = _actor(rng, kind, side + 2, NODES_P)                   # companions carry side + 2
    for k in range(3):                                          # the companion stands near the main
        x = struct.unpack_from('<i', a, 0x810 + 4 * k)[0]
        struct.pack_into('<i', p, 0x810 + 4 * k, x + rng.randrange(-0x800, 0x800))
    data += [(ACTOR, a), (PARTNER, p), (OTHER0, _actor(rng, rng.randrange(18), 1 - side, NODES_P)),
             (OTHER1, _actor(rng, rng.randrange(18), 1 - side, NODES_P)), (NODES_A, _nodes(rng, NODES_A)),
             (NODES_P, _nodes(rng, NODES_P))]
    # clip tables
    lens = bytearray()
    for _ in range(256):
        lens += struct.pack('<H', rng.choice([rng.randrange(1, 600), rng.randrange(1, 40)]))
    data.append((CLIPLEN, lens))
    data.append((DESCTAB, b''.join(struct.pack('<I', DESCS + 8 * i) for i in range(256))))
    descs = _rand_bytes(rng, 256 * 8)
    for i in range(256):
        struct.pack_into('<H', descs, 8 * i + 2, rng.choice([1, 2, 3, 4, 5, rng.randrange(4, 400), rng.randrange(4, 400)]))
    data.append((DESCS, descs))
    # controllers (the side's main is a0)
    ctrls = _rand_bytes(rng, 4 * 0x4C)
    for c in range(4):
        o = 0x4C * c
        struct.pack_into('<I', ctrls, o, ACTOR if c == 2 * side else (PARTNER if c == 2 * side + 1 else OTHER0))
        for k in range(5):
            struct.pack_into('<i', ctrls, o + 0x28 + 4 * k, rng.randrange(-0x1000, 0x1000))
        struct.pack_into('<B', ctrls, o + 0x40, rng.choice([rng.randrange(8), rng.randrange(8), rng.randrange(256)]))
        struct.pack_into('<i', ctrls, o + 0x44, rng.choice([-5, 0, 0, 1, 2, 3, rng.randrange(1, 300), rng.randrange(1, 30)]))
        struct.pack_into('<I', ctrls, o + 0x48, rng.choice([0xF8000000, rng.randrange(1, 2000)]))
    data.append((CTRL_BASE, ctrls))
    dancers = [ACTOR, PARTNER if has_partner else 0, OTHER0, OTHER1]
    if side:
        dancers = dancers[2:] + dancers[:2]
    data.append((DANCERS, b''.join(struct.pack('<I', d) for d in dancers)))
    data.append((FLAGS, bytes(rng.choice([0, 1]) for _ in range(10))))
    stage = _rand_bytes(rng, 16)
    stage[0] = rng.choice([11, 11, rng.randrange(16)])
    struct.pack_into('<h', stage, 4, rng.choice([0x100, 0x100, rng.randrange(0x80, 0x200)]))
    data.append((STAGE, stage))
    data.append((0x8005E4D0, _rand_bytes(rng, 32)))                # g_CameraView
    data.append((0x80052C6C, _rand_bytes(rng, 12)))                # g_PairTarget
    add(0x8008A2C8, STAGE, 4)                                      # g_StageObject
    add(0x801EA08C, rng.randrange(2), 1)                           # g_Stage11Side
    add(0x8005E6A4, rng.choice([1, 1, 2, 2, 3, 4, 5]), 2)          # g_GameType
    add(0x8006EE8C, rng.randrange(5), 4)                           # g_FrameStep
    add(0x8005E53C, rng.choice([-1, 0, 1, 1]), 4)                  # g_floor_hidden
    for adr in (0x801D03B7, 0x801D03B8, 0x801D7A0B, 0x801D7A0C):   # pair hand nodes
        add(adr, rng.randrange(18, 23), 1)
    clip = _clip(rng) if mode else rng.choice([0, 0, _clip(rng)])
    param = rng.choice([0xF8000000, 0xF8000000, 0, rng.randrange(1, 21), rng.randrange(1, 3000)])
    args = [CTRL_BASE + 0x98 * side, mode, clip, rng.choice([0x1000, 0x1000, rng.randrange(0x10000)]), param]
    return dict(mem=mem, bytes=data, args=args, clobber=[rng.randrange(1 << 32) for _ in range(12)])


# ---- stub models (they also run on the reference side: identical inputs give identical logs) ----------------------
def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def comp_matrix(uc, regs):
    m0, m1 = _rd(uc, regs[0], 32), _rd(uc, regs[1], 32)
    _wr(uc, regs[2], bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(m0, m1))))
    return regs[2]


def draw_shadow(uc, regs):
    _wr(uc, LOG + 0x20, _rd(uc, regs[1], 12))                  # scale vector
    _wr(uc, LOG + 0x30, _rd(uc, regs[2], 32))                  # shadow matrix
    return 0


def load_average12(uc, regs):
    sp = uc.reg_read(UC_MIPS_REG_SP)
    out = struct.unpack('<I', _rd(uc, sp + 16, 4))[0]
    v0 = struct.unpack('<3i', _rd(uc, regs[0], 12))
    v1 = struct.unpack('<3i', _rd(uc, regs[1], 12))
    p0, p1 = [r - (1 << 32) if r & 0x80000000 else r for r in regs[2:4]]
    res = [((x * p0 + y * p1) >> 12) & 0xFFFFFFFF for x, y in zip(v0, v1)]
    _wr(uc, out, struct.pack('<3I', *res))
    return 0


STUBS = {
    'Actor_SetClip': (0x8002ABA8, (32, 32, 32, 32, 32)),
    'CompMatrix': (0x8004572C, (32, 32, 0), comp_matrix),
    'SetColorMatrix': (0x80045FAC, (32,)),
    'SetBackColor': (0x8004603C, (32, 32, 32)),
    'LoadAverage12': (0x800479DC, (32, 32, 32, 32, 32), load_average12),
    'Model_DrawTreeEntry': (0x80029D4C, (32,)),
    'Actor_DrawShadow': (0x8002BBB8, (32, 0, 0), draw_shadow),
}


UNITS = [
    # void routine: callers never read v0 (match_frame.c / match_flow.c declare it void), so ret=0 masks v0
    dict(name='Actor_RequestClip', nested=[0x80027AB0], entry=0x80027B10, source=SRC, ret=0, state=state, stubs=STUBS),
]
