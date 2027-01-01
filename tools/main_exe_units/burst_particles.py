"""main_exe_diff units: the sparks of the burst effects (src/main_executable_retail/burst_particles.c).

rand() is a stub that returns scripted numbers; the sprite draw is a stub that records its arguments and the position it is given.
The sine table is the executable's data. n is what retail passes: 4 or 8 for kind B, 5 or 8 for kind A (the code fits no other).
"""
from pathlib import Path

SRC = Path(__file__).resolve().parents[2] / 'src/main_executable_retail/burst_particles.c'
ACTOR = 0x80100000
SHEETS = 0x80055FCC
STUBS = {'rand': (0x8004B5DC, ()),
         'Sprite3D_DrawFT4': (0x8002DDE4, (8, 8, 8, ('mem', 6), 8, 8, 16, 32, 32, 16, 32, 32, 32))}


def spawn_state(counts):
    def state(rng):
        n = rng.choice(counts)
        mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800),
               (ACTOR + 0x15A0 + 0x184, rng.choice([11, 12, 13, 14, 14, 0x10E, rng.randrange(0x10000)]), 2)]
        return dict(mem=mem, args=[ACTOR, n], rets={'rand': [rng.choice([0, 0x7FFF, rng.randrange(0x8000)]) for _ in range(4 + n)]})
    return state


def parts_state(rng):
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800),
           (ACTOR + 4, rng.choice([0xA, 0x10A, 0x10B, rng.randrange(0x10000)]), 2)]
    for k in range(8):
        p = ACTOR + 0x15E0 + 0x20 * k
        mem += [(p + 0x12, rng.choice([0x1E0, 0x280, 0x2D0, rng.randrange(0x10000)]), 2),
                (p + 0x16, rng.choice([0, 0x400, 0x7D0, 0x7FF, 0x800, 0x8000, rng.randrange(0x10000)]), 2),
                (p + 0x18, rng.choice([0, 1, 2, 3, 48, 0xFFFF, 0x8000, rng.randrange(0x10000)]), 2),
                (p + 0x1C, rng.choice([0, 0, 1, 1, 1, 2, rng.randrange(256)]), 1)]
    mem += [(SHEETS + 0xE, rng.randrange(1 << 16), 2), (SHEETS + 0x16, rng.randrange(1 << 16), 2),
            (SHEETS + 0xA4, rng.randrange(1 << 16), 2), (0x8006EE88, rng.randrange(1 << 32), 4),
            (0x8006EE8C, rng.choice([0, 1, 1, 2, 3, 0x100, rng.randrange(1 << 32)]), 4)]
    return dict(mem=mem, args=[ACTOR, rng.choice([0, 4, 5, 8])])


UNITS = [dict(name=n, entry=e, source=SRC, ret=0, state=s, stubs=STUBS) for n, e, s in (
    ('Effect_BurstSpawnB', 0x8001B9C0, spawn_state((4, 8))), ('Effect_BurstPartsB', 0x8001BD10, parts_state),
    ('Effect_BurstSpawnA', 0x8001BF8C, spawn_state((5, 8))), ('Effect_BurstPartsA', 0x8001C2A8, parts_state))]
