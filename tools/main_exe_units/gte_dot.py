"""main_exe_diff units: the routines of src/main_executable_retail/gte_dot.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'


def gte_dot_state(rng):
    mem = []
    a, b = 0x80150000, 0x80150100
    for base in (a, b):
        for k in range(3):
            mem.append((base + 4 * k, rng.choice([rng.randrange(1 << 32), rng.randint(-0x1000, 0x1000) & 0xFFFFFFFF,
                                                  0x7FFF, 0x8000, 0xFFFF]), 4))
    c = [(r, rng.randrange(1 << 32)) for r in range(32) if r != 31]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(mem=mem, args=[a, b], gte_c=c, gte_d=d)

UNITS = [
    dict(name='Gte_Dot', entry=0x80035C48, source=RD / 'gte_dot.c', ret=32, state=gte_dot_state, gte=dict(ref=[(0x80035C48, 0x80035C9C)])),
]
