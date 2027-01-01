"""main_exe_diff units: memory card start-up and probing (src/main_executable_retail/memcard_card.c).

Retail reconstruction of MemCard_WaitEvent 8002362C, MemCard_ClearEvents 800236C8, MemCard_Probe 80023814, MemCard_Ready
800238C0, MemCard_FileExists 80023978 and MemCard_Init 80023EE4. The BIOS and library calls are stubs; TestEvent answers
from a random script that always holds a 1, so every wait ends. The game's own callees run for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/memcard_card.c'
STUBS = {'TestEvent': (0x8004B68C, (32,)), 'OpenEvent': (0x8004B66C, (32, 32, 32, 32)),
         'EnableEvent': (0x8004B69C, (32,)), 'open': (0x8004B6FC, (('mem', 20), 32)), 'close': (0x8004B73C, (32,)),
         '_bu_init': (0x8004B0CC, ()), '_card_info': (0x8004B0DC, (32,)), '_card_load': (0x8004B0EC, (32,)),
         '_card_clear': (0x8004B0FC, (32,)), 'InitCARD': (0x8004B15C, (32,)), 'StartCARD': (0x8004B1EC, ())}


def card_state(rng):
    mem = [(0x800608E0 + 4 * k, rng.randrange(1 << 32), 4) for k in range(8)]
    mem.append((0x8005284A, rng.choice([0x30, 0x31, 0x58]), 1))
    seq = [rng.choice([0, 0, 0, 0, 1, 2, 0xFFFFFFFF]) for _ in range(rng.randrange(1, 40))] + [1]
    return dict(mem=mem, args=[rng.choice([0, 0, 1, 1, 2, 0xFFFFFFFF])],
                rets={'TestEvent': seq, 'open': [rng.choice([3, 0, 0xFFFFFFFF])],
                      'OpenEvent': [rng.randrange(1 << 32) for _ in range(8)]})


UNITS = [dict(name=n, entry=a, source=SRC, ret=r, state=card_state, stubs=STUBS) for n, a, r in (
    ('MemCard_WaitEvent', 0x8002362C, 32), ('MemCard_ClearEvents', 0x800236C8, 0), ('MemCard_Probe', 0x80023814, 32),
    ('MemCard_Ready', 0x800238C0, 32), ('MemCard_FileExists', 0x80023978, 32), ('MemCard_Init', 0x80023EE4, 0))]
