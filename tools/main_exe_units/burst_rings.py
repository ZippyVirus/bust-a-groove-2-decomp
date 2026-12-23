"""main_exe_diff units: ring burst updates ids 15..19 (src/main_executable_retail/burst_rings.c).

Retail reconstruction of 8001CAAC, 8001CBC8, 8001CCE4, 8001CE00, 8001CF0C. Effect_DrawBurstRing (proven separately,
hit_effects.c) is a stub recording the actor and the 32 bytes of the ring as they are at the call.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/burst_rings.c'
ACTOR = 0x80100000
STUBS = {'Effect_DrawBurstRing': (0x8001D408, (32, ('mem', 0x20)))}


def state(rng):
    fx = ACTOR + 0x15A0
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800),
           (fx + 0x142, rng.choice([0, 1, 2, 5, 10, rng.randrange(11)]), 1),
           (0x8006EE8C, rng.choice([0, 1, 1, 2, 3, 0x40, rng.randrange(1 << 32)]), 4)]
    for k in range(10):
        mem.append((fx + 0x20 * k + 0x1C, rng.choice([0, 0x100, 0x3F0, 0x400, 0x401, 0x7F0, 0x800, 0x8000,
                                                     rng.randrange(0x10000)]), 2))
    return dict(mem=mem, args=[ACTOR])


UNITS = [dict(name=f'Effect_UpdateBurst{n}', entry=e, source=SRC, ret=0, state=state, stubs=STUBS)
         for n, e in ((15, 0x8001CAAC), (16, 0x8001CBC8), (17, 0x8001CCE4), (18, 0x8001CE00), (19, 0x8001CF0C))]
