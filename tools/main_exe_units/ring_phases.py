"""main_exe_diff units: ring effect phases (src/main_executable_retail/ring_phases.c).

Retail reconstruction of 80019308 and 8001939C. Effect_DrawRingSprite 800199B8 runs for real under the phases; its GTE matrix calls and Sprite3D_DrawFT4 are stubs recording their inputs. Retail traps
(break 7) when radius / 2 is 0, so 8001939C's states keep the radius out of {0, 1}.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/ring_phases.c'
ACTOR = 0x80100000


def state(rng, nonzero=False):
    fx = ACTOR + 0x15A0
    while True:
        r = rng.choice([2, 3, 100, 0x800, 0x7FFF, -2, -100, -0x8000, rng.randrange(-0x8000, 0x8000)])
        if not nonzero or (r >> 1) != 0:
            break
    near7 = (r >> 2) + (r >> 3) + (r >> 1)                 # the two thresholds, and values right at them
    near15 = near7 + (r >> 4)
    limit = rng.choice([0, 100, 0x800, -0x8000, rng.randrange(-0x8000, 0x8000),
                        near7, near7 + 1, near15, near15 + 1, near15 - 1])
    limit = max(-0x8000, min(0x7FFF, limit))
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800), (fx + 0xD0, r & 0xFFFF, 2),
           (ACTOR + 0x1726, limit & 0xFFFF, 2),
           (0x8006EE78, rng.randrange(1 << 32), 4)]
    mem += draw_state(rng)['mem'][1:]                     # the ring sprite runs for real underneath
    return dict(mem=mem, args=[ACTOR])


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def m_comp(uc, regs):
    a, b = _rd(uc, regs[0], 32), _rd(uc, regs[1], 32)
    uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))
    return regs[2]


DRAW_STUBS = {'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 32), m_comp),
              'SetRotMatrix': (0x80045F4C, (('mem', 32),)), 'SetTransMatrix': (0x80045FDC, (('mem', 32),)),
              'Sprite3D_DrawFT4': (0x8002DDE4, (8, 8, 8, ('mem', 6), 8, 8, 16, 32, 32, 16, 32, 32, 32))}
OBJ = 0x80120000


def draw_state(rng):
    fx = ACTOR + 0x15A0
    mem = [(ACTOR, rng.randrange(1 << (8 * 0x1800)), 0x1800), (0x8006EE78, rng.randrange(1 << 32), 4),
           (fx + 0xD2, rng.choice([0x1900, 0x2000, 0, 0x8000, rng.randrange(0x10000)]), 2),
           (OBJ, rng.randrange(1 << (8 * 0x60)), 0x60), (0x8008A2C8, OBJ, 4),
           (0x8005E4D0, rng.randrange(1 << 256), 32), (0x8006EE88, rng.randrange(1 << 32), 4),
           (0x80055FCC + 0x16, rng.randrange(1 << 16), 2), (0x80055FCC + 0xA4, rng.randrange(1 << 16), 2)]
    return dict(mem=mem, args=[fx, rng.choice([9, 10, 12, 0, rng.randrange(1 << 32)])])


UNITS = [dict(name='Effect_DrawRingSprite', entry=0x800199B8, source=SRC, ret=32, state=draw_state, stubs=DRAW_STUBS),
         dict(name='Effect_RingPhaseConstant', entry=0x80019308, source=SRC, ret=32, state=state, stubs=DRAW_STUBS),
         dict(name='Effect_RingPhaseScaled', entry=0x8001939C, source=SRC, ret=32,
              state=lambda rng: state(rng, True), stubs=DRAW_STUBS)]
