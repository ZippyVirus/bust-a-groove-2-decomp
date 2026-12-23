"""main_exe_diff units: sound start-up, font set-up, card format (src/main_executable_retail/init_helpers.c).

Retail reconstruction of Sound_Init 8002CA9C, Font_Init 8001F8F0, MemCard_Format 800238EC. Every callee is a stub
recording its arguments (format records the 6-byte device name it receives); IsDfsMagic returns a scripted sequence
that ends in a non-zero value so the load loop ends.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/init_helpers.c'
STUBS = {'SsInit': (0x800394DC, ()), 'SsSetTickMode': (0x8003AD2C, (32,)), 'SsStart': (0x80039C1C, ()),
         'Archive_LoadEntry': (0x8001F6C0, (32, 32)), 'IsDfsMagic': (0x8001F86C, (32,)),
         'TimTable_DecompressUpload': (0x800302CC, (32, 32, 32)), 'MemCard_Ready': (0x800238C0, ()),
         'format': (0x8004B74C, (('mem', 6),)), 'MemCard_ClearEvents': (0x800236C8, ()),
         '_card_load': (0x8004B0EC, (32,)), 'MemCard_WaitEvent': (0x8002362C, ())}


def plain_state(rng):
    return dict(mem=[(0x8005F7A8, rng.randrange(1 << 96), 12)], args=[],
                rets={'IsDfsMagic': [0] * rng.randrange(4) + [rng.choice([1, 0x10, 0xFFFFFFFF])]})


def format_state(rng):
    return dict(mem=[(0x80052848, rng.randrange(1 << 40), 5)], args=[rng.choice([0, 1, 2, rng.randrange(1 << 32)])],
                rets={'MemCard_Ready': [rng.choice([0, 0, 1, 0xFFFFFFFF])], 'format': [rng.choice([1, 1, 0, 2])],
                      'MemCard_WaitEvent': [rng.choice([0, 0, 1, 2, 3])]})


UNITS = [
    dict(name='Sound_Init', entry=0x8002CA9C, source=SRC, ret=0, state=plain_state, stubs=STUBS),
    dict(name='Font_Init', entry=0x8001F8F0, source=SRC, ret=0, state=plain_state, stubs=STUBS),
    dict(name='MemCard_Format', entry=0x800238EC, source=SRC, ret=32, state=format_state, stubs=STUBS),
]
