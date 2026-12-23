"""main_exe_diff units: the routines of src/main_executable_retail/libapi_pad_patch.c.
"""

from pathlib import Path
import unicorn.mips_const as R
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
CAMP, EFX, LIBP = RD / 'campaign_new_run.c', RD / 'effect_dancer_point.c', RD / 'libapi_pad_patch.c'
B0_TABLE = 0x80150000


def m_b0(uc, regs):
    """The BIOS B0 vector: B(57h) GetB0Table returns the table (another function number is a difference)."""
    return B0_TABLE if uc.reg_read(R.UC_MIPS_REG_T1) == 0x57 else 0xDEAD0000 | uc.reg_read(R.UC_MIPS_REG_T1)


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- the old LIBAPI pad patches / Song_Pick --------------------------------------------------------------------
SONG_KEYS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 16, 179, 193, 200]


def patch_state(rng):
    mem = []
    fill(mem, B0_TABLE, 0x200, rng)
    mem.append((B0_TABLE + 0x16C, 0x80151000, 4))
    fill(mem, 0x80151000 + 0x580, 0x100, rng)
    fill(mem, 0x80151000 + 0x620, 0x40, rng)
    fill(mem, 0x8008F418, 0x14, rng)
    return dict(mem=mem, args=[rng.choice(SONG_KEYS + [12, 13, 0xFF, 0x100, rng.randrange(1 << 32)])],
                rets={'rand': [rng.randrange(1 << 32) for _ in range(2)],
                      'FlushCache': [rng.randrange(1 << 32)], 'EnterCriticalSection': [1],
                      'ExitCriticalSection': [1]})


LIBP_STUBS = {'EnterCriticalSection': (0x8004B6DC, ()), 'ExitCriticalSection': (0x8004B6EC, ()),
              'FlushCache': (0x8004B60C, ()), 'B0': (0xB0, (), m_b0), 'rand': (0x8004B5DC, ())}

UNITS = [
    dict(name='_patch_pad', entry=0x8004BEB4, source=LIBP, ret=0, state=patch_state, stubs=LIBP_STUBS),
    dict(name='_remove_ChgclrPAD', entry=0x8004BF2C, source=LIBP, ret=0, state=patch_state, stubs=LIBP_STUBS),
]
