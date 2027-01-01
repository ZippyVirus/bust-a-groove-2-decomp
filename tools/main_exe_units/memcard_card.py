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


# ---- MemCard_CountBlocks: the directory lies ready in RAM; the two BIOS calls only say whether there is one more file ----
FILES, FILE_COUNT = 0x80150000, 0x80160000


def m_file(arg):
    def model(uc, regs):
        count = int.from_bytes(uc.mem_read(FILE_COUNT & 0x1FFFFFFF, 4), 'little')
        return regs[arg] if (regs[arg] - FILES) // 0x28 < count else 0
    return model


FILE_STUBS = {'firstfile': (0x8004B8FC, (32, 32), m_file(1)), 'nextfile': (0x8004B75C, (32,), m_file(0))}


def count_state(rng):
    mem = [(FILE_COUNT, rng.choice([0, 1, 2, 15, rng.randrange(16)]), 4)]
    size = lambda: rng.choice([0, 1, 0x2000, 0x2001, 0x1E000, rng.randrange(0x20000), rng.randrange(1 << 32)])
    mem += [(FILES + 0x28 * k + 0x18, size(), 4) for k in range(16)]
    return dict(mem=mem, args=[0x80170000, FILES])


UNITS = [dict(name=n, entry=a, source=SRC, ret=r, state=card_state, stubs=STUBS) for n, a, r in (
    ('MemCard_WaitEvent', 0x8002362C, 32), ('MemCard_ClearEvents', 0x800236C8, 0), ('MemCard_Probe', 0x80023814, 32),
    ('MemCard_Ready', 0x800238C0, 32), ('MemCard_FileExists', 0x80023978, 32), ('MemCard_Init', 0x80023EE4, 0))]
UNITS += [
    dict(name='MemCard_CountBlocks', entry=0x800240AC, source=SRC, ret=32, state=count_state, stubs=FILE_STUBS),
]
