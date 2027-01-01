"""main_exe_diff units: the frame bookkeeping and the match camera director (src/main_executable_retail/frame_core.c).

Hardware is never run: the library calls are stubs or models that record what they are given.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
SOUND, XA, FRAME = RD / 'sound_core.c', RD / 'xa_control.c', RD / 'frame_core.c'
FREE = 0x80150000            # fabricated records: 0x80150000..0x8016BFFF


def _r(rng, n):
    return rng.getrandbits(8 * n)


def _clobber(rng):
    return [rng.getrandbits(32) for _ in range(12)]


# ==== frame (frame_core.c) =============================================================================================
FRAME_STUBS = {
    'SetGeomScreen': (0x8004609C, (32,)),
    'SetGeomOffset': (0x8004607C, (32, 32)),
    'ClearOTagR': (0x80048474, (32, 32)),
    'SetDispMask': (0x80047EF0, (32,)),
    'DrawSync': (0x80047F88, (32,)),
    'PrimBuffer_Reset': (0x8002D650, ()),
}
OT_A, OT_B = 0x80062E48, 0x80068E48


def _frame_common(rng, mem):
    mem.append((0x8006EE84, rng.choice([0x180, 0x100, 1, 0, -1 & 0xFFFFFFFF, rng.getrandbits(32)]), 4))
    mem.append((0x8005E7C8, rng.choice([0, 1, 0, 1, 2, 3]), 4))
    mem.append((0x8006EE68, rng.choice([OT_A, OT_B, rng.getrandbits(32)]), 4))
    mem.append((0x8006EE6C, rng.choice([OT_B, OT_A, rng.getrandbits(32)]), 4))
    for a in (0x8006EE48, 0x8005E7D0, 0x8005E698):          # top tables (32 bytes), draw heads (2 x 2 words)
        mem.append((a, _r(rng, 32), 32))
    mem.append((0x8006EE70, rng.choice([0, 1, 2, 3, 4, 5, 0xFFFFFFFF, 0xFFFFFFFE, rng.getrandbits(32)]), 4))
    for a in (0x8006EE74, 0x8006EE78, 0x8006EE80, 0x8006EE88, 0x8006EE8C, 0x8006EE90):
        mem.append((a, rng.choice([0, 0xFFFFFFFF, rng.randrange(8), rng.getrandbits(32)]), 4))
    mem.append((0x8006EE7C, _r(rng, 1), 1))
    mem.append((0x8005E6BC, rng.choice([1, 2, 3, 0, rng.getrandbits(32)]), 4))
    mem.append((0x8005E7B4, rng.choice([11, 15, 19, 23, 25, 0, 1, 2, 12, 24, rng.randrange(40), rng.getrandbits(32)]), 4))
    mem.append((0x8005E7C4, rng.choice([0, 0, 1, rng.randrange(256)]), 1))


def _frame_state(rng):
    mem = []
    _frame_common(rng, mem)
    return dict(mem=mem, args=[], clobber=_clobber(rng), rets={n: [rng.getrandbits(32)] for n in FRAME_STUBS})


# Exe_FrameUpdateA ----------------------------------------------------------------------------------------------------
CAM_STUBS = dict(FRAME_STUBS, **{
    'Stage_RunUpdate': (0x8002F1A8, ()),
    'Camera_IntroStart': (0x80016BA8, ()),
    'Random': (0x80018068, ()),
    'Camera_StartStageEventShot': (0x800180E4, (32,)),
    'Camera_UpdateStageEvent': (0x800183E8, ()),
    'Camera_StartSectionShot': (0x80016E0C, (32,)),
    'Camera_StartResultShot': (0x8001525C, (32, 32)),
    'Camera_FeverShots': (0x800156E8, (32, 32)),
    'Camera_FeverMode2Shots': (0x80015BC0, (32, 32)),
    'Camera_PlayPath': (0x8001467C, (32, 32, 32)),
    'Camera_HoldUpdate': (0x80014628, ()),
    'Camera_Track': (0x80014A6C, (32, 32)),
    'Camera_Blend': (0x80014F54, (32, 32, 32)),
    'ScreenFade_Update': (0x800185AC, ()),
    'Camera_ApplyShake': (0x8001510C, ()),
    'Camera_BuildView': (0x80017A50, ()),
})
STAGE_OBJ, CURSOR = FREE, FREE + 0x100
SOLO_STAGES = 0x8004F2EC


def _cam_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    beat = rng.choice([0, 3, 10, 50, 100, 200, rng.randrange(-5, 400)])
    total = rng.choice([beat + 1, beat + 3, beat + 4, beat + 6, beat + 9, beat + 10, beat + 20, beat - 2,
                        rng.randrange(-5, 400)])
    add(0x8005E4CC, rng.choice([0, 0, 1, 1, 2, 2, 3, rng.getrandbits(32)]), 4)
    add(0x8005FBCC, rng.choice([beat - 1, beat, beat + 1, 8, rng.randrange(-5, 400)]), 2)    # intro beats
    add(0x8005FBDA, rng.choice([beat - 1, beat, beat + 1, rng.randrange(-5, 400)]), 2)      # beat ahead
    add(0x8005E520, rng.choice([0, 0, 1, 2, 3, 4, 5, rng.getrandbits(32)]), 4)
    for a in (0x8005E338, 0x8005E348, 0x8005E4A8, 0x8005E4F0, 0x8005E538, 0x8005E550):
        add(a, _r(rng, 16), 16)
    add(0x8005E6A4, rng.choice([0, 1, 2, 3, 4, 5, 6, 0, 0, 1, 2, rng.randrange(0x10000)]), 2)
    turn = rng.choice([0, 1, 2, 3, 0, 3, rng.randrange(256)])
    add(0x8005FB4A, turn, 1)
    add(0x8005E525, rng.choice([0, 0, 0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8005E44E, _r(rng, 1), 1)
    add(0x8005FC44, rng.choice([0, 0, 1, rng.randrange(256)]), 1)
    add(0x8005FC76, rng.choice([0, 0, 1, rng.randrange(256)]), 1)
    kind = rng.choice([0, 1, 2, 3, 5, 11, 11, 5, 7, rng.randrange(40)])
    add(0x8008A2C8, STAGE_OBJ, 4)
    add(STAGE_OBJ, kind, 1)
    add(0x801EA08C, rng.choice([0, 0, 1, -1, rng.randrange(256)]), 1)
    add(0x8005E424, rng.choice([0, 0, 0, 1, beat, rng.randrange(0x10000)]), 2)
    add(0x8005E41C, rng.choice([turn, turn, 0, 1, 2, 3, rng.getrandbits(32)]), 4)
    add(0x8005FC02, rng.choice([0, 0, 1]), 1)
    add(0x8005FB40, rng.choice([0, 1, 1, rng.randrange(256)]), 1)
    left = rng.choice([5, 5, 4, 3, 0, 1, 8, rng.randrange(-3, 20), rng.randrange(0x10000)])
    add(0x8005FB48, left, 2)
    add(0x8005FC0D, rng.choice([0, 0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8005FCA2, total, 2)
    add(0x8005F7C0, beat, 2)
    add(0x8005FBAC, CURSOR, 4)
    c0 = rng.choice([5 - left, 2, 0, 0x8000 | rng.randrange(0x8000), rng.randrange(0x10000)])
    add(CURSOR, (c0 & 0xFF) | (rng.choice([0, 0, rng.randrange(0x80)]) << 8), 2)
    add(CURSOR + 2, rng.choice([0x100, 0x200, 0x105, 0x203, 0x300, 0x8100, 0x8200, 0, rng.randrange(0x10000)]), 2)
    variant = rng.choice([0, 1, 2, rng.randrange(256)])
    add(0x8005E426, variant, 1)
    add(SOLO_STAGES + variant + 3 * kind, rng.choice([0, 1, 1, rng.randrange(256)]), 1)
    add(0x8005E458, _r(rng, 2), 2)
    add(0x8005E45A, rng.choice([0, 0, 1, beat, rng.randrange(0x10000)]), 2)
    add(0x8005FBCA, rng.choice([0, 0, 0, 1]), 1)
    add(0x8005FC81, rng.choice([0, 0, 0, 1]), 1)
    add(0x8005FB64, rng.choice([0, 1, 1]), 1)
    add(0x8005E3E8, rng.choice([0, 0, 1, -1]), 1)
    add(0x8005E420, rng.choice([left, left + 1, left - 1, 0, 0xFFFFFFFF, rng.getrandbits(32)]), 4)
    add(0x8005E419, rng.choice([0, 0, 1]), 1)
    add(0x8005E418, _r(rng, 1), 1)
    add(0x8005FBB0, rng.choice([0, 1, 1, 2, rng.randrange(256)]), 1)
    add(0x8005E4BC, _r(rng, 4), 4)
    add(0x8005E4C8, rng.choice([0, 1, 5, -1, rng.getrandbits(32)]), 4)
    add(0x8006EE84, rng.choice([0x180, 1, 0, -1, rng.getrandbits(32)]), 4)
    if rng.random() < 0.2:      # an attack shot to start (80013778..8001383C), stage 11 often
        for a, v, n in ((0x8005E6A4, 0, 2), (0x8005FB4A, rng.choice([0, 3]), 1), (0x8005E525, 0, 1),
                        (STAGE_OBJ, rng.choice([11, 11, 5, 0]), 1), (0x801EA08C, rng.choice([0, 1]), 1),
                        (0x8005FC44, rng.choice([0, 1]), 1), (0x8005FC76, rng.choice([0, 1]), 1)):
            add(a, v, n)
    elif rng.random() < 0.4:    # a solo-turn start: from the chart cursor (80013A0C) or before a both-sides turn (80013954)
        kind = rng.choice([0, 1, 2, 3])
        both = rng.random() < 0.4
        left = 5 if both else rng.choice([0, 1, 2, 3, 4])
        for a, v, n in ((0x8005E6A4, rng.choice([0, 1, 2]), 2), (STAGE_OBJ, kind, 1), (0x8005E424, 0, 2),
                        (0x8005FB40, 1, 1), (0x8005E525, 0, 1), (0x8005FC44, 0, 1), (0x8005FC76, 0, 1),
                        (0x8005FC0D, rng.choice([1, 2, 1, 2, 0, 3]) if both else 0, 1),
                        (0x8005FB4A, rng.choice([3, 3, 3, 0]) if both else turn, 1),
                        (0x8005FCA2, beat + rng.choice([6, 10]), 2),
                        (CURSOR + 2, rng.choice([0x100, 0x200, 0x105, 0x2FF]), 2),
                        (0x8005FB48, left + (rng.choice([0, 0, -1]) if both else 0), 2),
                        (CURSOR, 5 - left + rng.choice([0, 0, 1]), 2),
                        (SOLO_STAGES + variant + 3 * kind, rng.choice([1, 1, 0]), 1)):
            add(a, v, n)
    return dict(mem=mem, args=[], clobber=_clobber(rng),
                rets={'Random': [rng.getrandbits(32) for _ in range(3)]})


def _buffer_state(rng):
    return dict(mem=[(0x8005E7C8, rng.choice([0, 1]), 4), (0x80052E10, rng.getrandbits(32), 4)], args=[])


UNITS = [
    dict(name='Frame_Begin', entry=0x8002C7F0, source=FRAME, ret=0, stubs=FRAME_STUBS, state=_frame_state,
         cflags=('-fno-inline', '-fno-ipa-ra')),
    dict(name='Frame_EndCleanup', entry=0x8002C9CC, source=FRAME, ret=32, stubs=FRAME_STUBS, state=_frame_state),
    dict(name='Frame_ResetGraphics', entry=0x8002CA20, source=FRAME, ret=32, stubs=FRAME_STUBS, state=_frame_state),
    dict(name='Exe_FrameUpdateA', entry=0x8001361C, source=FRAME, ret=0, stubs=CAM_STUBS, state=_cam_state),
]
UNITS += [
    dict(name='PrimBuffer_Reset', entry=0x8002D650, source=FRAME, ret=0, state=_buffer_state),
]
