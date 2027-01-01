"""main_exe_diff units: the clip tables (src/main_executable_retail/clip_list.c).

Retail reconstruction of ClipList_Append 800123E8, ClipList_BuildLengths 80012418 and ClipList_BuildEvents 80012490 on
random chains of up to 12 clips, empty ones included.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/clip_list.c'
CHAIN, TABLE, OUT, ACTOR = 0x80100000, 0x80140000, 0x80141000, 0x80142000
U32 = 0xFFFFFFFF


def chain_state(rng):
    mem, at = [(TABLE, rng.randrange(1 << 512), 64)], CHAIN
    for _ in range(rng.choice([0, 1, 2, 5, 12])):
        size = 4 * rng.randrange(1, 40)
        mem += [(at, size, 4), (at + 4, rng.randrange(1 << (8 * size)), size)]
        at += 4 + size
    mem.append((at, 0, 4))
    return dict(mem=mem, args=[CHAIN, TABLE])


def table_state(rng):
    n, at = rng.choice([0, 1, 2, 5, 12]), CHAIN
    mem = [(OUT, rng.randrange(1 << 512), 64), (ACTOR + 0x820, n, 4), (ACTOR + 0x824, TABLE, 4),
           (ACTOR + 0x828, OUT, 4)]
    for i in range(n):
        size = rng.choice([0, 4 * rng.randrange(2, 60)])
        mem += [(TABLE + 4 * i, at, 4), (at, size, 4), (at + 4, rng.randrange(1 << 32), 4)]
        if size:
            mem.append((at + size, rng.choice([0, 4, 0x10, -8, rng.randrange(1 << 20)]) & U32, 4))
        at += max(size, 8) + 8
    return n, mem


def lengths_state(rng):
    return dict(mem=table_state(rng)[1], args=[ACTOR])


def events_state(rng):
    n, mem = table_state(rng)
    return dict(mem=mem, args=[TABLE, OUT, n])


UNITS = [
    dict(name='ClipList_Append', entry=0x800123E8, source=SRC, ret=32, state=chain_state),
    dict(name='ClipList_BuildLengths', entry=0x80012418, source=SRC, ret=0, state=lengths_state),
    dict(name='ClipList_BuildEvents', entry=0x80012490, source=SRC, ret=0, state=events_state),
]
