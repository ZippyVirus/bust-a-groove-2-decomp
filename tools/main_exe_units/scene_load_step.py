"""main_exe_diff units: the routines of src/main_executable_retail/scene_load_step.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'

# ==== SCENE (begin) ===================================================================================================
# Scene_LoadStep 80033324 (decomp/main_executable/readable/scene_load_step.c), one call = one frame of a scene load.
#
# Every routine outside it is a stub (CD reads and polls, the "DFS_" check, the overlay / stage / package installers,
# the TIM uploads, the text and tile draws, the sound calls, rand); PsyQ SetSprt / SetPolyFT4 / SetSemiTrans /
# SetDrawTPage run natively, and so does Sprite_DrawMirrored (0x80033188),
# which is nested in Scene_LoadStep. Tables are the image's own data; the route table (800526AC) is written by the state, every global
# and buffer is randomized.
_S_BUF1, _S_BUF2, _S_PRIM, _S_OT = 0x80150000, 0x80152000, 0x80158000, 0x80160000


_S_STUBS = {
    'Archive_StartRead': (0x8001F5E8, (32, 32)),
    'Archive_PollRead': (0x8001F69C, ()),
    'Archive_LoadEntry': (0x8001F6C0, (32, 32)),
    'IsDfsMagic': (0x8001F86C, (32,)),
    'Font_DrawText': (0x8001F970, (32,) * 9),
    'Font_TextWidth': (0x8001FD40, (32, 32)),
    'Sound_CloseBanksFrom': (0x8002CE88, (32,)),
    'Sound_UpdateVoiceSlots': (0x8002CFCC, ()),
    'Sfx_Play': (0x8002D230, (32,) * 4),
    'Tile_AddRect': (0x8002E96C, (32, 32, 32)),
    'TimTable_DecompressUpload': (0x800302CC, (32, 32, 32)),
    'Scene_InstallP1Overlay': (0x8003235C, (32,)),
    'Scene_InstallP2Overlay': (0x80032508, (32,)),
    'Stage_Install': (0x800326F8, (32,)),
    'Scene_AllocStageWork': (0x800329B4, ()),
    'Scene_BuildP1': (0x80032AC0, (32, 32)),
    'Scene_BuildP2': (0x80032D34, (32, 32)),
    'Scene_InstallShared': (0x80032FBC, (32,)),
    'Scene_ClearMissingSide': (0x800330B4, ()),
    'rand': (0x8004B5DC, ()),
}
_S_ROUTE = 0x800526AC


def _S_packed(rng):
    return rng.choice([0xFF, 0xFF, 11, 13, 0x12, 0x32, 9, 10, 0x2B, rng.randrange(18), rng.randrange(18) | 0x20,
                       rng.randrange(18), 0x80, 0xA0, 0x40, 0x60, rng.randrange(0x40, 0x80), rng.randrange(19, 23),
                       rng.randrange(256)])


def _S_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    step = rng.choice([0, 0, 1, 1, 2, rng.randrange(1, 1 << 32)])
    gt = rng.choice([0, 0, 1, 1, 1, 2, 2, 2, 3, 4, 5, 5, rng.randrange(0x10000)])
    add(0x8005E6A4, gt, 2)
    add(0x8008A318, _S_packed(rng), 1)
    add(0x8008A319, _S_packed(rng), 1)
    add(0x8008A308, rng.choice([6, 6, rng.randrange(25), rng.randrange(256)]), 1)
    add(0x8008A310, _S_BUF1, 4)
    add(0x8008A314, _S_BUF2, 4)
    add(0x8008A2D8, rng.randrange(1 << 32), 4)
    add(0x8008A2DC, rng.choice([0, 1, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8008A2DD, rng.choice(list(range(15)) * 3 + [15, rng.randrange(256)]), 1)
    add(0x8008A2E0, rng.choice([_S_BUF1, _S_BUF2]), 4)
    add(0x8008A2E4, rng.randrange(1 << 32), 4)
    add(0x8008A2E8, rng.randrange(1 << 32), 4)
    slot = rng.choice([rng.randrange(24), rng.randrange(24), rng.randrange(0x10000)])
    add(0x8008A2EC, slot, 2)
    add(0x8008A2FC, rng.choice([0, 1, 2, 3, 3, 4, 5, rng.randrange(256)]), 1)
    add(0x8008A2FD, rng.randrange(256), 1)
    add(0x80052E10, _S_PRIM, 4)
    add(0x8006EE88, _S_OT, 4)
    for k in (0, 0xFFE, 0xFFF):
        add(_S_OT + 4 * k, rng.randrange(1 << 32), 4)
    add(0x8006EE8C, rng.randrange(1 << 32), 4)
    add(0x8006EE78, rng.randrange(1 << 32), 4)
    add(0x8005FBBC, rng.randrange(1 << 16), 2)
    add(0x8005E6B4, rng.randrange(1 << 32), 4)
    add(0x8006EEE8 + 8 * (slot & 0xFFFF), rng.choice([0xFFFF, 0xFFFF, 0x8001, rng.randrange(0x10000)]), 2)
    add(0x80080676, rng.randrange(0x10000), 2)
    add(0x8005E6A6, rng.randrange(4), 1)
    for k in range(17):
        add(0x8005FB78 + k, rng.choice([0, 0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8005FB50, rng.randrange(4), 1)
    add(0x8005FC7C, rng.choice([rng.randrange(17), rng.randrange(256)]), 1)
    add(0x8005FB4E, rng.choice([0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8005FB4F, rng.choice([0, 1, 2, 3, rng.randrange(256)]), 1)
    add(0x8005FB61, rng.choice([0, 1, 3, 5, 9, 14, 16, rng.randrange(-3, 17)]), 1)
    pool = list(range(19))
    for k in range(4 * 17):
        add(_S_ROUTE + k, rng.choice(pool), 1)
    profile = rng.random()
    if profile < 0.15:                                # an ending: P2 is the host (id 0x12)
        add(0x8005E6A4, 5, 2)
        add(0x8008A319, rng.choice([0x12, 0x32]), 1)
        add(0x8008A318, rng.choice([rng.randrange(18), rng.randrange(12, 18), rng.randrange(64), 0x40, 0x53]), 1)
    elif profile < 0.25:                              # practice / demo: game type 3
        add(0x8005E6A4, 3, 2)
    for d in (0x8005638C, 0x8005647C):                # the portraits' height
        if rng.random() < 0.3:
            add(d + 0x12, rng.choice([0, 0x10, 0x40, 0x80, rng.randrange(0x10000)]), 2)
    for d in (0x8005644C, 0x800564DC):                # the two records Sprite_DrawMirrored draws: u v w h clut tpage
        if rng.random() < 0.7:
            add(d + 0xE, rng.randrange(1 << 80), 10)
    rets = {'Archive_PollRead': [rng.choice([-1, 0, 0, 1, 7]) & 0xFFFFFFFF],
            'IsDfsMagic': [rng.choice([0, 1, 1])],
            'rand': [rng.randrange(0x8000)],
            'Font_TextWidth': [rng.choice([0, 0x40, 0x1BC, 0x200, rng.randrange(1 << 32)])],
            'Archive_StartRead': [rng.randrange(1 << 32)],
            'Sfx_Play': [rng.choice([rng.randrange(24), rng.randrange(1 << 32)])],
            'TimTable_DecompressUpload': [rng.randrange(1 << 32)]}
    return dict(mem=mem, args=[step], rets=rets, clobber=[rng.randrange(1 << 32) for _ in range(12)])

UNITS = [
    dict(name='Scene_LoadStep', entry=0x80033324, source=READABLE / 'scene_load_step.c', ret=32, state=_S_state,
         stubs=_S_STUBS),
]
