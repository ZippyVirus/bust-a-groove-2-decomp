"""main_exe_diff units: the stage's event queue (src/main_executable_retail/stage_events.c).

Retail reconstruction of StageEvent_Reset 8002F528, StageEvent_QueueRequests 8002F6B0 and StageEvent_Update 8002FC80. No
callee is stubbed (Update runs QueueRequests for real on both sides). The cue counts, times and hold times come from the
executable's own tables, for the 12 stage kinds they cover. The states favour the branches that matter: each
combination of waiting requests, each pattern of free slots, cue times just before and after the beat, and a queue that
is ready to move up.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/stage_events.c'
STAGE = 0x80177000
SLOTS, END, START, FIRST, LAST, REQUEST, OBJECT = (0x8008A2A8, 0x8008A2B4, 0x8008A2B8, 0x8008A2BC, 0x8008A2C0,
                                                   0x8008A2C4, 0x8008A2C8)
FLAGS = (0x8005FB46, 0x8005FB64, 0x8005FBBF, 0x8005FBC4, 0x8005FBC5, 0x8005FC00, 0x8005FC03, 0x8005FC14, 0x8005FC82,
         0x8005FC93, 0x8005FCA0)


def events_state(rng, ready=False):
    mem = []
    add = lambda a, v, n: mem.append((a, v & ((1 << (8 * n)) - 1), n))
    for a in FLAGS:
        add(a, rng.choice([0, 1, 0xFF, rng.randrange(256)]), 1)
    add(STAGE, rng.randrange(12), 1)
    add(OBJECT, STAGE, 4)
    beat = rng.randrange(0, 4000)
    add(0x8005FBB4, beat, 4)
    add(START, beat - rng.choice([0, 1, 4, 8, 16, 17, 32, 64, 200, rng.randrange(-4, 100)]), 4)
    add(END, rng.choice([-1, beat, beat - rng.randrange(0, 80)]), 4)
    add(0x8005E4BC, rng.choice([-1, 0, 5, 19, 20, 21, 3000]), 4)
    add(0x8005E525, rng.choice([0, 0, 0, 1, 2]), 1)
    counts = [rng.randrange(1, 5) for _ in range(3)]
    first = [0, counts[0], counts[0] + counts[1]]
    last = [first[i] + counts[i] - 1 for i in range(3)]
    for i in range(3):
        add(FIRST + i, first[i], 1)
        add(LAST + i, last[i], 1)
        add(REQUEST + i, rng.choice([0, 0, 1, 1, 1, 2]), 1)
        used = rng.random() < 0.5
        k = rng.randrange(3)
        cue = lambda: rng.choice([-1, first[k], last[k], rng.randrange(first[k], last[k] + 1)])
        add(SLOTS + 4 * i, cue() if used else -1, 1)
        add(SLOTS + 4 * i + 1, cue() if used else -1, 1)
        add(SLOTS + 4 * i + 2, k if used else -1, 1)
        add(SLOTS + 4 * i + 3, rng.choice([1, 1, 1, 0]) if used else -1, 1)
    add(0x8005FBBF, rng.choice([1, 2]), 1)
    add(0x8005FC93, rng.choice([0, 0, 1, 1, 2]), 1)
    add(0x8005FCA0, rng.choice([0, 0, 1, 1, 2]), 1)
    if ready:                                       # slot 0 has published its last cue and has held long enough
        k = rng.randrange(3)
        add(SLOTS, -1, 1)
        add(SLOTS + 1, -1, 1)
        add(SLOTS + 2, k, 1)
        add(SLOTS + 3, 1, 1)
        add(0x8005FB46, last[k], 1)
        add(END, beat - rng.choice([0, 2, 50, 500, 2000]), 4)
        add(0x8005E4BC, rng.choice([0, 10, 19, 20, -1]), 4)
    return dict(mem=mem, args=[STAGE])


def update_state(rng):
    return events_state(rng, rng.random() < 0.5)


UNITS = [
    dict(name='StageEvent_Reset', entry=0x8002F528, source=SRC, ret=0, state=events_state),
    dict(name='StageEvent_QueueRequests', entry=0x8002F6B0, source=SRC, ret=0, state=events_state),
    dict(name='StageEvent_Update', entry=0x8002FC80, source=SRC, ret=0, state=update_state),
]
