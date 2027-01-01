"""main_exe_diff units: a dancer's clip and pose (src/main_executable_retail/clip_step.c and dancer_pose.c).

Actor_RebaseRootOnClipChange 8002A7DC, Anim_PeekEndFlags 8002A938, Anim_StepClip 8002ABA8 (clip_step.c);
Actor_InitControl 8002B40C, Actor_SamplePose 8002B6A4, Actor_SamplePoseOnScratchpad 8002BADC (dancer_pose.c).

State: an actor and a controller of random bytes, then the fields the routines test get useful values: eight clips with
short key tables and up to six events each (types 1, 2, 3 and 16; any other type ends in SystemError, which never
returns), lengths of at least 1 (retail traps on a zero divisor), frames near the events and near the clip's end.
The pose cache's labels match the wanted clip and frame about half the time.

Stubs: the GTE and clip decoding routines write a stand-in result that depends on their inputs, Anim_FitStep sets a new
rate and span, everything else is recorded with its arguments. Actor_SamplePoseOnScratchpad runs with the pose routine
as a stub that logs the stack pointer it gets.
"""
import struct
from pathlib import Path

from unicorn.mips_const import UC_MIPS_REG_SP

ROOT = Path(__file__).resolve().parents[2]
STEP = ROOT / 'src/main_executable_retail/clip_step.c'
POSE = ROOT / 'src/main_executable_retail/dancer_pose.c'
ACTOR, CTRL, NODES, START, STAGE = 0x80150000, 0x80152000, 0x80153000, 0x80154000, 0x80154100
LENGTHS, DESC_TABLE, DATA_TABLE, DESCS, DATA, LOG = 0x80155000, 0x80155100, 0x80155200, 0x80156000, 0x80158000, 0x8016F000
CLIPS = 8


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _word(uc, a):
    return struct.unpack('<I', _rd(uc, a, 4))[0]


def _fifth(uc):
    return _word(uc, uc.reg_read(UC_MIPS_REG_SP) + 16)


def _mix(seed, n):
    return bytes((seed * 31 + i * 7 + (seed >> (i % 24))) & 0xFF for i in range(n))


# ---- stub models -------------------------------------------------------------------------------------------------
def root_offset(uc, regs):
    _wr(uc, regs[3], _mix(regs[1] * 77 + regs[2] + _fifth(uc) * 5, 12))
    return 0


def fit_step(uc, regs):
    seed = _word(uc, regs[0] + 0x10) ^ _word(uc, regs[0] + 0x1C)
    _wr(uc, regs[0] + 0x14, struct.pack('<Ii', (seed * 1103515245 + 12345) & 0x1FFFFFFF, [-1, 1, 2, 5][seed >> 9 & 3]))
    return 0


def seek_frame(uc, regs):
    _wr(uc, regs[0], struct.pack('<III', regs[1], regs[2], regs[3]))
    return 0


def sample_matrices(uc, regs):
    _wr(uc, regs[1], _mix(sum(struct.unpack('<III', _rd(uc, regs[0], 12))) & 0xFFFFFF, 30 * 32))
    return 0


def blend_matrix(uc, regs):
    a, b = _rd(uc, regs[0], 30 * 32), _rd(uc, regs[1], 30 * 32)
    _wr(uc, regs[2], bytes((x + 3 * y + regs[3]) & 0xFF for x, y in zip(a, b)))
    return 0


def load_average(uc, regs):
    a, b = _rd(uc, regs[0], 12), _rd(uc, regs[1], 12)
    _wr(uc, _fifth(uc), bytes((x * 5 + y + regs[2] + regs[3]) & 0xFF for x, y in zip(a, b)))
    return 0


def log_stack(uc, regs):
    _wr(uc, LOG, struct.pack('<I', uc.reg_read(UC_MIPS_REG_SP)))
    return 0


# ---- states ------------------------------------------------------------------------------------------------------
def _bytes(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def _clips(rng):
    """(memory blocks, lengths, event frames per clip) of the three clip tables."""
    data, lengths, events = [], [], []
    for k in range(CLIPS):
        n = rng.randrange(1, 12)
        length = rng.choice([1, 2, rng.randrange(1, 30), rng.randrange(1, 200)])
        desc = struct.pack('<HHBB', rng.choice([0, 0, rng.randrange(40)]), n, rng.choice([0, 0, 1]), rng.choice([0, 1, 7]))
        desc += bytes(_bytes(rng, 2 * (n - 1)))
        frames = []
        for _ in range(rng.randrange(7)):
            frame = rng.randrange(length + 2)
            frames.append(frame)
            value = rng.choice([0x1400, 0x1401, 0x1800, 0x1801, 0x1402, 0x13FF, 0xFFFF, rng.randrange(0x10000)])
            desc += struct.pack('<HHH', rng.choice([1, 2, 2, 3, 16]), frame, value)
        data.append((DESCS + 0x100 * k, desc + b'\0\0'))
        block = _bytes(rng, 16)
        block[6] = rng.choice([0, 1, 2, 3, 4, 8])
        data.append((DATA + 0x100 * k, block))
        lengths.append(length)
        events.append(frames)
    data.append((LENGTHS, struct.pack(f'<{CLIPS}H', *lengths)))
    data.append((DESC_TABLE, struct.pack(f'<{CLIPS}I', *(DESCS + 0x100 * k for k in range(CLIPS)))))
    data.append((DATA_TABLE, struct.pack(f'<{CLIPS}I', *(DATA + 0x100 * k for k in range(CLIPS)))))
    return data, lengths, events


def _actor(rng, lengths, events):
    a = _bytes(rng, 0x15C0)
    put = lambda off, fmt, *v: struct.pack_into('<' + fmt, a, off, *v)
    clip = rng.randrange(CLIPS)
    for off in (0, 1, 2):
        put(off, 'B', rng.choice([1, 1, 1, 1, 1, 0]))
    put(3, 'B', rng.choice([0, 1, 1, 1]))
    put(4, 'B', rng.choice([0, 1, 3, 4, 9, 10, 14, 16, rng.randrange(20), 0xFF if rng.random() < 0.2 else 2]))
    put(5, 'B', rng.choice([0, 1, 0, 1, 2, 3]))
    put(6, 'B', rng.choice([0, 1, 2]))
    put(0x28, 'I', NODES)
    put(0x824, 'III', DATA_TABLE, LENGTHS, DESC_TABLE)
    put(0x1546, 'H', rng.choice([0, 0x800, 0xFFF, 0x1000, 0x1000]))
    near = rng.choice(events[clip] + [lengths[clip]])
    put(0x154C, 'I', clip)
    put(0x1554, 'I', max(0, near - rng.choice([0, 1, 1, 2, rng.randrange(20)])))
    return a, clip


def _ctrl(rng, actor=ACTOR):
    c = _bytes(rng, 0x4C)
    struct.pack_into('<IHHH', c, 0, actor, rng.randrange(0x1001), rng.choice([0x400, 0x200]), rng.choice([0x100, 0x40]))
    c[0xC], c[0xD] = rng.choice([0, 1, 1]), rng.choice([0, 0, 1])
    struct.pack_into('<IIi', c, 0x10, rng.getrandbits(28), rng.choice([0x8000000, 0x10000000, rng.getrandbits(29), rng.getrandbits(30)]),
                     rng.choice([-1, -1, 1, 2, 3, rng.randrange(1, 90)]))
    struct.pack_into('<i', c, 0x20, rng.randrange(-5, 400))
    return c


def _clobber(rng):
    return [rng.getrandbits(32) for _ in range(12)]


def rebase_state(rng):
    data, lengths, events = _clips(rng)
    a, _ = _actor(rng, lengths, events)
    return dict(mem=[], bytes=data + [(ACTOR, a)], args=[ACTOR], clobber=_clobber(rng))


def peek_state(rng):
    data, lengths, events = _clips(rng)
    a, _ = _actor(rng, lengths, events)
    c = _ctrl(rng, rng.choice([ACTOR] * 9 + [0]))
    return dict(mem=[(0x8006EE8C, rng.randrange(5), 4)], bytes=data + [(ACTOR, a), (CTRL, c)], args=[CTRL])


def step_state(rng):
    data, lengths, events = _clips(rng)
    a, _ = _actor(rng, lengths, events)
    c = _ctrl(rng, rng.choice([ACTOR] * 15 + [0]))
    mem = [(0x8006EE8C, rng.choice([0, 1, 1, 2, 2, 3, 4]), 4), (0x8005E6A4, rng.randrange(1, 6), 2),
           (0x80080676, rng.getrandbits(16), 2)]
    args = [CTRL, rng.choice([0, 0, 0, 1, 1, 2, 3, 4, 5]), rng.randrange(CLIPS),
            rng.choice([0x1000, 0x1000, rng.randrange(0x1400), 0]),
            rng.choice([0, 1, rng.randrange(1, 600), 0xF8000000, rng.getrandbits(32)])]
    return dict(mem=mem, bytes=data + [(ACTOR, a), (CTRL, c)], args=args, clobber=_clobber(rng))


def init_state(rng):
    a = _bytes(rng, 0x15C0)
    a[4] = rng.choice([0xFF, 0, 3, rng.randrange(18), rng.randrange(18), rng.randrange(18)])
    struct.pack_into('<I', a, 0x28, NODES)
    nodes = _bytes(rng, 0xB0)
    struct.pack_into('<3i', nodes, 0x18, *(rng.randrange(-0x3000, 0x3000) for _ in range(3)))
    data = [(ACTOR, a), (CTRL, _bytes(rng, 0x4C)), (NODES, nodes), (START, _bytes(rng, 16)), (STAGE, bytes([rng.randrange(13)]))]
    args = [CTRL, rng.choice([ACTOR] * 9 + [0]), START, rng.choice([0x1000, rng.randrange(0x3000), rng.randrange(0x10000)])]
    return dict(mem=[(0x8008A2C8, STAGE, 4)], bytes=data, args=args, clobber=_clobber(rng))


def pose_state(rng):
    data, lengths, events = _clips(rng)
    a, clip = _actor(rng, lengths, events)
    put = lambda off, fmt, *v: struct.pack_into('<' + fmt, a, off, *v)
    frame = rng.randrange(lengths[clip])
    following = rng.choice([frame, min(frame + 1, lengths[clip] - 1), frame + 1, rng.randrange(lengths[clip])])
    next_clip = rng.choice([clip, clip, clip, rng.randrange(CLIPS)])
    put(0x1548, 'H', rng.choice([0, 0x800, 0xFFF, rng.randrange(0x1000)]))
    put(0x1550, 'III', next_clip, frame, following)
    for slot in range(2):
        put(0x1494 + 4 * slot, 'I', DATA + 0x100 * rng.choice([clip, next_clip, rng.randrange(CLIPS)]))
        put(0x149C + 4 * slot, 'I', rng.choice([frame, following, frame & ~1, frame & ~3, (frame & ~3) + 4, rng.randrange(40)]))
    return dict(mem=[], bytes=data + [(ACTOR, a)], args=[ACTOR], clobber=_clobber(rng))


STEP_STUBS = {
    'Clip_RootOffset': (0x800128CC, (32, 32, 32, 32, 32), root_offset),
    'Anim_FitStep': (0x8002AA5C, (32,), fit_step),
    'Actor_ClampRootTravel': (0x8002A858, (32, 32, 32, 32)),
    'Actor_PoseAndDraw': (0x8002BEB4, (32,)),
    'Actor_SendEvent': (0x80030600, (32, 32)),
    'Actor_SendClipEvent': (0x800306B4, (32, 32, 32)),
    'Sfx_Play': (0x8002D230, (32, 32, 32, 32)),
    'Sfx_PlayInSlot': (0x8002D050, (32, 32, 32, 32, 32)),
    'SystemError': (0x8004B64C, (32, 32)),
}
POSE_STUBS = {
    'Clip_SeekFrame': (0x800126B8, (32, 32, 32, 32), seek_frame),
    'Pose_SampleMatrices': (0x800129DC, (32, 32, 32), sample_matrices),
    'Pose_BlendMatrix': (0x80012140, (32, 32, 32, 32, 32), blend_matrix),
    'LoadAverage12': (0x800479DC, (32, 32, 32, 32, 32), load_average),
}

UNITS = [
    dict(name='Actor_RebaseRootOnClipChange', entry=0x8002A7DC, source=STEP, ret=0, state=rebase_state, stubs=STEP_STUBS),
    dict(name='Anim_PeekEndFlags', entry=0x8002A938, source=STEP, ret=32, state=peek_state),
    dict(name='Anim_StepClip', entry=0x8002ABA8, source=STEP, ret=0, state=step_state, stubs=STEP_STUBS),
    dict(name='Actor_InitControl', entry=0x8002B40C, source=POSE, ret=0, state=init_state),
    dict(name='Actor_SamplePose', entry=0x8002B6A4, source=POSE, ret=0, state=pose_state, stubs=POSE_STUBS),
    dict(name='Actor_SamplePoseOnScratchpad', entry=0x8002BADC, source=POSE, ret=0, state=pose_state, cflags=('-fno-inline',),
         stubs={'Actor_SamplePose': (0x8002B6A4, (32,), log_stack)}),
]
