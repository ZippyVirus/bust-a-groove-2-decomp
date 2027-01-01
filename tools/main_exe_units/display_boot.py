"""main_exe_diff units: boot state, frame callbacks and display set-up (src/main_executable_retail/display_boot.c).

Retail reconstruction of Game_ResetToBoot 8001EBE8, Game_VSyncCallback 8001ED0C, Game_DrawSyncCallback 8001ED54, Display_SetSize
8001ED78, Display_Init 8001EDAC and Vram_ClearAll 8001EEAC. Library calls, the archive and the sound banks are stubs; the archive's
magic test fails a generated number of times, and Archive_GetChild writes a generated pointer.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/display_boot.c'
CHILDREN = 0x8016F000           # the pointers Archive_GetChild hands out, by child index


def get_child(uc, regs):
    uc.mem_write(regs[2] & 0x1FFFFFFF, bytes(uc.mem_read((CHILDREN + 4 * (regs[1] & 3)) & 0x1FFFFFFF, 4)))
    return 0x1000 + regs[1]


STUBS = {
    'Sound_CloseBanksFrom': (0x8002CE88, (32,)), 'Archive_LoadEntry': (0x8001F6C0, (32, 32)), 'IsDfsMagic': (0x8001F86C, (32,)),
    'Archive_GetChild': (0x8001F8CC, (32, 32, 32), get_child), 'Sound_OpenBankGroup': (0x8002CDF4, (32, 32)),
    'Frame_ResetGraphics': (0x8002CA20, ()), 'Pad_Read': (0x80022940, (32,)), 'PadHistory_Record': (0x800229FC, ()),
    'Timer_Get32': (0x800227EC, ()), 'SetDefDispEnv': (0x8004ACBC, (32,) * 5), 'SetDefDrawEnv': (0x8004ABFC, (32,) * 5),
    'PutDispEnv': (0x800487B8, (('mem', 0x14),)), 'PutDrawEnv': (0x800485EC, (('mem', 0x5C),)), 'SetDispMask': (0x80047EF0, (32,)),
    'ClearImage': (0x8004810C, (('mem', 8), 8, 8, 8)), 'DrawSync': (0x80047F88, (32,)),
}


def state(rng):
    return dict(mem=[(0x8008A354, rng.choice([0, 0x7FFFFFFF, 0xFFFFFFFF, rng.randrange(1 << 32)]), 4)],
                bytes=[(0x8005E680, rng.randbytes(0x180)), (0x8005F7C8, rng.randbytes(8)), (CHILDREN, rng.randbytes(16))],
                args=[rng.choice([0, 320, 512, 0x7FFF, 0xFFFF, rng.randrange(1 << 32)]), rng.choice([0, 240, rng.randrange(1 << 32)])],
                rets={'IsDfsMagic': [0] * rng.randrange(4) + [rng.choice([1, 0xFFFFFFFF])], 'Timer_Get32': [rng.randrange(1 << 32)]})


UNITS = [dict(name=name, entry=entry, source=SRC, ret=0, state=state, stubs=STUBS) for name, entry in (
    ('Game_ResetToBoot', 0x8001EBE8), ('Game_VSyncCallback', 0x8001ED0C), ('Game_DrawSyncCallback', 0x8001ED54),
    ('Display_SetSize', 0x8001ED78), ('Display_Init', 0x8001EDAC), ('Vram_ClearAll', 0x8001EEAC))]
