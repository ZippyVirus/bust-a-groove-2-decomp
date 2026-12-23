"""main_exe_diff units: the floor shadow's circle and packet chain (src/main_executable_retail/shadow_prims.c).

Retail reconstruction of Shadow_InitCircle 80022600 and Shadow_BuildPrims 80022674. No stubs: the PsyQ packet
helpers (SetDrawTPage, SetPolyF4, SetSemiTrans, AddPrim) run for real on both sides; the sine table is the
executable's own data.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/shadow_prims.c'
CIRCLE, BUF, TAIL = 0x8005FCA8, 0x80178000, 0x80177000


def circle_state(rng):
    return dict(mem=[(CIRCLE, rng.randrange(1 << (8 * 0x88)), 0x88)], args=[])


def build_state(rng):
    off = rng.choice([0, 4, 0x100, 0x1C, rng.randrange(0x40) * 4])
    mem = [(CIRCLE, rng.randrange(1 << (8 * 0x88)), 0x88),
           (BUF, rng.randrange(1 << (8 * 0x200)), 0x200),
           (TAIL, rng.randrange(1 << 64), 8)]
    return dict(mem=mem, args=[BUF + off, TAIL + rng.choice([0, 4])])


SCRATCH = 0x1F800000
ACTOR, HEADS, SCALE, MAT, OT = 0x80100000, 0x80178000, 0x80177100, 0x80177200, 0x80180000
DRAW_STUBS = {'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 32)),   # (camera x actor, local oval, out)
              'SetRotMatrix': (0x80045F4C, (32,)), 'SetTransMatrix': (0x80045FDC, (32,)),
              'PointList_Project': (0x8001F278, (32, 32, 32, 32))}


def draw_state(rng):
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x830)), 0x830), (SCALE, rng.randrange(1 << 96), 12),
           (MAT, rng.randrange(1 << 256), 32), (OT, rng.randrange(1 << (8 * 0x4000)), 0x4000),
           (SCRATCH, rng.randrange(1 << (8 * 0xC8)), 0xC8)]
    for b in range(2):
        head = HEADS + 0x100 * b
        mem += [(head, rng.randrange(1 << (8 * 0xD0)), 0xD0), (ACTOR + 0x18 + 4 * b, head, 4),
                (ACTOR + 0x20 + 4 * b, head + 8 + 0xA8, 4)]
    otz = rng.choice([0, 0xFFF, 0x1000, -1, rng.randrange(0x1000), rng.randrange(0x1000)])
    z = rng.choice([(otz + 0x60) * 4 + rng.randrange(4), rng.randrange(-0x400, 0x400), rng.randrange(1 << 32)])
    mem += [(SCRATCH + 0x44, z & 0xFFFFFFFF, 4), (0x8006EE90, rng.choice([0, 1]), 4), (0x8006EE88, OT, 4)]
    return dict(mem=mem, args=[ACTOR, SCALE, MAT], rets={'CompMatrix': [rng.randrange(1 << 32)]})


UNITS = [
    dict(name='Shadow_InitCircle', entry=0x80022600, source=SRC, ret=0, state=circle_state),
    dict(name='Shadow_BuildPrims', entry=0x80022674, source=SRC, ret=32, state=build_state),
    dict(name='Actor_DrawShadow', entry=0x8002BBB8, source=SRC, ret=0, state=draw_state, stubs=DRAW_STUBS),
]
