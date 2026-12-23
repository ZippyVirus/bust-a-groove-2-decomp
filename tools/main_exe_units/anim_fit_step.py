"""main_exe_diff units: timing the step to a clip's next key (src/main_executable_retail/anim_fit_step.c).

Retail reconstruction of Clip_NextKey 8002A9CC and Anim_FitStep 8002AA5C. No stubs. Retail traps (break 7) on a zero
divisor, so the state generator simulates the routine and draws again until no divisor is zero (frame counts >= 1 and
a non-zero tick span); everything else (key words with zeros, frames past the end, hold set, wrap-around products) is
random.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/anim_fit_step.c'
ACTOR, TABLE, CLIPS, LENGTHS, CTRL, OUT = 0x80100000, 0x80120000, 0x80121000, 0x80122000, 0x80130000, 0x80131000
M = 0xFFFFFFFF


def _clips(rng, add):
    add(ACTOR, rng.randrange(1 << (8 * 0x1560)), 0x1560)
    add(ACTOR + 0x82C, TABLE, 4)
    add(ACTOR + 0x828, LENGTHS, 4)
    cid = rng.randrange(8)
    add(ACTOR + 0x154C, cid, 4)
    clips = []
    for k in range(8):
        n = rng.choice([1, 2, 5, 20, rng.randrange(1, 60)])
        keys = [rng.choice([0, 0, 0, rng.randrange(1, 0x10000)]) for _ in range(n)]
        hdr = CLIPS + 0x100 * k
        add(hdr, rng.randrange(1 << 48), 6)
        add(hdr + 2, n, 2)
        for i, v in enumerate(keys):
            add(hdr + 6 + 2 * i, v, 2)
        add(TABLE + 4 * k, hdr, 4)
        length = rng.choice([0, 1, rng.randrange(0x10000)])
        add(LENGTHS + 2 * k, length, 2)
        clips.append((n, keys, length))
    return cid, clips


def _next(n, keys, length, frm):
    while True:
        if not (frm < ((n - 1) & M)):
            return n, (length - 1) & M
        v = keys[frm]
        frm += 1
        if v:
            return frm, v


def next_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    cid, clips = _clips(rng, add)
    n = clips[cid][0]
    add(OUT, rng.randrange(1 << 32), 4)
    return dict(mem=mem, args=[ACTOR, rng.choice([0, 1, n - 1, n, n + 3, rng.randrange(n + 1)]) & 0xFF, OUT])


def fit_state(rng):
    while True:
        mem = []
        add = lambda a, v, n: mem.append((a, v, n))
        cid, clips = _clips(rng, add)
        n, keys, length = clips[cid]
        frm = rng.choice([0, 1, n - 1, n, rng.randrange(n + 1)]) & 0xFF
        hold = rng.choice([0, 0, 1, 0x80])
        dur = rng.choice([600, 1, rng.randrange(1, 5000), rng.randrange(1 << 32)])
        nxt = n if hold else _next(n, keys, length, frm)[0]
        ticks = ((((dur * nxt) & M) // n) - (((dur * frm) & M) // n)) & M
        if ticks == 0:
            continue
        add(CTRL, rng.randrange(1 << (8 * 0x28)), 0x28)
        add(CTRL, ACTOR, 4)
        add(CTRL + 0xA, frm, 1)
        add(CTRL + 0xB, hold, 1)
        add(CTRL + 0x1C, dur, 4)
        return dict(mem=mem, args=[CTRL])


UNITS = [
    dict(name='Clip_NextKey', entry=0x8002A9CC, source=SRC, ret=32, state=next_state),
    dict(name='Anim_FitStep', entry=0x8002AA5C, source=SRC, ret=32, state=fit_state),
]
