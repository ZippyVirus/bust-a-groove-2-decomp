"""main_exe_diff unit: Match_ReplayReset 80031E70 (src/main_executable_retail/replay_reset.c).

The character overlays and stage overlays are not loaded: every distinct overlay address in CharOverlay_Setup
(800549FC, 2 x 19) and g_StageInitTable (80055F98) is a stub recording its argument. Executable callees:
Frame_ResetGraphics, Actor_ClearEffect, Stage_ResetObjects and Stage_ResetObjectMatrices are stubs; the nested
Model_ResetRowScale (80031E50) is part of the routine.
"""
import struct
from pathlib import Path

from bag2_decomp import project_file

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/replay_reset.c'
_EXE = project_file('extracted/USA/SLUS_011.59').read_bytes()[0x800:]
_word = lambda a: struct.unpack_from('<I', _EXE, a - 0x80010000)[0]
SETUP = [_word(0x800549FC + 4 * i) for i in range(38)]
STAGE_INIT = []
for _i in range(32):                                             # the table: word-aligned code addresses, then other data
    _a = _word(0x80055F98 + 4 * _i)
    if not (_a == 0 or (0x80010000 <= _a < 0x80200000 and _a % 4 == 0)):
        break
    STAGE_INIT.append(_a)
OVERLAY = lambda a: 0x80100000 <= a < 0x80200000
STAGE_KINDS = [k for k, a in enumerate(STAGE_INIT) if a]          # kinds whose INIT exists
ACT, COMP, MODEL, STAGE_OBJ = 0x80100000, 0x80104000, 0x80110000, 0x80120000

STUBS = {'Frame_ResetGraphics': (0x8002CA20, ()), 'Actor_ClearEffect': (0x80019D18, (32,)),
         'Stage_ResetObjects': (0x80031C1C, ()), 'Stage_ResetObjectMatrices': (0x8002F0E8, (32,))}
for a in sorted({a for a in SETUP if OVERLAY(a)}):
    STUBS[f'CharOverlay_Setup_{a:08X}'] = (a, (32,))
for a in sorted({a for a in STAGE_INIT if a}):            # 80010D54 (executable) reaches the BIOS: a stub too
    STUBS[f'StageInit_{a:08X}'] = (a, (32,))


def state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    for s in range(2):
        a, c, m = ACT + 0x2000 * s, COMP + 0x2000 * s, MODEL + 0x8000 * s
        add(a, rng.randrange(1 << (8 * 0x1560)), 0x1560)                 # the whole record, then the read fields
        add(c, rng.randrange(1 << (8 * 0x1560)), 0x1560)
        add(m, rng.randrange(1 << (8 * 0x1200)), 0x1200)
        add(a + 4, rng.choice([8, 11, 13, 17, 0xFF, rng.randrange(19)]), 1)
        add(a + 5, rng.choice([s, s, s ^ 1]), 1)                           # the side byte
        add(a + 0x80A, rng.randrange(16), 1)
        add(a + 0x28, m, 4)
        add(c + 0x80A, rng.randrange(16), 1)
        add(c + 0x28, MODEL + 0x8000 * s + 0x2000, 4)
        add(MODEL + 0x8000 * s + 0x2000, rng.randrange(1 << (8 * 0xB00)), 0xB00)
        add(0x80060E30 + 8 * s, a, 4)
        add(0x80060E34 + 8 * s, rng.choice([0, c, c]), 4)
    add(STAGE_OBJ, rng.choice(STAGE_KINDS), 1)
    add(0x8008A2C8, STAGE_OBJ, 4)
    add(0x8008A300, rng.randrange(1 << 32), 4)
    add(0x8005E6CC, rng.randrange(1 << 32), 4)
    add(0x8005F7C8, rng.randrange(256), 1)
    return dict(mem=mem, args=[])


UNITS = [dict(name='Match_ReplayReset', nested=[0x80031E50], entry=0x80031E70, source=SRC, ret=0, state=state, stubs=STUBS)]
