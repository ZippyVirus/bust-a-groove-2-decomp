"""main_exe_diff units: Dance View as a global state (src/main_executable_retail/dance_view_state.c).

Retail reconstruction of DanceViewState_Update 80034FC8 and DanceViewState_Enter 800354EC. Everything they call is a stub that
records its arguments; the texts and the packed arguments of the plate are compared in full.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/dance_view_state.c'
STUBS = {'Frame_Begin': (0x8002C7F0, ()), 'Frame_ResetGraphics': (0x8002CA20, ()), 'Frame_EndCleanup': (0x8002C9CC, ()),
         'Display_SetSize': (0x8001ED78, (32, 32)), 'Sound_UpdateVoiceSlots': (0x8002CFCC, ()),
         'Sound_CloseBanksFrom': (0x8002CE88, (32,)), 'Sfx_Play': (0x8002D230, (32, 32, 32, 32)),
         'Xa_Stop': (0x800356F8, ()), 'Xa_StopNow': (0x800358C8, ()), 'Scene_LoadStep': (0x80033324, (32,)),
         'Fever_LoadStep': (0x800313EC, (32,)), 'Pad_ReadPressedCheckConnected': (0x80035554, (32,)),
         'Font_TextWidth': (0x8001FD40, ('str', 32)), 'Font_DrawText': (0x8001F970, (32,) * 8 + ('str',)),
         'PolyFT4_DrawScaledCentered_Exe': (0x8002D68C, (32,) * 14), 'DanceView_UpdateScene': (0x8008FAC4, ()),
         'DanceView_Init': (0x80091C30, ()), 'DanceView_Start': (0x80091D5C, ())}


def state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    add(0x8008A320, rng.choice([0, 0, 0, 0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8008A321, rng.choice([0, 1]), 1)
    add(0x8008A322, rng.choice([1, 1, 1, 0, 0, 2, rng.randrange(256)]), 1)
    add(0x8005FBB8, rng.choice([0, 1]), 1)
    add(0x8005FBB0, rng.randrange(256), 1)
    add(0x8005FC07, rng.randrange(256), 1)
    for k in range(6):
        add(0x80060E30 + 4 * k, rng.randrange(1 << 32), 4)
    for a in (0x8008A31C, 0x8008A30C, 0x8005E7B4, 0x8005E6B4, 0x8005E6CC, 0x80060CC0, 0x80060CC4):
        add(a, rng.randrange(1 << 32), 4)
    for a in (0x8005FD62, 0x8005FD6A):
        add(a, rng.choice([0, 0x1000, 0x4000, 0x5000, 0x40, 0x800, 0x4840, rng.randrange(0x10000)]), 2)
    add(0x80056B74, rng.randrange(0x10000), 2)
    add(0x8006EE74, 0x80150000, 4)
    sheets = (0x80055FCC, rng.randbytes(0x30 * 5))
    some = lambda: rng.choice([0, 0, 1, 0xFFFFFFFF])
    return dict(mem=mem, bytes=[sheets], args=[], clobber=[rng.randrange(1 << 32) for _ in range(12)],
                rets={'Scene_LoadStep': [some()], 'Fever_LoadStep': [some()],
                      'Pad_ReadPressedCheckConnected': [rng.choice([0, 1])],
                      'Font_TextWidth': [rng.randrange(700) for _ in range(4)]})


UNITS = [dict(name='DanceViewState_Update', entry=0x80034FC8, source=SRC, ret=0, state=state, stubs=STUBS),
         dict(name='DanceViewState_Enter', entry=0x800354EC, source=SRC, ret=0, state=state, stubs=STUBS)]
