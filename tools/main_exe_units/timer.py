"""main_exe_diff units: the profiling timer (src/main_executable_retail/timer.c).

Retail reconstruction of Timer_Init 80022758, Timer_Reset 800227C4, Timer_Get32 800227EC and Timer_OnOverflow 8002281C.
The BIOS calls are stubs. OpenEvent's fourth argument, the handler, is not compared: it is the address of
Timer_OnOverflow, which differs between the retail code and the test copy (the byte match covers it).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/timer.c'
STUBS = {'OpenEvent': (0x8004B66C, (32, 32, 32)), 'EnableEvent': (0x8004B69C, (32,)),
         'EnterCriticalSection': (0x8004B6DC, ()), 'ExitCriticalSection': (0x8004B6EC, ()),
         'SetRCnt': (0x8004B78C, (32, 32, 32)), 'GetRCnt': (0x8004B828, (32,)),
         'StartRCnt': (0x8004B860, (32,)), 'ResetRCnt': (0x8004B8C4, (32,))}


def timer_state(rng):
    high = rng.choice([0, 1, 2, 0x7FFF, 0xFFFF, rng.randrange(1 << 32)])
    return dict(mem=[(0x8005FD30, high, 4)], args=[],
                rets={'GetRCnt': [rng.choice([0, 0xFFFF, 0x1234, rng.randrange(1 << 16)])],
                      'OpenEvent': [rng.randrange(1 << 32)]})


UNITS = [
    dict(name='Timer_Init', entry=0x80022758, source=SRC, ret=0, state=timer_state, stubs=STUBS),
    dict(name='Timer_Reset', entry=0x800227C4, source=SRC, ret=0, state=timer_state, stubs=STUBS),
    dict(name='Timer_Get32', entry=0x800227EC, source=SRC, ret=32, state=timer_state, stubs=STUBS),
    dict(name='Timer_OnOverflow', entry=0x8002281C, source=SRC, ret=0, state=timer_state, stubs=STUBS),
]
