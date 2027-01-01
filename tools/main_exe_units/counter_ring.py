"""main_exe_diff units: the counter ring effect (src/main_executable_retail/counter_ring.c).

Retail reconstruction of Effect_StartCounterRing 80018BE0, Effect_UpdateCounterRing 80018DD8, CounterRing_Grow 80018FCC,
CounterRing_Close 80019470 and Sparks_Draw 80019690. Effect_DancerPoint, the matrix calls and PointList_Project are stubs whose results
depend on what they are given; libgpu's SetPolyFT4 and SetSemiTrans run as retail bytes. Retail traps (break 7) when length / 2 or
0x100 / (length / 2) + 1 is 0, so the states leave those lengths out.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/counter_ring.c'
ACTORS = (0x80100000, 0x80102000)
NODES = (0x80104000, 0x80106000)
RING = ACTORS[0] + 0x15A0
STAGE, PACKETS, OT, DEPTHS = 0x80110000, 0x80120000, 0x80130000, 0x80140000


def dancer_point(uc, regs):
    x, y, z = struct.unpack('<3H', bytes(uc.mem_read(regs[0] & 0x1FFFFFFF, 6)))
    uc.mem_write(regs[1] & 0x1FFFFFFF, struct.pack('<3H', (x + 3 * y + 1) & 0xFFFF, (y + 5 * z + 2) & 0xFFFF, (z + 7 * x + 3) & 0xFFFF))
    return 0


def comp_matrix(uc, regs):
    a, b = (bytes(uc.mem_read(r & 0x1FFFFFFF, 32)) for r in regs[:2])
    uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))
    return regs[2]


def project(uc, regs):
    for i in range(regs[3] if regs[3] < 25 else 0):
        x, y, z = struct.unpack('<3h', bytes(uc.mem_read((regs[0] + 8 * i) & 0x1FFFFFFF, 6)))
        depth = struct.unpack('<i', bytes(uc.mem_read((DEPTHS + 4 * i) & 0x1FFFFFFF, 4)))[0]
        uc.mem_write((regs[1] + 4 * i) & 0x1FFFFFFF, struct.pack('<2H', (x + 3 * z) & 0xFFFF, (y + 5 * z) & 0xFFFF))
        uc.mem_write((regs[2] + 4 * i) & 0x1FFFFFFF, struct.pack('<i', depth + ((x + y + z) & 7)))
    return 0


STUBS = {'Effect_DancerPoint': (0x8002EFFC, (32, 32, 32), dancer_point), 'rand': (0x8004B5DC, ()),
         'CompMatrix': (0x8004572C, (32, 32, 32), comp_matrix), 'SetRotMatrix': (0x80045F4C, (('mem', 32),)),
         'SetTransMatrix': (0x80045FDC, (('mem', 32),)), 'PointList_Project': (0x8001F278, (32, 32, 32, 32), project)}
PHASES = {'CounterRing_Grow': (0x80018FCC, (32,)), 'Effect_RingPhaseConstant': (0x80019308, (32,)),
          'Effect_RingPhaseScaled': (0x8001939C, (32,)), 'CounterRing_Close': (0x80019470, (32,))}
DRAWS = {'Sparks_Draw': (0x80019690, (32, 32, 32, 32)), 'Effect_DrawRingSprite': (0x800199B8, (32, 32))}


def state(rng, draw=False):
    length = rng.choice([2, 3, 20, 60, 61, 255, 512, 0x7FFF, -0x800, -0x8000, rng.randrange(2, 400), rng.randrange(2, 0x8000)])
    half, quarter, eighth = length >> 1, length >> 2, length >> 3
    limit = rng.choice([half, half + 1, 2 * half + quarter + eighth, 2 * half + quarter + eighth + 1, 0, rng.randrange(-0x8000, 0x8000)])
    limit = max(-0x8000, min(0x7FFF, limit))
    lit = rng.choice([0, 1, 2, 3, 5, 6, 12, 23, 24, 24])
    data = [(a, rng.randbytes(0x1800)) for a in ACTORS] + [(n, rng.randbytes(0xB0 * 24)) for n in NODES]
    mem = []
    for a, n in zip(ACTORS, NODES):
        mem += [(a + 4, rng.choice([0, 9, 10, 10, 14, 14]), 1), (a + 5, rng.randrange(2), 1), (a + 0x28, n, 4), (a + 0x80A, rng.randrange(24), 1)]
    for i in range(24):
        radius = rng.choice([0x100, 4, 1, 0, 0xFF, rng.randrange(0x140), rng.randrange(-0x8000, 0x8000)])
        mem += [(RING + 8 * i + 3, int(i < lit), 1), (RING + 8 * i + 6, radius & 0xFFFF, 2)]
    if rng.random() < 0.2:                                          # a gap in the lit sparks
        mem.append((RING + 8 * rng.randrange(24) + 3, 0, 1))
    mem += [(RING + 0xD0, length & 0xFFFF, 2), (RING + 0xD4, rng.choice([0, 1, 2, 3, 4, 0xFF]), 1), (ACTORS[0] + 0x1726, limit & 0xFFFF, 2),
            (0x8006EE8C, rng.randrange(5), 4), (0x8006EE78, rng.randrange(1 << 32), 4), (0x8006EE80, rng.choice([0, 8, rng.randrange(1 << 32)]), 4),
            (0x80060E30, ACTORS[0], 4), (0x80060E34, ACTORS[1], 4), (0x80060E38, ACTORS[1], 4), (0x80060E3C, ACTORS[0], 4),
            (0x8004F6D4, rng.randrange(1 << 32), 4), (0x8006EE88, OT, 4), (0x80052E10, PACKETS, 4), (0x8008A2C8, STAGE, 4)]
    args = [ACTORS[0]]
    if draw:
        args = [RING, RING, rng.choice([0, 1, 3, 12, 24, 24, -1, -128]), rng.choice([10, 14, 0, rng.randrange(1 << 16)])]
        data += [(STAGE, rng.randbytes(0x60)), (0x8005E4D0, rng.randbytes(32)), (0x80055FCC, rng.randbytes(0xC0)), (OT, rng.randbytes(0x4000)),
                 (PACKETS, rng.randbytes(40 * 25)),
                 (DEPTHS, b''.join(struct.pack('<i', rng.choice([0, 0x17C, 0x180, 0x417C, 0x4180, -1, rng.randrange(0x4200)])) for _ in range(24)))]
    fill = [(a, int.from_bytes(d, 'little'), len(d)) for a, d in data]          # first, so that the values above stay
    return dict(mem=fill + mem, args=args, rets={'rand': [rng.randrange(1 << 15) for _ in range(5)]})


UNITS = [dict(name='Effect_StartCounterRing', entry=0x80018BE0, source=SRC, ret=32, state=state, stubs=STUBS),
         dict(name='Effect_UpdateCounterRing', entry=0x80018DD8, source=SRC, ret=32, state=state, stubs={**STUBS, **PHASES}),
         dict(name='CounterRing_Grow', entry=0x80018FCC, source=SRC, ret=32, state=state, stubs={**STUBS, **DRAWS}),
         dict(name='CounterRing_Close', entry=0x80019470, source=SRC, ret=32, state=state, stubs={**STUBS, **DRAWS}),
         dict(name='Sparks_Draw', entry=0x80019690, source=SRC, ret=32, state=lambda rng: state(rng, True), stubs=STUBS)]
