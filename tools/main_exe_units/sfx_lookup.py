"""main_exe_diff units: the routines of src/main_executable_retail/sfx_lookup.c.
"""

from pathlib import Path
import unicorn.mips_const as R
ROOT = Path(__file__).resolve().parents[2]
SCRATCH = [R.UC_MIPS_REG_V1, R.UC_MIPS_REG_T0, R.UC_MIPS_REG_T1, R.UC_MIPS_REG_T2, R.UC_MIPS_REG_T3,
           R.UC_MIPS_REG_T4, R.UC_MIPS_REG_T5, R.UC_MIPS_REG_T6, R.UC_MIPS_REG_T7, R.UC_MIPS_REG_T8,
           R.UC_MIPS_REG_T9, R.UC_MIPS_REG_AT]

# ---- units -----------------------------------------------------------------------------------------------------
READABLE = ROOT / 'src/main_executable_retail'
SFX_TABLE, SFX_COUNT, SFX_SLOTS = 0x80080678, 0x8006EE98, 0x8006EEE8
SFX_IDS = [0x0F, 0x17, 0x18, 0x10B, 0x1000, 0x1003, 0x1007, 0x1008, 0x2E00, 0x2E07, 0x3100, 0x3101]


def sfx_state(rng, slot_arg=False):
    mem, add = [], None
    add = lambda a, v, n: mem.append((a, v, n))
    count = rng.choice([0, 1, 5, 40, 109, rng.randrange(0, 111)])
    add(SFX_COUNT, count, 4)
    for i in range(110):
        e = SFX_TABLE + 12 * i
        add(e, rng.randrange(0x10000), 2)                                  # vab
        add(e + 2, rng.randrange(0x80), 2)                                 # program
        add(e + 4, rng.choice(SFX_IDS + [0x2E00 + rng.randrange(8), rng.randrange(0x10000)]), 2)      # id
        add(e + 6, rng.randrange(0x10000), 2)                              # attr
        add(e + 8, rng.randrange(0x10000), 2)                              # pitch
        add(e + 10, rng.randrange(0x10000), 2)
    for s in range(24):
        add(SFX_SLOTS + 8 * s, rng.choice([0xFFFF, 0xFFFF, 0x8001, rng.randrange(0x10000)]), 2)
        add(SFX_SLOTS + 8 * s + 2, rng.randrange(1 << 48), 6)
    add(0x8006EFA8, rng.choice([0, 64, 127, rng.randrange(0x10000)]), 2)   # master volume
    add(0x80080BA0, rng.choice([0, 64, 127, rng.randrange(0x10000)]), 2)   # option volume
    add(0x80080676, rng.choice([0, 0, 1, 2, 0xFFFF, rng.randrange(0x10000)]), 2)   # g_SfxSide
    vol = lambda: rng.choice([0xFFFFFFFF, 0, 64, 127, rng.randrange(-200, 200) & 0xFFFFFFFF])
    args = [rng.choice(SFX_IDS + [0x1000 + rng.randrange(9), rng.randrange(0x10000)]), vol(), vol(),
            rng.choice([0xFFFFFFFF, 0x3C00, rng.randrange(0x10000)])]
    if slot_arg:                                                           # Sfx_PlayInSlot(slot, id, l, r, pitch)
        args = [rng.randrange(24)] + args
    return dict(mem=mem, args=args, rets={'SsUtKeyOnV': [rng.randrange(1 << 32) for _ in range(4)]},
                clobber=[rng.randrange(1 << 32) for _ in SCRATCH])


SSUTKEYONV = ('SsUtKeyOnV', (0x8003BD5C, (16,) * 8))

UNITS = [
    dict(name='Sfx_PlayInSlot', entry=0x8002D050, source=READABLE / 'sfx_lookup.c', ret=32,
         state=lambda rng: sfx_state(rng, True), stubs=dict([SSUTKEYONV])),
    dict(name='Sfx_Play', entry=0x8002D230, source=READABLE / 'sfx_lookup.c', ret=32, state=sfx_state,
         stubs=dict([SSUTKEYONV])),
]
