"""main_exe_diff units: the match camera (src/main_executable_retail/camera_paths.c, camera_motion.c, camera_events.c
and camera_director.c; shared declarations in camera_state.h).

One state fits all of them: two dancers with companions, a stage with its path table, the shared path list, a song with
rising beat times, and the camera's own block 8005E358..8005E568 filled with values of the size a match has. Callees in
the same source run as the C under test, callees in other sources and libgte run as retail bytes on both sides (COP2
through tools/gte_model.py); only the libc rand(), a BIOS call, is scripted.
"""
import struct

from battle_camera import (ACTOR, COMP, OTHER, OTHER_COMP, READABLE, STAGE, STAGE11_SIDE, STAGE_PTR, St, dancers,
                           put)

ARGS, PATH_TABLE, SHARED, SHARED_TABLE, PATH_DATA = 0x8015E000, 0x8015E800, 0x8015EA00, 0x8015EA10, 0x80160000
PATHS, PATH_SIZE = 8, 0x400
LIST, LIST_INDEX = 0x80164000, 0x80164800
OT, PRIMS = 0x80165000, 0x80165100
EYE, TARGET, OFFSET, ROLL, WINNER, SV, MAT_A, MAT_B = (ARGS + 0x20 * i for i in range(8))
KINDS = [0, 0, 3, 3, 5, 5, 7, 8, 11, 11, 1, 2, 4, 10]


class Ordered(St):
    """The harness writes mem before ytes; here a later write always wins."""
    def m(self, a, v, n):
        self.b(a, (v & ((1 << 8 * n) - 1)).to_bytes(n, 'little'))


def near(rng, lim=0x2000):
    return rng.randrange(-lim, lim)


def matrix(rng):
    return struct.pack('<9hh3i', *[rng.randrange(-4096, 4097) for _ in range(9)], 0, *[near(rng) for _ in range(3)])


def path(rng):
    keys = rng.randrange(2, 40)
    fmt = rng.randrange(4)
    lens = rng.choice([0, 0, rng.randrange(0x100, 0x400)])
    data = bytearray(struct.pack('<I', keys | lens << 16 | fmt << 30))
    data += struct.pack('<400h', *[near(rng, 0x1000) for _ in range(400)])
    return bytes(data)


def match(rng):
    """The whole state; returns it with the argument blocks filled."""
    st = Ordered(rng)
    dancers(rng, st, 0)
    for a in (ACTOR, COMP, OTHER, OTHER_COMP):
        st.m(a + 4, rng.choice([10, 14, *range(18)]), 1)
        for off in (0x810, 0x814, 0x818, 0x1528):
            st.m(a + off, near(rng), 4)
        st.m(a + 0x1538, rng.randrange(0x200, 0x900), 4)
        st.m(a + 0x80B, rng.randrange(23), 1)
    st.m(OTHER + 0x28, 0x80158000 + 0x2000, 4)
    st.m(OTHER_COMP + 0x28, 0x80158000 + 0x2000, 4)
    st.m(OTHER_COMP + 0x80A, rng.randrange(23), 1)
    # the stage
    kind = rng.choice(KINDS)
    stage = bytearray(rng.getrandbits(8 * 0xB0).to_bytes(0xB0, 'little'))
    put(stage, 0, 'B', kind)
    put(stage, 3, 'B', rng.choice([kind, 11, rng.randrange(13)]))
    put(stage, 4, 'h', rng.choice([0x100, 0x100, 0x80, 0x180]))
    stage[0x34:0x54] = matrix(rng)
    put(stage, 0xA4, 'I', PATH_TABLE)
    st.b(STAGE, stage)
    st.m(STAGE_PTR, STAGE, 4)
    for k in range(PATHS):
        st.b(PATH_DATA + PATH_SIZE * k, path(rng))
    some_path = lambda: PATH_DATA + PATH_SIZE * rng.randrange(PATHS)        # noqa: E731
    st.b(PATH_TABLE, struct.pack('<64I', *[some_path() for _ in range(64)]))
    st.b(SHARED_TABLE, struct.pack('<64I', *[some_path() for _ in range(64)]))
    st.b(SHARED, struct.pack('<II', 64, SHARED_TABLE))
    st.m(0x8005E668, SHARED, 4)
    # the camera's block
    st.b(0x8005E358, b''.join(struct.pack('<i', near(rng)) for _ in range(0x84)))
    for a in (0x8005E398, 0x8005E448, 0x8005E4C8):                          # blend, track and shake timers
        st.m(a, rng.choice([0, 1, 2, 3, rng.randrange(1, 120)]), 4)
    st.m(0x8005E39C, rng.randrange(1, 121), 4)
    st.m(0x8005E3A0, rng.choice([0, 1, 14]), 1)
    st.m(0x8005E3A1, rng.choice([2, 6, 7]), 1)
    st.m(0x8005E3A2, rng.choice([0, 7, 14]), 1)
    st.m(0x8005E3A3, rng.choice([-1, 0, 1, 2]), 1)
    st.m(0x8005E3A4, rng.choice([0, 28, 29, 30, 31]), 2)
    st.m(0x8005E3A6, rng.randrange(2), 1)
    st.m(0x8005E3B0, rng.choice([0, 1, 8, 30, 60]), 2)
    script = rng.randrange(3)
    script_ptr = EXE_WORDS[script]
    st.m(0x8005E3A8, script_ptr, 4)
    steps = 0
    while SCRIPT_WHO[script][steps] != -1:
        steps += 1
    st.m(0x8005E3AC, rng.choice([steps, rng.randrange(steps + 1)]), 1)
    who = rng.randrange(2)
    st.b(0x8005E3B4, bytes([who, who ^ 1, rng.randrange(2), rng.randrange(2)]))
    st.m(0x8005E3B8, rng.choice([-1, 0, 2, 3, 12]), 1)
    st.m(0x8005E3B9, rng.choice([-1, 4, 5, 7, 16]), 1)
    st.m(0x8005E3BC, rng.randrange(0, 20), 2)
    st.m(0x8004F648, rng.randrange(1, 6), 2)
    st.m(0x8004F64A, rng.randrange(0x1000), 2)
    st.m(0x8004F53C, rng.randrange(2), 1)
    st.m(0x8005E3C0, rng.randrange(-0x1000, 0x1001), 4)
    beat = rng.choice([1, 8, 9, 17, 25, 28, 29, 30, 31, 32, 33, rng.randrange(1, 150)])
    st.m(0x8005E3E8, rng.choice([0, 0, 1, 1, -1]), 1)                       # the stage event's shot
    st.m(0x8005E3E9, rng.randrange(2), 1)
    st.m(0x8005E3EA, rng.choice([0, 0, 1]), 2)
    st.m(0x8005E3EC, rng.choice([beat, beat - 1, beat + 1, beat + 9]), 4)
    st.m(0x8005E414, some_path(), 4)
    st.m(0x8005E418, rng.randrange(2), 1)
    st.m(0x8005E41C, rng.randrange(4), 4)
    st.m(0x8005E424, rng.randrange(0, 40), 2)
    st.m(0x8005E426, rng.randrange(4), 1)
    st.m(0x8005E427, rng.choice([0, 1, -1]), 1)
    st.m(0x8005E428, rng.choice([0, 0x1000, rng.randrange(0x28000)]), 4)
    st.m(0x8005E42C, rng.choice([0x400, 0x1000, -0x400, rng.randrange(1, 0x3000)]), 4)
    st.m(0x8005E444, rng.choice([0, 0x7E, 0xFE, 0x17E, rng.randrange(0x200)]), 4)
    st.m(0x8005E44D, rng.choice([1, 11]), 1)
    st.m(0x8005E458, 0, 2)
    st.m(0x8005E45A, rng.randrange(0, 4), 2)
    st.m(0x8005E45C, rng.randrange(0, 4), 2)
    st.m(0x8005E45E, rng.randrange(0, 0x120), 2)
    st.m(0x8005E460, rng.randrange(1, 64), 2)
    st.m(0x8005E462, rng.randrange(1, 3), 2)
    deck = [0, 1, 2, 3]
    for a, n in ((0x8005E468, 4), (0x8005E478, 4), (0x8005E488, 3)):
        st.b(a, struct.pack(f'<{n}i', *rng.sample(deck, n)))
    size = rng.choice([3, 4])
    st.m(0x8005E494, size, 4)
    st.m(0x8005E498, rng.choice([0x8005E468, 0x8005E478, 0x8005E488]), 4)
    st.m(0x8004F64C, rng.randrange(size + 1), 4)
    st.m(0x8004F41A, rng.randrange(2), 1)
    st.m(0x8005E49C, rng.choice([0x100, 0x100, 0x80, 0x180]), 2)
    st.m(0x8005E4A0, some_path(), 4)
    st.m(0x8005E4B8, rng.choice([1, 1, 2, 3]), 4)
    st.m(0x8005E4CC, rng.choice([0, 1, 2, 3]), 4)
    st.b(0x8005E500, matrix(rng))
    st.m(0x8005E520, rng.choice([0, 1, 2, 4]), 4)
    st.m(0x8005E524, rng.randrange(2), 1)
    st.m(0x8005E525, rng.choice([0, 1, 2]), 1)
    st.m(0x8005E528, rng.choice([0, near(rng, 0x200)]), 4)
    # the match
    st.m(0x8006EE8C, rng.choice([1, 2, 2, 3, 4]), 4)
    st.m(0x8006EE84, rng.randrange(0x100, 0x400), 4)
    st.m(0x8006EE78, rng.randrange(0x10000), 4)
    st.m(0x8005E6A4, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8]), 2)
    st.m(0x8005F7C0, beat, 2)
    ticks, times = 0, []
    for _ in range(0x1B0):
        times.append(ticks)
        ticks += rng.randrange(20, 40)
    st.b(0x8005F7E0, struct.pack('<432H', *times))
    st.m(0x8005FB40, rng.choice([1, 1, 1, 0]), 1)
    st.m(0x8005FB46, rng.choice([0, 1, 2, -1, near(rng, 128)]), 1)
    st.m(0x8005FB48, rng.choice([0, 1, 7, 8, 9, 16, 17, 20, 32]), 2)
    st.m(0x8005FB4A, rng.choice([0, 1, 2, 1, 2, 3, 4]), 1)
    st.m(0x8005FB5C, rng.choice([0, 1, 2]), 1)
    st.m(0x8005FB72, rng.choice([0, 0, 1]), 1)
    st.m(0x8005FB89, rng.choice([1, 2, 1, 2, 0, 3]), 1)
    st.m(0x8005FBA0, rng.randrange(1, 4), 1)
    st.m(0x8005FBA1, rng.randrange(0, 20), 1)
    st.m(0x8005FBA8, rng.choice([0, 1, 2, 3, 4, 5]), 1)
    st.m(0x8005FBAA, rng.randrange(1, 17) << 8 | rng.randrange(256), 2)
    st.m(0x8005FBB0, rng.choice([0, 1, 2, 3]), 1)
    st.m(0x8005FBB8, rng.choice([0, 1, -1]), 1)
    st.m(0x8005FBCC, rng.choice([0, 0, 8, 16]), 2)
    st.b(0x8005FBE0, struct.pack('<4h', near(rng), near(rng), near(rng), rng.choice([0, 1])))
    for a in (0x8005FBE8, 0x8005FBEC):
        st.m(a, rng.choice([0, 100, rng.randrange(100000)]), 4)
    st.m(0x8005FBF6, rng.randrange(3), 1)
    st.m(0x8005FC09, rng.choice([0, 1, 2]), 1)
    st.m(0x8005FC0D, rng.choice([0, 1, 2, 3]), 1)
    st.m(0x8005FC14, rng.choice([0, 1]), 1)
    st.m(0x8005FC15, rng.choice([0, 1]), 1)
    st.m(STAGE11_SIDE, rng.choice([0, 1, 0xFF]), 1)
    st.b(0x801EA090, bytes([rng.randrange(4) for _ in range(4)]))           # stage 11 slots, opening shot
    st.b(0x801E71A0, bytes([rng.randrange(2), rng.randrange(2)]))           # stage 0 flags
    st.m(0x8006EE88, OT, 4)
    st.m(0x80052E10, PRIMS, 4)
    st.m(OT, 0x00FFFFFF, 4)
    # the argument blocks
    for a in (EYE, TARGET, OFFSET):
        st.b(a, struct.pack('<4i', near(rng), near(rng), near(rng), rng.choice([0, 0x7E, 0xFE, 0x17E])))
    st.m(ROLL, near(rng), 4)
    st.m(WINNER, rng.choice([0, 1]), 4)
    st.b(SV, struct.pack('<4h', *[near(rng) for _ in range(4)]))
    st.b(MAT_A, matrix(rng))
    st.b(MAT_B, matrix(rng))
    st.rets['rand'] = [rng.randrange(0x8000) for _ in range(40)]
    return st


def fever2_scripts():
    from main_exe_diff import executable
    exe = executable()
    word = lambda a, f: struct.unpack_from(f, exe, a - 0x80010000)          # noqa: E731
    ptrs = word(0x8004F59C, '<3I')
    return ptrs, [[word(p + 4 * k, '<h')[0] for k in range(40)] for p in ptrs]


EXE_WORDS, SCRIPT_WHO = fever2_scripts()
STUBS = {'rand': (0x8004B5DC, ())}
GTE = dict(ref=[], native=[(0x8001EEF8, 0x8001F0C8), (0x80045000, 0x80048000)], compare_gte=False)


def unit(source, name, entry, args=lambda rng: [], ret=0, tweak=None, stubs=STUBS):
    def state(rng):
        st = match(rng)
        if tweak:
            tweak(rng, st)
        return st.done(args(rng))
    return dict(name=name, entry=entry, source=READABLE / source, ret=ret, state=state, stubs=stubs, gte=GTE)


def any_path(rng):
    return PATH_DATA + PATH_SIZE * rng.randrange(PATHS)


def any_actor(rng):
    return rng.choice([ACTOR, OTHER])


def speed(rng):
    return rng.choice([-0x400, -0x1000, 30, 60, 240, 480])


def block_list(rng, st):
    """{u32 size; data}... ended by size 0"""
    out = b''
    for _ in range(rng.randrange(0, 12)):
        n = 4 * rng.randrange(1, 8)
        out += struct.pack('<I', n) + rng.getrandbits(8 * n).to_bytes(n, 'little')
    st.b(LIST, out + bytes(4))


def first_fever_frame(rng, st):
    """Half of the states start a Fever; the other dancers' ids and the winner agree."""
    if rng.random() < 0.3:
        st.m(WINNER, -1, 4)


P, M, E, D = 'camera_paths.c', 'camera_motion.c', 'camera_events.c', 'camera_director.c'
UNITS = [
    unit(P, 'Records_IndexPointers', 0x800140EC, lambda r: [LIST, LIST_INDEX], 32, block_list),
    unit(P, 'CameraPath_ReadKey', 0x80014124,
         lambda r: [any_path(r), r.randrange(0, 30), EYE, TARGET, ROLL, r.randrange(2)]),
    unit(P, 'Camera_PlayPathUnscaled', 0x80014300, lambda r: [any_path(r), speed(r), OFFSET]),
    unit(P, 'Camera_PlaySlot', 0x80014328,
         lambda r: [r.randrange(27) | r.choice([0, 0x100]), speed(r), r.choice([OFFSET, OFFSET, 0])]),
    unit(P, 'Camera_PlayPath', 0x8001467C,
         lambda r: [r.choice([0, 0, any_path(r)]), speed(r), r.choice([OFFSET, OFFSET, 0])]),
    unit(P, 'Camera_PlayPathWindow', 0x800166EC,
         lambda r: [any_path(r), 16, r.randrange(60, 480), r.randrange(0, 9), r.choice([4, 8]), OFFSET]),
    unit(P, 'CameraOffset_SetDefaultFlags', 0x80016808, lambda r: [OFFSET]),
    unit(P, 'CameraPath_SampleKey', 0x8001789C, lambda r: [any_path(r), r.randrange(0, 30), r.randrange(2)]),
    unit(P, 'Camera_ScaleEyeTarget', 0x800178F0, lambda r: [r.choice([0x100, 0x80, 0x155, near(r)])]),

    unit(M, 'Actor_GetWorldCenter', 0x80013FC4, lambda r: [any_actor(r), OFFSET]),
    unit(M, 'Actor_GetCameraTarget', 0x80014068, lambda r: [any_actor(r), OFFSET]),
    unit(M, 'Camera_StartTrack', 0x8001452C, lambda r: [r.randrange(1, 4), 0, r.choice([-1, 0, 1])]),
    unit(M, 'Camera_BlendTo', 0x80014564, lambda r: [r.randrange(1, 90), EYE, TARGET]),
    unit(M, 'Camera_Reset', 0x80014584),
    unit(M, 'Camera_HoldUpdate', 0x80014628),
    unit(M, 'Camera_Track', 0x80014A6C, lambda r: [r.choice([0, 0, 0, 1, 2, 3])]),
    unit(M, 'Camera_Blend', 0x80014F54, lambda r: [r.choice([0, 0, r.randrange(1, 90)]), EYE, TARGET]),
    unit(M, 'Camera_ApplyShake', 0x8001510C),
    unit(M, 'Camera_RandomOrbitCut', 0x800160D4, lambda r: [r.choice([0, 1])]),
    unit(M, 'Camera_UpdateGoalDistance', 0x800162A8),
    unit(M, 'Camera_EaseToGoal', 0x80016328),
    unit(M, 'Camera_UpdateRailGoal', 0x80016830,
         lambda r: [r.choice([0, near(r, 0x4000), near(r, 0x400), near(r, 40)]), r.randrange(2)]),
    unit(M, 'Camera_DancersMidpoint', 0x800177FC, lambda r: [OFFSET]),
    unit(M, 'Camera_LookAt', 0x80017998, lambda r: [TARGET]),
    unit(M, 'Camera_InitRailDeck', 0x80017F18),
    unit(M, 'Camera_NextRailSlot', 0x8001801C, ret=32),
    unit(M, 'FUN_80018060', 0x80018060),
    unit(M, 'Random', 0x80018068, ret=32),

    unit(E, 'Camera_ConcatTargetInverse', 0x80017DE8, lambda r: [MAT_A]),
    unit(E, 'Stage_GetRigInverse', 0x80017E8C, lambda r: [MAT_B]),
    unit(E, 'Stage_ToRigLocal', 0x80017EB8, lambda r: [MAT_A, EYE, r.choice([EYE, TARGET])]),
    unit(E, 'Camera_ClearStageEvent', 0x80018088),
    unit(E, 'Camera_StartStageEventShot', 0x800180E4, lambda r: [OFFSET]),
    unit(E, 'Camera_ApplyEventLookTarget', 0x8001834C),
    unit(E, 'Camera_SetEventLookGoal', 0x8001838C),
    unit(E, 'Camera_UpdateStageEvent', 0x800183E8),
    unit(E, 'Camera_EndStageEvent', 0x80018434),
    unit(E, 'ScreenFade_Reset', 0x80018560),
    unit(E, 'ScreenFlash_Start', 0x80018584),
    unit(E, 'ScreenFade_Update', 0x800185AC),
    unit(E, 'ScreenFade_Draw', 0x80018680, lambda r: [r.choice([0, 128, 255, r.randrange(256)])]),

    unit(D, 'Camera_FeverShots', 0x800156E8, lambda r: [WINNER, OFFSET]),
    unit(D, 'Camera_FeverMode2Shots', 0x80015BC0, lambda r: [WINNER, OFFSET], tweak=first_fever_frame),
    unit(D, 'Camera_StartDance', 0x80016BA8),
    unit(D, 'Camera_StartSectionShot', 0x80016E0C, lambda r: [OFFSET]),
    unit(D, 'Camera_FeverFinaleCuts', 0x800176C0, lambda r: [r.randrange(2), 0x8005E3A4]),
]