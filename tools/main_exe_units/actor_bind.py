"""main_exe_diff units: the routines of src/main_executable_retail/actor_bind.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
FREE = 0x80150000            # free RAM for fabricated records: 0x80150000..0x8016FFFF


def _M_rand(rng, n):
    return rng.getrandbits(8 * n)


_M_BIND_ACT, _M_BIND_CTRL, _M_BIND_STAGE = FREE + 0x16000, FREE + 0x17000, FREE + 0x17100


def _M_bind_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    a = _M_BIND_ACT
    add(a, _M_rand(rng, 16), 16)
    add(_M_BIND_CTRL, _M_rand(rng, 0x50), 0x50)
    add(_M_BIND_STAGE, _M_rand(rng, 8), 8)
    add(_M_BIND_STAGE, rng.choice([11, 11, 11, rng.randrange(13)]), 1)
    add(_M_BIND_STAGE + 4, rng.choice([0x100, 0x100, rng.randrange(-0x400, 0x400) & 0xFFFF, rng.randrange(0x10000)]), 2)
    add(0x8008A2C8, _M_BIND_STAGE, 4)
    add(a + 4, rng.choice([0xFF, 6, 10, 12, 14, 16, 17, 12, 13, 15, 18, rng.randrange(19)]), 1)
    add(a + 5, rng.choice([0, 1, 2, 3, rng.randrange(4)]), 1)
    add(0x8005E6A4, rng.choice([4, 4, 1, 2, 3, 5, rng.randrange(0x10000)]), 2)
    add(0x801EA08C, rng.choice([0, 1, 0xFF, 0x80, rng.randrange(256)]), 1)
    add(0x80060CA8, _M_rand(rng, 10), 10)
    for i in range(13):
        add(0x80052C90 + i, rng.choice([0x24, rng.randrange(256)]), 1)
    actor = 0 if rng.random() < 0.03 else a
    return dict(mem=mem, args=[_M_BIND_CTRL, actor],
                clobber=[_M_rand(rng, 4) for _ in range(12)])

UNITS = [
    dict(name='Actor_BindData', entry=0x80029088, source=READABLE / 'actor_bind.c', ret=0, state=_M_bind_state,
         stubs={'Actor_InitControl': (0x8002B40C, (32, 32, ('mem', 12), 16))}),
]
