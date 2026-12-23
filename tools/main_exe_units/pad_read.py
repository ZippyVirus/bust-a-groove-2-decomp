"""main_exe_diff units: the routines of src/main_executable_retail/pad_read.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
XA, VOL, PAD, MC = RD / 'xa_track_map.c', RD / 'xa_volume_native.c', RD / 'pad_read.c', RD / 'memcard_save.c'


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- pads ------------------------------------------------------------------------------------------------------
def pad_common(rng, mem):
    for s in range(2):
        b = 0x8005FD70 + 0x22 * s
        fill(mem, b, 0x22, rng)
        mem.append((b, rng.choice([0, 0, 0, 0xFF, rng.randrange(256)]), 1))
        mem.append((b + 1, (rng.choice([4, 7, 4, 7, 5, 8, 0xF, rng.randrange(16)]) << 4) | rng.randrange(16), 1))
    fill(mem, 0x8005FD60, 16, rng)
    fill(mem, 0x80060700, 16, rng)
    for s in range(2):
        st = rng.choice([0x4000, 0x7000, 0x4000, 0x7000, 0x4001, 0x5000, 0x73FF, rng.randrange(0x10000)])
        mem.append((0x800606FC + 2 * s, st, 2))


def pad_read_state(rng):
    mem = []
    pad_common(rng, mem)
    fill(mem, 0x80150000, 16, rng)
    mem.append((0x8005E7B4, rng.choice([7, 13, 21, 39, 45, 53, 2, 5, rng.randrange(64), rng.randrange(1 << 32)]), 4))
    return dict(mem=mem, args=[rng.choice([0x8005FD60, 0x80060700, 0x80150000])])


def pad_sample_state(rng):
    mem = []
    pad_common(rng, mem)
    fill(mem, 0x8005FDB8, 0x940, rng)
    mem.append((0x800606F8, rng.choice([0, 1, 146, 147, 148, 200, 0xFFFFFFFF, rng.randrange(148)]), 4))
    return dict(mem=mem, args=[])


def pad_check_state(rng):
    mem = []
    pad_common(rng, mem)
    fill(mem, 0x80150000, 4, rng)
    mem.append((0x8005E6A4, rng.choice([2, 2, 1, 0, 3, rng.randrange(0x10000)]), 2))
    mem.append((0x8005FBB8, rng.choice([0, 1]), 1))
    mem.append((0x8001F7DE, rng.choice([2, 2, 0, 1, rng.randrange(256)]), 1))
    return dict(mem=mem, args=[0x80150000])

UNITS = [
    dict(name='Pad_Read', entry=0x80022940, source=PAD, ret=0, state=pad_read_state),
    dict(name='Pad_RecordSample', entry=0x800229FC, source=PAD, ret=0, state=pad_sample_state,
         stubs={'ControllerRemap_Sample': (0x8004EDCC, ())}),
    dict(name='Pad_ReadPressedCheckConnected', entry=0x80035554, source=PAD, ret=32, state=pad_check_state),
]
