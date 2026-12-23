"""main_exe_diff units: controller start-up and vibration (src/main_executable_retail/pad_vibration.c).

Retail reconstruction of the vanilla USA routines Pad_Init 80022838, Pad_SendActuator 80022AB4 and Pad_SetVibration
80022BE4. The libpad / BIOS calls are stubs that record their arguments and return scripted values (identical on both
sides); calls inside the component run for real on both sides.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/pad_vibration.c'

BUFFERS, RING, RING_INDEX, MATCH = 0x8005FD70, 0x8005FDB8, 0x800606F8, 0x80060700
ACT, FRAMES, OPTION = 0x8005FD48, 0x8005FD38, 0x8004F666
LIBPAD = {
    'bzero': (0x8004B5AC, (32, 32)),
    'PadInitDirect': (0x8004C42C, (32, 32)),
    'PadStartCom': (0x8004C31C, ()),
    'PadInfoMode': (0x8004C21C, (32, 32, 32)),
    'PadGetState': (0x8004C14C, (32,)),
    'PadSetAct': (0x8004BF9C, (32, 32, 32)),
    'PadSetActAlign': (0x8004BFDC, (32, 32)),
    'VSync': (0x8004010C, (32,)),
}


def _pads(rng, add):
    for side in range(2):
        add(BUFFERS + 0x22 * side, rng.randrange(1 << (8 * 0x22)), 0x22)
        add(BUFFERS + 0x22 * side, rng.choice([0, 0, 0, 0xFF, 1]), 1)       # status: 0 = controller answered
    add(ACT, rng.randrange(1 << (8 * 0x18)), 0x18)
    for k in range(8):
        add(ACT + 3 * k + 2, rng.choice([0, 0, 1, rng.randrange(256)]), 1)   # registered flags
    for side in range(2):
        add(FRAMES + 4 * side, rng.choice([0, 0, 1, 2, 30, 0xFFFFFFFF, rng.randrange(1 << 32)]), 4)
    add(OPTION, rng.choice([0, 1, 1, 0xFF, rng.randrange(256)]), 1)


def _rets(rng):
    return {'PadInfoMode': [rng.choice([0, 0, 1, 7, rng.randrange(1 << 32)]) for _ in range(4)],
            'PadGetState': [rng.choice([0, 1, 2, 2, 3, 4, 5, 6, 6, 7]) for _ in range(4)],
            'PadSetActAlign': [rng.choice([0, 1, 1, rng.randrange(1 << 32)]) for _ in range(4)],
            'VSync': [rng.randrange(1 << 32)], 'bzero': [rng.randrange(1 << 32)]}


def init_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _pads(rng, add)
    add(RING, rng.randrange(1 << (8 * 0x940)), 0x940)
    add(RING_INDEX, rng.randrange(1 << 32), 4)
    add(MATCH, rng.randrange(1 << 128), 16)
    return dict(mem=mem, args=[], rets=_rets(rng))


def send_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _pads(rng, add)
    port = rng.choice([0, 0, 0x10, 0x10, 1, 2, 3, 0x11, 0x13])
    motor = lambda: rng.choice([0, 1, 0x40, 0xFF, rng.randrange(1 << 32)])
    return dict(mem=mem, args=[port, motor(), motor()], rets=_rets(rng))


def set_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _pads(rng, add)
    mode = rng.choice([0, 0, 0, -1, -5, 1, 2, 0x7FFFFFFF, rng.randrange(1 << 32)])
    port = rng.choice([0, 0, 1, 0x10, rng.randrange(1 << 32)])
    return dict(mem=mem, args=[mode & 0xFFFFFFFF, port, rng.choice([0, 1, 20, 60, rng.randrange(1 << 32)])],
                rets=_rets(rng))


UNITS = [
    dict(name='Pad_Init', entry=0x80022838, source=SRC, ret=0, state=init_state, stubs=LIBPAD),
    dict(name='Pad_SendActuator', entry=0x80022AB4, source=SRC, ret=32, state=send_state, stubs=LIBPAD),
    dict(name='Pad_SetVibration', entry=0x80022BE4, source=SRC, ret=0, state=set_state, stubs=LIBPAD),
]
