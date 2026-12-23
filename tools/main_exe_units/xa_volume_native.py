"""main_exe_diff units: the routines of src/main_executable_retail/xa_volume_native.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
XA, VOL, PAD, MC = RD / 'xa_track_map.c', RD / 'xa_volume_native.c', RD / 'pad_read.c', RD / 'memcard_save.c'

# Model state (free RAM, below the runner's stub slots at 80171000)
MODEL_RAM = 0x8016C000
SCRIPT = MODEL_RAM            # per model: counter word, then 63 scripted words (MODEL_RAM + 0x100 * slot)
LOG = 0x8016E000              # CdControlB log: count word, then 8-byte entries {com, param bytes}


def script(mem, slot, values):
    base = SCRIPT + 0x100 * slot
    mem.append((base, 0, 4))
    for i in range(63):
        mem.append((base + 4 + 4 * i, values[i % len(values)] & 0xFFFFFFFF, 4))


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- XA --------------------------------------------------------------------------------------------------------
XA_POS_RETAIL, XA_POS_CE = 0x8008A338, 0x80038988
XA_TRACK, XA_LOOP, XA_CLOCK = 0x8008A350, 0x8008A348, 0x8008A354
STAGE_HANDLER, BASE_CHAR0 = 0x80052F44, 0x80052684


def cd_script(rng, mem):
    # never all zero: the ReadS / SeekL loops retry until the drive takes the command
    script(mem, 0, [rng.choice([1, 1, 0, rng.randrange(1, 1 << 32)]) for _ in range(rng.choice([1, 3, 7]))] + [1])
    mem.append((LOG, 0, 4))


def xa_common(rng, mem):
    fill(mem, XA_POS_RETAIL, 16, rng)
    fill(mem, XA_POS_CE, 112, rng)
    mem.append((XA_TRACK, rng.choice([0xFFFF, 0xFFFF, 0xFFFF, 0, 5, rng.randrange(0x10000)]), 2))
    fill(mem, 0x8008A34C, 4, rng)
    fill(mem, XA_CLOCK, 8, rng)
    fill(mem, 0x8008A35C, 2, rng)
    mem.append((XA_LOOP, rng.randrange(0x10000), 2))
    mem.append((STAGE_HANDLER, rng.choice([0x801DB6B8, 0x801DB214, 0x801DB214, rng.randrange(1 << 32)]), 4))
    mem.append((BASE_CHAR0, rng.choice([0, 0, 3, 19, rng.randrange(256)]), 1))
    cd_script(rng, mem)


def vol_state(rng):
    mem = []
    xa_common(rng, mem)
    fill(mem, 0x80056BC8, 32, rng)
    fill(mem, 0x80048E70, 224, rng)
    fill(mem, 0x8008A332, 1, rng)
    return dict(mem=mem, args=[rng.choice([0, 0x10, 0x110, 0x1D, 0xEF, rng.randrange(256), rng.randrange(1 << 32)])])


MIX = ('Xa_ApplyCdMixVolume', (0x800359A0, (32,)))

UNITS = [
    dict(name='Xa_ApplyTrackVolume', entry=0x80035BE0, source=VOL, ret=0, state=vol_state, stubs=dict([MIX])),
]
