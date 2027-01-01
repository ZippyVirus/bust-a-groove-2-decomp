"""main_exe_diff units: burst effect fade updates (src/main_executable_retail/burst_fade.c).

Retail reconstruction of Effect_UpdateBurst10 8001C4F4, Effect_UpdateBurst11 8001C568, Effect_UpdateBurst12 8001C630.
The spark routines 8001C2A8 / 8001BD10 / 8001BF8C (burst_particles.py) are stubs recording (actor, n); the sine table is the executable's data.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/burst_fade.c'
ACTOR = 0x80100000
STUBS = {'Effect_BurstPartsA': (0x8001C2A8, (32, 32)), 'Effect_BurstPartsB': (0x8001BD10, (32, 32)),
         'Effect_BurstSpawnA': (0x8001BF8C, (32, 32)),
         'Sprite3D_DrawFT4': (0x8002DDE4, (8, 8, 8, ('mem', 6), 8, 8, 16, 32, 32, 16, 32, 32, 32))}


def state(rng):
    fx = ACTOR + 0x15A0
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800),
           (fx + 0x1C, rng.choice([0, 0x100, 0x7F0, 0x800, 0x7FFF, 0x8000, 0xF000, rng.randrange(0x10000)]), 2),
           (fx + 0xDC, rng.choice([0, 1, 2, 2, rng.randrange(256)]), 1),
           (fx + 0xBC, rng.choice([0, 1, 2, 2, rng.randrange(256)]), 1),
           (fx + 0x13C, rng.choice([0, 1, 2, 2, rng.randrange(256)]), 1),
           (fx + 0x140, rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFFFF, rng.randrange(0x10000)]), 2),
           (ACTOR + 4, rng.choice([0xA, 0x10A, 0x10B, rng.randrange(0x10000)]), 2),
           (ACTOR + 0x15E0 + 0x16, rng.choice([0, 0x400, 0x7F0, 0x800, 0x8000, rng.randrange(0x10000)]), 2),
           (0x80055FCC + 0xE, rng.randrange(1 << 16), 2), (0x80055FCC + 0x16, rng.randrange(1 << 16), 2),
           (0x80055FCC + 0xA4, rng.randrange(1 << 16), 2), (0x8006EE88, rng.randrange(1 << 32), 4),
           (0x8006EE8C, rng.choice([0, 1, 1, 2, 3, 0x100, rng.randrange(1 << 32)]), 4)]
    return dict(mem=mem, args=[ACTOR])


UNITS = [dict(name=f'Effect_UpdateBurst{n}', entry=e, source=SRC, ret=0, state=state, stubs=STUBS)
         for n, e in ((10, 0x8001C4F4), (11, 0x8001C568), (12, 0x8001C630), (13, 0x8001C6EC), (14, 0x8001C820))]
