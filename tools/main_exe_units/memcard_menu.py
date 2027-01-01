"""main_exe_diff units: the routines of src/main_executable_retail/memcard_menu.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
MENU = RD / 'memcard_menu.c'


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- the memory card state machines ----------------------------------------------------------------------------
SAVE_INSTANCES = (0x8004F650, 0x80060900, 0x80060990, 0x80191B60)      # g_Save, backup A, backup B, Options snapshot
MENU_STUBS = {
    'Sound_UpdateVoiceSlots': (0x8002CFCC, ()), 'Frame_Begin': (0x8002C7F0, ()),
    'Frame_ResetGraphics': (0x8002CA20, ()), 'Frame_EndCleanup': (0x8002C9CC, ()), 'Xa_Stop': (0x800356F8, ()),
    'MemCard_ProbeRetry': (0x80023D90, (32,)), 'MemCard_FileMissing': (0x80023978, (32,)),
    'MemCard_LoadRetry': (0x80023E90, (32,)), 'MemCard_SaveRetry': (0x80023E3C, (32,)),
    'MemCard_FormatRetry': (0x80023DE8, (32,)), 'MsgBox_ResetYesNo': (0x80026AC8, ()),
    'MsgBox_YesNo': (0x80026B28, (8,)), 'MsgBox_DrawYesNo': (0x80026D94, ()),
    'Sfx_Play': (0x8002D230, (32, 32, 32, 32)), 'Font_TextWidth': (0x8001FD40, (32, 32)),
    'Font_DrawText': (0x8001F970, (32,) * 9),
    'Options_FadeOut': (0x8009636C, ()), 'Options_FadeDone': (0x8009638C, ()),
    'Options_DrawBackground': (0x80095C6C, (32,)), 'Options_DrawFrame': (0x800963D0, ())}


def menu_state(rng, phases):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << 8 * n) - 1), n))
    for base in SAVE_INSTANCES:
        fill(mem, base, 0x84, rng)
    save = {}
    for a, v, n in mem:                                   # the bytes just written, to make equal fields
        for k in range(n):
            save[a + k] = (v >> 8 * k) & 0xFF
    snd, xa, sfx = rng.randrange(256), rng.randrange(256), rng.choice([rng.randrange(0x10000), 0xFFFF, 0x7F])
    add(0x8005E6B8, snd, 1)
    add(0x8008A332, xa, 1)
    add(0x8006EFA8, sfx, 2)
    add(SAVE_INSTANCES[0] + 0x80, rng.choice([1, 1, 0, rng.randrange(256)]), 1)
    if rng.random() < 0.5:                                # Options snapshot equal to the live settings (no save)
        snap = SAVE_INSTANCES[3]
        add(snap + 0x10, snd, 1)
        add(snap + 0x12, xa, 2)
        add(snap + 0x14, sfx, 2)
        add(snap + 0x16, save[SAVE_INSTANCES[0] + 0x16], 1)
        auto = [m for m in mem if m[0] == SAVE_INSTANCES[0] + 0x80][-1][1]
        add(snap + 0x80, auto, 1)
        if rng.random() < 0.3:                            # then one field differs
            add(snap + rng.choice([0x10, 0x12, 0x14, 0x16, 0x80]), rng.randrange(256), 1)
    add(0x8005E7B8, rng.choice(phases + [rng.randrange(0x70), 0x66, 0x65, 0xFFFFFFFF]), 4)
    fill(mem, 0x8005E7BC, 4, rng)
    fill(mem, 0x8005E7B4, 4, rng)
    fill(mem, 0x8005E6B4, 4, rng)
    add(0x80060A32, rng.randrange(0x10000), 2)
    add(0x80060A34, rng.choice([-1, -1, 0, 4, 0x13, 0x20, rng.randrange(36)]), 2)
    add(0x80060A36, rng.choice([0, 0, 1, 2, 3, 0xFFFF]), 2)
    add(0x80060A38, rng.randrange(0x10000), 2)
    add(0x80060A3A, rng.choice([0, 0, 1, 2, 0x10, 0xFFFF, rng.randrange(0x10000)]), 2)
    add(0x80060A3D, rng.choice([0, 0, 1, 1, 0xFF, 2]), 1)
    add(0x80060A14, rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(256)]), 1)
    fill(mem, 0x80060984, 1, rng)
    fill(mem, 0x80060A40, 12, rng)
    fill(mem, 0x80060CC0, 8, rng)
    for a in (0x8005FD62, 0x8005FD6A):
        add(a, rng.choice([0, 0x40, rng.randrange(0x10000)]), 2)
    s16 = lambda: rng.choice([0, 1, 2, 3, 0xFFFFFFFF, rng.randrange(-3, 5) & 0xFFFFFFFF, 0x10002])
    rets = {'MemCard_ProbeRetry': [s16() for _ in range(2)], 'MemCard_FileMissing': [rng.choice([0, 1, 0x100])],
            'MemCard_SaveRetry': [rng.choice([0, 0, 1, 0xFFFFFFFF, 2])],
            'MsgBox_YesNo': [rng.choice([0xFFFFFFFF, 0, 1, 2, 0x80, 0x100])],
            'MemCard_FormatRetry': [rng.choice([0, 1])], 'Options_FadeDone': [rng.choice([0, 1])],
            'Font_TextWidth': [rng.randrange(400) for _ in range(3)],
            'Font_DrawText': [rng.choice([rng.randrange(200), rng.randrange(1 << 32)]) for _ in range(3)]}
    return dict(mem=mem, args=[], rets=rets, clobber=[rng.randrange(1 << 32) for _ in range(12)])


ENABLE_PHASES = [0, 1, 2, 2, 2, 2, 2, 2, 3, 4, 5,      # 2 compares five settings: several states for each
                  20, 21, 22, 23, 24, 90, 91, 100, 101, 7, 50]
RUN_PHASES = [0, 1, 2, 3, 4, 5, 6, 10, 11, 12, 13, 20, 21, 22, 23, 24, 30, 31, 100, 8, 60]


BOOT_STUBS = {**MENU_STUBS, 'Xa_ApplyTrackVolume': (0x80035BE0, (32,)), 'SsSetMono': (0x8003F25C, ()),
              'SsSetStereo': (0x8003F26C, ())}


def boot_state(rng):
    state = menu_state(rng, [0, 1, 2, 3, 4, 100, 5, 99])
    state['mem'].append((SAVE_INSTANCES[0] + 0x10, rng.choice([0, 1]), 1))
    state['rets']['MemCard_LoadRetry'] = [rng.choice([0, 0, 1, 0xFFFFFFFF])]
    return state


UNITS = [
    dict(name='AutoSave_Enable', entry=0x8002414C, source=MENU, ret=0, stubs=MENU_STUBS,
         state=lambda rng: menu_state(rng, ENABLE_PHASES)),
    dict(name='AutoSave_Run', entry=0x80024EA0, source=MENU, ret=0, stubs=MENU_STUBS,
         state=lambda rng: menu_state(rng, RUN_PHASES)),
]
UNITS += [
    dict(name='MemCard_BootLoad', entry=0x80024B18, source=MENU, ret=0, stubs=BOOT_STUBS, state=boot_state),
]
