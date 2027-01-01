"""main_exe_diff units: the attract demo (src/main_executable_retail/attract_demo.c).

Retail reconstruction of Attract_Setup 8001DFE8, Attract_Play 8001E484, Attract_Exit 8001E64C, Attract_Update 8001E70C and
Attract_Start 8001E7B4. Every routine outside the file is a stub whose arguments and order are compared; rand and
Scene_LoadStep answer from random scripts. Attract_Update runs the phase routines for real on both sides.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/attract_demo.c'
TEXTS, STAGE = 0x80177000, 0x80177100
FLOW_PHASE, FLOW_STEP, FLOW_SUB = 0x8005E7B8, 0x8005E7BC, 0x8005E7C0


def calls(**by_width):
    return {name: (addr, (32,) * n) for name, (addr, n) in by_width.items()}


STUBS = calls(
    Camera_InitMatch=(0x80013E50, 0), Match_LoadSharedArchive=(0x8001DFAC, 2), Font_DrawText=(0x8001F970, 9),
    Font_TextWidth=(0x8001FD40, 2), Actor_BindData=(0x80029088, 2), Frame_Begin=(0x8002C7F0, 0),
    Frame_EndCleanup=(0x8002C9CC, 0), Frame_ResetGraphics=(0x8002CA20, 0), Sound_CloseBanksFrom=(0x8002CE88, 1),
    Sfx_StopAll=(0x8002CF88, 0), Sound_UpdateVoiceSlots=(0x8002CFCC, 0), Sound_SetReverb=(0x8002D494, 3),
    Sound_SetMixLevel=(0x8002D574, 2), Scene_LoadStep=(0x80033324, 1), Xa_Stop=(0x800356F8, 0),
    Xa_StopNow=(0x800358C8, 0), Xa_ApplyCdMixVolume=(0x800359A0, 1), Xa_RequestFade=(0x80035A80, 1),
    Xa_Update=(0x80035AA8, 1), rand=(0x8004B5DC, 0), Hud_ResetMatchState=(0x80093954, 0),
    LoopSfx_StartPair=(0x800976E4, 0), LoopSfx_UpdateFade=(0x80097834, 0), Match_ResetState=(0x80099748, 0),
    Chart_Load=(0x8009999C, 1), Match_UpdateFrame=(0x8009A058, 0))


def demo_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << (8 * n)) - 1), n))
    add(FLOW_PHASE, rng.choice([0, 0, 1, 1, 2, 3]), 4)
    add(FLOW_STEP, rng.choice([0, 1, 2, 3, 4]), 4)
    add(FLOW_SUB, rng.choice([0, 0, 1]), 4)
    add(0x8005F7CC, rng.choice([-1, 0, 1, 4, 9, rng.randrange(10)]), 1)
    add(0x8005FBB8, rng.choice([0, 0, 1]), 1)
    for side in (0, 1):
        add(0x8005FB90 + 4 * side, rng.choice([5, 12, rng.randrange(13)]), 4)
        add(0x8005FB58 + side, rng.choice([0, 1, 1, 2]), 1)
        add(0x8005FBBC + side, rng.randrange(256), 1)
        add(0x8005FD62 + 8 * side, rng.choice([0, 0, 0x800, 0x4000, rng.randrange(1 << 16)]), 2)
    add(0x8005FB56, rng.randrange(12), 2)
    add(0x8005F7C4, rng.randrange(2), 4)
    add(0x8005F7C8, rng.choice([0, 1, 1, 1]), 1)
    add(0x8005E680, rng.choice([0, 0, 1, 2]), 1)
    add(0x8005E678, rng.choice([0, 29, 30, 59, 60, 3599, 3600, 3630, rng.randrange(4000), 0x80000000]), 4)
    add(0x8005E67C, rng.choice([0, 5, 6, 7, 8]), 4)
    add(0x8006EE8C, rng.choice([1, 2, 2, 3]), 4)
    add(0x8006EE78, rng.randrange(1 << 32), 4)
    add(0x8005E6A6, rng.randrange(3), 1)
    for i in range(3):
        add(0x80052B3C + 4 * i, TEXTS + 16 * i, 4)
        add(TEXTS + 16 * i, TEXTS + 0x80 + 16 * i, 4)
    add(0x8008A2C8, STAGE, 4)
    add(STAGE, rng.randrange(13), 1)
    for i in range(4):
        add(0x80060E30 + 4 * i, rng.randrange(1 << 32), 4)
    add(0x8005E2E8, rng.randrange(1 << 576), 72)
    add(0x8005E6B4, rng.randrange(1 << 32), 4)
    for a, n in ((0x8005E6A4, 2), (0x8005E6CC, 4), (0x8005FB51, 1), (0x8005FB61, 1), (0x80060CC0, 4), (0x80060CC4, 1)):
        add(a, rng.randrange(1 << (8 * n)), n)
    return dict(mem=mem, args=[], rets={
        'rand': [rng.choice([rng.randrange(0x8000), rng.randrange(10)]) for _ in range(2)],
        'Scene_LoadStep': [rng.choice([0, 1]) for _ in range(2)],
        'Font_TextWidth': [rng.choice([0, 101, 300, rng.randrange(600)])]})


UNITS = [dict(name=n, entry=a, source=SRC, ret=0, state=demo_state, stubs=STUBS) for n, a in (
    ('Attract_Setup', 0x8001DFE8), ('Attract_Play', 0x8001E484), ('Attract_Exit', 0x8001E64C),
    ('Attract_Update', 0x8001E70C), ('Attract_Start', 0x8001E7B4))]
