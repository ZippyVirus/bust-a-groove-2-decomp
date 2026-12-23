"""main_exe_diff units: the routines of src/main_executable_retail/actor_root_clamp.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
FREE = 0x80150000            # free RAM for fabricated records: 0x80150000..0x8016FFFF


def _M_rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _M_wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _M_rand(rng, n):
    return rng.getrandbits(8 * n)


# ---- Actor_ClampRootTravel 8002A858 (readable/actor_root_clamp.c) ----------------------------------------------------
# IntegerSqrt returns a scripted distance; NormalizeVector12 writes a deterministic function of its input vector into
# its output (both are the same stack vector); the call at 800403E0
# is a stub recording its four arguments.
def _M_norm(uc, regs):
    x, y, z = struct.unpack('<3i', _M_rd(uc, regs[0], 12))
    _M_wr(uc, regs[1], struct.pack('<3i', (x * 7 + z) % 4097 - 2048, y, (z * 5 - x) % 4097 - 2048))
    return 0


_M_CLAMP_ACTOR = FREE


def _M_clamp_state(rng):
    a = _M_CLAMP_ACTOR
    mem = [(a, _M_rand(rng, 0x1600), 0x1600)]
    mem.append((a + 4, rng.choice([0, 3, 5, 12, 17, 18, 18, 19, 22, 26, rng.randrange(256)]
                                  if rng.random() < 0.3 else list(range(19))), 1))
    mem.append((a + 6, rng.choice([0, 1, 0, 1, 2, 3, 4, 5, rng.randrange(256)]), 1))
    for off in (0x810, 0x818):
        mem.append((a + off, rng.randrange(-0x3000, 0x3000) & 0xFFFFFFFF, 4))
    origin = a + rng.choice([0x1524, 0x1530])
    anchor = a + 0x14B8
    mem.append((0x80013E18, 0x0C005E94 if rng.random() < 0.75 else rng.choice([0x0C010000 | rng.randrange(1 << 16),
                                                                                 _M_rand(rng, 4)]), 4))
    limit = rng.choice([0, 440, 480, rng.randrange(0x2000), rng.randrange(1 << 32)])
    dist = rng.choice([limit, limit + 1, max(limit - 1, 0), rng.randrange(0x3000), rng.randrange(1 << 32)]) & 0xFFFFFFFF
    return dict(mem=mem, args=[origin, a + 0x810, limit, anchor],
                rets={'IntegerSqrt': [dist], 'Bag1Actor_SoftClamp': [_M_rand(rng, 4)]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])

UNITS = [
    dict(name='Actor_ClampRootTravel', entry=0x8002A858, source=READABLE / 'actor_root_clamp.c', ret=32,
         state=_M_clamp_state,
         stubs={'IntegerSqrt': (0x800452DC, (32,)), 'NormalizeVector12': (0x8004540C, (('mem', 12), ('mem', 12)), _M_norm), 'Bag1Actor_SoftClamp': (0x800403E0, (32, 32, 32, 32))}),
]
