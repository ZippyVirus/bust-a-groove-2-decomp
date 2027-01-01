"""main_exe_diff units: small actor, camera and model-node routines (src/main_executable_retail/actor_core.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
ACTOR_SRC, ARCH_SRC, MC_SRC = READABLE / 'actor_core.c', READABLE / 'archive_core.c', READABLE / 'memcard_retry.c'
FREE = 0x80150000            # fabricated records: 0x80150000..0x8016FFFF
LOG = 0x8016F000             # what modelled stubs saw (compared RAM)


# ---- helpers ----------------------------------------------------------------------------------------------------------
def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


def _log_append(uc, data):
    """Append data (16 bytes) to the LOG ring (255 slots)."""
    n = struct.unpack('<I', _rd(uc, LOG, 4))[0]
    _wr(uc, LOG + 0x10 + 0x10 * (n % 255), data[:0x10].ljust(0x10, b'\0'))
    _wr(uc, LOG, struct.pack('<I', n + 1))


def gte_regs(rng):
    """Random GTE control and data registers (the routines here read none of them; the trace compares the file)."""
    c = [(r, rng.randrange(1 << 32)) for r in range(31)]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(gte_c=c, gte_d=d)


# ==== Camera_InitMatch 80013E50 =========================================================================================
CAM_LO, CAM_HI = 0x8005E3C0, 0x8005E560
STAGE_REC, PATHS = FREE + 0x100, FREE + 0x200


def _cam_snapshot(uc, regs):
    """Camera state as the callee would see it (CRC of 8005E3C0..8005E560)."""
    import zlib
    _log_append(uc, struct.pack('<I', zlib.crc32(_rd(uc, CAM_LO, CAM_HI - CAM_LO))))
    return 0


def cam_state(rng):
    mem = [(LOG, 0, 0x1000)]
    for a in range(CAM_LO, CAM_HI, 4):                          # stale director state
        mem.append((a, rng.randrange(1 << 32), 4))
    mem.append((0x8005E6A4, rng.choice([4, 4, 4, 0, 1, 2, 3, 5, 0x104, rng.randrange(0x10000)]), 2))   # g_GameType
    mem.append((0x8008A2C8, STAGE_REC, 4))                       # g_StageObject
    rec = bytearray(rng.randbytes(0xA8))
    rec[0] = rng.choice([0, 0, 0, 1, 11, 16, rng.randrange(256)])
    struct.pack_into('<I', rec, 0xA4, PATHS)
    mem.append((STAGE_REC, int.from_bytes(rec, 'little'), len(rec)))
    mem.append((PATHS, rng.choice([FREE + 0x400, rng.randrange(1 << 32)]), 4))
    return dict(mem=mem, args=[], clobber=_clobber(rng),
                rets={'Random': [rng.randrange(0x8000)], 'GetRCnt': [rng.randrange(0x10000)]})


CAM_STUBS = {'Camera_ResetDirector': (0x80014584, (), _cam_snapshot),
             'Camera_StartResultPath': (0x80016BA8, (), _cam_snapshot),
             'Camera_StartPath': (0x80014300, (32, 32, 32)),
             'Random': (0x80018068, ()),
             'GetRCnt': (0x8004B828, (32,)),
             'Camera_Seed': (0x80018060, (32,)),     # 8 bytes before Random: its 12-byte stub's delay slot is
                                                     # Random's stub word (both sides alike)
             'Camera_ResetShake': (0x80017F18, (), _cam_snapshot),
             'Camera_ResetFade': (0x80018560, ()),
             'Camera_ResetFlash': (0x80018088, ())}

# ==== Actor_StartEffect 80019AE0 ========================================================================================
ACTOR = FREE + 0x1000


def effect_state(rng):
    actor = bytearray(rng.randbytes(0x1800))
    actor[5] = rng.choice([0, 1, 0, 1, 2, 3])
    ident = rng.choice(list(range(0, 24)) + [0x0F, 0x10, 0x11, 0x12, 0x13, 0x15, 1, 2, 3, 19,
                                             rng.randrange(0x10000), 0x10000 + rng.randrange(24),
                                             rng.randrange(1 << 32)])
    mem = [(0x8005E670, rng.randrange(1 << 32), 4)]
    return dict(mem=mem, bytes=[(ACTOR, actor)], args=[ACTOR, ident], clobber=_clobber(rng))


EFFECT_STUBS = {'Effect_StartHitA': (0x8001A640, (32,)), 'Effect_StartHitB': (0x80019D20, (32,)),
                'Effect_StartBurst': (0x8001B320, (32,)), 'Effect_StartCounterRing': (0x80018BE0, (32,))}


# ==== Actor_GetAnimStatus 80027A80 ======================================================================================
def anim_state(rng):
    wait = rng.choice([0, 0, 1, 2, -1, -0x80000000, 0x7FFFFFFF, rng.randrange(1 << 32)])
    return dict(mem=[(ACTOR + 0x44, wait & 0xFFFFFFFF, 4)], args=[ACTOR], clobber=_clobber(rng),
                rets={'Anim_PeekEndFlags': [rng.choice([0, 1, 2, 3, rng.randrange(1 << 32)])]})


# ==== Clip_SeekFrame 800126B8 ===========================================================================================
BLOCK, CLIP, CLIP2 = FREE + 0x2000, FREE + 0x3000, FREE + 0x8000


def make_clip(rng, base):
    """A clip: +0 offset of the stream table - 4, +4 u16 key count, +6 key step, +7 extra channels n, +8 their ids;
    streams {u16 length, s16 start, length - 4 code bytes} for the root then 3 per extra channel. Returns (bytes,
    count, step, layout {channel: [(start pointer, start value)] * 3})."""
    count = rng.choice([1, 2, 3, 5, 8, 16, rng.randint(1, 40)])
    step = rng.choice([0, 1, 1, 2, 2, 3, 4, rng.randrange(256) if rng.random() < .05 else 2])
    nx = rng.choice([0, 1, 2, 3, 5, 8, 29, rng.randint(0, 12)])
    ids = rng.sample(range(30), min(nx, 30))
    head = bytearray(struct.pack('<IHBB', 0, count, step, len(ids)) + bytes(ids))
    head += bytes(-len(head) % 4)
    struct.pack_into('<I', head, 0, len(head) - 4)
    body = bytearray()
    layout = {}
    for ch in [0] + [i + 1 for i in ids]:
        layout[ch] = []
        for k in range(3):
            n = 3 * count + rng.randint(0, 8)
            if ch == 0:
                codes = bytes(rng.choice([0x80, rng.randrange(256), rng.randrange(256)]) for _ in range(n))
            else:
                codes = bytes(rng.choice([0xF0 | rng.randrange(16), rng.randrange(256), 0x78]) for _ in range(n))
            start = rng.randrange(0x10000)
            layout[ch].append((base + len(head) + len(body) + 4, start))
            body += struct.pack('<HH', n + 4, start) + codes
    return bytes(head + body), count, step, layout


def bind_block(rng, block, clip_addr, count, layout, arg):
    """The block as Clip_Bind leaves it, then advanced to a random key (pointers moved into their streams)."""
    struct.pack_into('<IHH', block, 0, clip_addr, arg & 0xFFFF, count)
    cur = rng.choice([0, 0, rng.randrange(count), count - 1])
    struct.pack_into('<I', block, 8, cur)
    for ch in range(31):
        if ch in layout:
            for k, (p, v) in enumerate(layout[ch]):
                off = rng.choice([0, rng.randrange(3 * cur + 1)])
                struct.pack_into('<I', block, 0xC + 4 * (3 * ch + k), p)
                struct.pack_into('<I', block, 0x180 + 4 * (3 * ch + k), p + off)
                struct.pack_into('<h', block, 0x2F4 + 8 * ch + 2 * k, v - 0x10000 if v >= 0x8000 else v)
        else:
            struct.pack_into('<I', block, 0xC + 12 * ch, 0)
            struct.pack_into('<I', block, 0x180 + 12 * ch, 0)
    return cur


def clip_state(rng):
    data, count, step, layout = make_clip(rng, CLIP)
    data2, count2, step2, layout2 = make_clip(rng, CLIP2)
    block = bytearray(rng.randbytes(0x500))
    arg = rng.randrange(1 << 32)
    use = rng.choice(['bound', 'bound', 'other', 'random'])
    cur = 0
    if use == 'bound':
        cur = bind_block(rng, block, CLIP, count, layout, arg)
    elif use == 'other':
        bind_block(rng, block, CLIP2, count2, layout2, arg)
    else:
        struct.pack_into('<I', block, 0, rng.randrange(1 << 32))
    keys = count * max(step, 1)
    frame = rng.choice([0, cur, cur + 1, max(cur - 1, 0), count - 1, count, count + 5, keys - 1, keys,
                        rng.randrange(keys + 1), rng.randrange(keys + 1), rng.randrange(1 << 32)])
    return dict(bytes=[(CLIP, data), (CLIP2, data2), (BLOCK, block)], mem=[],
                args=[BLOCK, arg, CLIP, frame & 0xFFFFFFFF], clobber=_clobber(rng))


# ==== ModelNode_ComposeTree 80013430 / ModelNode_DrawIfInFront 80029D84 ================================================
NODES, SRCM, PARENT, SCALE, LIGHTM = FREE + 0x4000, FREE + 0x5000, FREE + 0x5800, FREE + 0x5900, FREE + 0x5A00


def draw_state(rng):
    z = rng.choice([0, 1, 3, 4, 0x3FFC, 0x3FFF, 0x4000, 0x4003, -1, -4, -0x10000, 0x7FFFFFFF, -0x80000000,
                    rng.randrange(0x4000), rng.randrange(1 << 32)])
    return dict(mem=[(NODES + 0x88, z & 0xFFFFFFFF, 4)], args=[NODES], clobber=_clobber(rng))


# ==== RotMatrixZYX 8001EEF8 / Vec_ScaleToShort 80035CFC (GTE) ===========================================================
ANGLES, OUTM, VEC_IN, VEC_OUT = FREE + 0x6000, FREE + 0x6100, FREE + 0x6200, FREE + 0x6300


def rot_state(rng):
    ang = [rng.choice([0, 0x400, 0x800, 0xC00, 0xFFF, 0x1000, rng.randrange(0x1000), rng.randrange(0x10000)])
           for _ in range(4)]
    return dict(mem=[], bytes=[(ANGLES, struct.pack('<4H', *ang)), (OUTM, rng.randbytes(0x20))],
                args=[ANGLES, OUTM], scratch=rng.randbytes(0x400), clobber=_clobber(rng), **gte_regs(rng))


def vec_state(rng):
    def comp():
        bits = rng.choice([0, 1, 4, 13, 14, 15, 16, 20, 28, 31, 32])
        v = rng.randrange(1 << bits) if bits else 0
        return (-v if rng.random() < .5 else v) & 0xFFFFFFFF
    vec = [comp() for _ in range(3)]
    out = rng.choice([VEC_OUT, VEC_OUT, VEC_IN])
    return dict(mem=[], bytes=[(VEC_IN, struct.pack('<3I', *vec)), (VEC_OUT, rng.randbytes(12))],
                args=[VEC_IN, out], scratch=rng.randbytes(0x400), clobber=_clobber(rng), **gte_regs(rng))


# The retail routine executes `mfc2 $a2, $31` (80035D34) in the delay slot of `jal Min3`: tools/gte_model.py runs
# a COP2 instruction in a delay slot from a hook on its branch since 2026-11-27 (attach(), delay_slots).
VEC_GTE = dict(ref=[(0x80035CFC, 0x80035D68)], native=[(0x80035C9C, 0x80035CFC)])


# ==== Side_SetBaseMatrix 8002B63C =======================================================================================
def base_state(rng):
    mem = []
    actors = [FREE + 0x9000 + 0x1600 * i for i in range(4)]
    for side in range(2):
        mem.append((0x80060E30 + 8 * side, actors[2 * side], 4))
        mem.append((0x80060E34 + 8 * side, rng.choice([0, 0, actors[2 * side + 1]]), 4))
    byts = [(a + 0x14C0, rng.randbytes(0x28)) for a in actors]
    m = rng.choice([FREE + 0x6400, FREE + 0x6400, actors[0] + 0x14C4 + rng.choice([-8, 4, 16])])
    byts.append((FREE + 0x6400, rng.randbytes(0x20)))
    return dict(mem=mem, bytes=byts, args=[rng.choice([0, 1, 0, 1]), m], clobber=_clobber(rng))


# ==== Min3 80035C9C, Ratio_ScaleToShort 80035D68 ========================================================================
def min_state(rng):
    size = rng.choice([2, 40, 1 << 31])
    return dict(mem=[], args=[rng.randrange(-size, size) & 0xFFFFFFFF for _ in range(3)])


def ratio_state(rng):
    state = vec_state(rng)                      # the same numbers; only the first two are used
    return state


UNITS = [
    dict(name='Camera_InitMatch', entry=0x80013E50, source=ACTOR_SRC, ret=0, state=cam_state, stubs=CAM_STUBS),
    dict(name='Actor_StartEffect', entry=0x80019AE0, source=ACTOR_SRC, ret=0, state=effect_state, stubs=EFFECT_STUBS),
    dict(name='Actor_GetAnimStatus', entry=0x80027A80, source=ACTOR_SRC, ret=32, state=anim_state,
         stubs={'Anim_PeekEndFlags': (0x8002A938, (32,))}),
    dict(name='Clip_SeekFrame', entry=0x800126B8, source=ACTOR_SRC, ret=0, state=clip_state),
    dict(name='ModelNode_DrawIfInFront', entry=0x80029D84, source=ACTOR_SRC, ret=0, state=draw_state,
         stubs={'Model_DrawTreeEntry': (0x80029D4C, (32,))}),
    dict(name='RotMatrixZYX', entry=0x8001EEF8, source=ACTOR_SRC, ret=32, state=rot_state,
         gte=dict(ref=[(0x8001EEF8, 0x8001F038)])),
    dict(name='Side_SetBaseMatrix', entry=0x8002B63C, source=ACTOR_SRC, ret=0, state=base_state),
    dict(name='Vec_ScaleToShort', entry=0x80035CFC, source=ACTOR_SRC, ret=0, state=vec_state, gte=VEC_GTE),
]
UNITS += [
    dict(name='Min3', entry=0x80035C9C, source=ACTOR_SRC, ret=32, state=min_state),
    dict(name='Ratio_ScaleToShort', entry=0x80035D68, source=ACTOR_SRC, ret=0, state=ratio_state,
         gte=dict(ref=[(0x80035D68, 0x80035DC4)])),
]
