"""main_exe_diff units: the routines of src/main_executable_retail/xa_track_map.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
XA, VOL, PAD, MC = RD / 'xa_track_map.c', RD / 'xa_volume_native.c', RD / 'pad_read.c', RD / 'memcard_save.c'

# Model state (free RAM, below the runner's stub slots at 80171000)
MODEL_RAM = 0x8016C000
SCRIPT = MODEL_RAM            # per model: counter word, then 63 scripted words (MODEL_RAM + 0x100 * slot)
LOG = 0x8016E000              # CdControlB log: count word, then 8-byte entries {com, param bytes}
W = lambda uc, a: int.from_bytes(uc.mem_read(a & 0x1FFFFFFF, 4), 'little')
PUT = lambda uc, a, v: uc.mem_write(a & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))


def scripted(uc, slot):
    """The next word of model `slot`'s script (63 words, cycled); the counter lives in RAM."""
    base = SCRIPT + 0x100 * slot
    n = W(uc, base)
    PUT(uc, base, n + 1)
    return W(uc, base + 4 + 4 * (n % 63))


def script(mem, slot, values):
    base = SCRIPT + 0x100 * slot
    mem.append((base, 0, 4))
    for i in range(63):
        mem.append((base + 4 + 4 * i, values[i % len(values)] & 0xFFFFFFFF, 4))


def m_cdcontrolb(uc, regs):
    """CdControlB(com, param, result): log com and its parameter bytes (Setfilter 2, Setmode 1, ReadS / SeekL 4)."""
    com, p = regs[0] & 0xFF, regs[1]
    n = {0x0D: 2, 0x0E: 1, 0x1B: 4, 0x15: 4}.get(com, 0)
    k = W(uc, LOG)
    PUT(uc, LOG, k + 1)
    data = bytes([com]) + (bytes(uc.mem_read(p & 0x1FFFFFFF, n)) if n else b'')
    uc.mem_write((LOG + 4 + 8 * (k % 200)) & 0x1FFFFFFF, data.ljust(8, b'\0'))
    return scripted(uc, 0)


def m_cdsearchfile(uc, regs):
    """CdSearchFile(fp, name): the script word's low 2 bits pick 0 / -1 / found; found writes the CdlLOC."""
    v = scripted(uc, 1)
    if (v & 3) == 1:
        return 0
    if (v & 3) == 2:
        return 0xFFFFFFFF
    uc.mem_write(regs[0] & 0x1FFFFFFF, struct.pack('<I', v))
    return regs[0]


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- XA --------------------------------------------------------------------------------------------------------
XA_POS_RETAIL, XA_POS_CE = 0x8008A338, 0x80038988
XA_TRACK, XA_LOOP, XA_CLOCK = 0x8008A350, 0x8008A348, 0x8008A354
STAGE_HANDLER, BASE_CHAR0 = 0x80052F44, 0x80052684
CD = {'CdControl': (0x80043F5C, (32, 32, 32)),
      'CdControlB': (0x800441CC, (32, 32, 32), m_cdcontrolb)}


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


def xa_track(rng):
    return rng.choice([0, 0x10, 0x1C, 7, 4, 5, 2, 0x1D, rng.randrange(32), rng.randrange(32), rng.randrange(224),
                       31, 32, 223, 224, 255, 0x100 | rng.randrange(224), 0x116, rng.randrange(-3, 300), -1, -9]) & 0xFFFFFFFF


def xa_play_state(rng):
    mem = []
    xa_common(rng, mem)
    return dict(mem=mem, args=[xa_track(rng), rng.choice([0, 1, 3, rng.randrange(1 << 32)])],
                rets={'Song_Pick': [rng.choice([0, 2, 18, 214, 0x1C, 0xFF, rng.randrange(300)])
                                    for _ in range(3)]})


def xa_seek_state(rng):
    mem = []
    xa_common(rng, mem)
    return dict(mem=mem, args=[xa_track(rng)])


def xa_init_state(rng):
    mem = []
    xa_common(rng, mem)
    fill(mem, 0x8008A332, 1, rng)
    found = lambda: (rng.randrange(1 << 30) << 2)              # low bits 0: found, the word is the CdlLOC
    script(mem, 1, [rng.choice([found(), found(), found() | 1, found() | 2]) for _ in range(40)] + [found()])
    return dict(mem=mem, args=[], rets={'CdInit': rng.choice([[1], [0, 1], [0, 0, 0, 7]])})


def xa_update_state(rng):
    mem = []
    xa_common(rng, mem)
    mem.append((XA_TRACK, rng.choice([0xFFFF, rng.randrange(32), rng.randrange(224), rng.randrange(32)]), 2))
    mem.append((XA_CLOCK, rng.choice([0, 59, 60, 61, 3600, rng.randrange(-100000, 100000), rng.randrange(20000)])
                & 0xFFFFFFFF, 4))
    for base, n in ((0x80056B88, 32), (0x80048CB0, 224)):
        for i in range(n):
            mem.append((base + 2 * i, rng.choice([0, 1, 60, 61, rng.randrange(400), 0xFFFF]), 2))
    left = rng.choice([0, 0, 1, 2, 30, 255, rng.randrange(256)])
    mem.append((0x8008A331, left, 1))
    mem.append((0x8008A330, rng.randrange(1, 256) if left else rng.randrange(256), 1))   # no divide by zero
    return dict(mem=mem, args=[rng.choice([0, 1, 1, 2, rng.randrange(1 << 32)])],
                rets={'Song_Pick': [rng.choice([0, 2, 18, 214, 0x1C, 0xFF, rng.randrange(300)])]})


MIX = ('Xa_ApplyCdMixVolume', (0x800359A0, (32,)))

UNITS = [
    dict(name='Xa_Init', entry=0x8003564C, source=XA, ret=32, state=xa_init_state,
         stubs={'CdInit': (0x80040DFC, ()), 'CdSearchFile': (0x80040FCC, (32, ('mem', 18)), m_cdsearchfile), 'Xa_Stop': (0x800356F8, ()), MIX[0]: MIX[1]}),
    dict(name='Xa_Play', entry=0x80035760, source=XA, ret=32, state=xa_play_state,
         stubs={**CD, 'Xa_ApplyTrackVolume': (0x80035BE0, (32,)), 'Song_Pick': (0x8004BEB4, (32,))}),
    dict(name='Xa_SeekFile', entry=0x80035930, source=XA, ret=0, state=xa_seek_state, stubs=dict(CD)),
    dict(name='Xa_Update', entry=0x80035AA8, source=XA, ret=0, state=xa_update_state,
         stubs={**CD, 'Xa_ResumeTrack': (0x800359F8, ()), 'Xa_StopNow': (0x800358C8, ()), MIX[0]: MIX[1], 'Xa_ApplyTrackVolume': (0x80035BE0, (32,)), 'Song_Pick': (0x8004BEB4, (32,))}),
]
