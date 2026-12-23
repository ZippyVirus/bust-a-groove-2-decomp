"""main_exe_diff units: the routines of src/main_executable_retail/effect_dancer_point.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
CAMP, EFX, LIBP = RD / 'campaign_new_run.c', RD / 'effect_dancer_point.c', RD / 'libapi_pad_patch.c'


def m_apply_matrix_sv(uc, regs):
    """ApplyMatrixSV(m, v, r): a GTE stand-in, r (3 halfwords) = a function of the matrix and the vector."""
    m = uc.mem_read(regs[0] & 0x1FFFFFFF, 0x12)
    v = uc.mem_read(regs[1] & 0x1FFFFFFF, 6)
    out = bytes((m[i] ^ v[i] ^ m[i + 6] ^ m[i + 12]) & 0xFF for i in range(6))
    uc.mem_write(regs[2] & 0x1FFFFFFF, out)
    return 0


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


def efx_state(rng):
    mem = []
    obj, model, pt, out = 0x80150000, 0x80152000, 0x80151000, 0x80151100
    fill(mem, obj, 8, rng)
    mem.append((obj, rng.choice([11, 11, 3, 0, rng.randrange(256)]), 1))
    mem.append((obj + 3, rng.choice([11, 11, 3, 0, rng.randrange(256)]), 1))
    mem.append((0x8008A2C8, obj, 4))
    for s in range(2):
        mem.append((0x80060E30 + 8 * s, model + 0x2000 * s, 4))
        fill(mem, model + 0x2000 * s + 0x14C4, 0x20, rng)
    fill(mem, pt, 8, rng)
    fill(mem, out, 8, rng)
    return dict(mem=mem, args=[pt, out, rng.choice([0, 1])])

UNITS = [
    dict(name='Effect_DancerPoint', entry=0x8002EFFC, source=EFX, ret=0, state=efx_state,
         stubs={'ApplyMatrixSV': (0x80045D7C, (('mem', 0x20), ('mem', 8), 32), m_apply_matrix_sv)}),
]
