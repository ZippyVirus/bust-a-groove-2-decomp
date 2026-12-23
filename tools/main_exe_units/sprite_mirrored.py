"""main_exe_diff unit: Sprite_DrawMirrored 80033188 (src/main_executable_retail/sprite_mirrored.c).

Retail reconstruction; no stubs (SetPolyFT4 and SetSemiTrans run for real). Arguments drawn from their C types as an
o32 caller passes them (u8/u16 zero-extended, s16 sign-extended; semi and ot any word / a RAM table).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/sprite_mirrored.c'
PRIMS, OT = 0x80178000, 0x8017F000


def state(rng):
    u8 = lambda: rng.choice([0, 0x80, 0xFF, rng.randrange(256)])
    s16 = lambda lo, hi: rng.choice([rng.randrange(lo, hi), rng.randrange(-0x8000, 0x8000)]) & 0xFFFFFFFF
    mem = [(0x80052E10, PRIMS, 4), (PRIMS, rng.randrange(1 << (8 * 0x40)), 0x40), (OT, rng.randrange(1 << 64), 8)]
    args = [u8(), u8(), u8(), s16(-50, 400), s16(-50, 300), u8(), u8(), rng.randrange(0x10000),
            s16(0, 256), s16(0, 256), rng.randrange(0x10000),
            rng.choice([0, 0, 1, 2, 3, 4, 0x100, rng.randrange(1 << 32)]), OT + rng.choice([0, 4])]
    return dict(mem=mem, args=args)


UNITS = [dict(name='Sprite_DrawMirrored', entry=0x80033188, source=SRC, ret=0, state=state)]
