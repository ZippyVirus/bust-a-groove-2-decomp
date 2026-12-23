"""main_exe_diff units: opening and rewinding a clip's streams (src/main_executable_retail/clip_stream.c).

Retail reconstruction of Clip_Open 800124E4 and Clip_Rewind 80012654; no callees. Random clips: data offset, channel
count 0..16, slot map bytes mostly 0..29 (some up to 40: retail writes past the 31 slots then, into the RAM after the
state, which is compared too), stream lengths 0..60 (below 4 the pointer steps backwards, as in retail).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/clip_stream.c'
CLIP, STATE = 0x80120000, 0x80140000


def open_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    add(CLIP, rng.randrange(1 << (8 * 0x2000)), 0x2000)
    off = rng.choice([0x20, 0x40, 0x100])
    nch = rng.choice([0, 1, 5, 16, rng.randrange(17)])
    add(CLIP, off, 4)
    add(CLIP + 7, nch, 1)
    for c in range(nch):
        add(CLIP + 8 + c, rng.choice([rng.randrange(30), rng.randrange(30), rng.randrange(41)]), 1)
    p = CLIP + off + 4
    for _ in range(3 * (1 + nch)):
        length = rng.choice([4, 8, 20, 60, rng.randrange(61)])
        add(p, length, 2)
        p += length
    add(STATE, rng.randrange(1 << (8 * 0x700)), 0x700)
    return dict(mem=mem, args=[CLIP, rng.randrange(1 << 32), STATE])


def rewind_state(rng):
    return dict(mem=[(STATE, rng.randrange(1 << (8 * 0x500)), 0x500)], args=[STATE])


UNITS = [
    dict(name='Clip_Open', entry=0x800124E4, source=SRC, ret=0, state=open_state),
    dict(name='Clip_Rewind', entry=0x80012654, source=SRC, ret=0, state=rewind_state),
]
