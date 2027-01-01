"""main_exe_diff units: small helpers around BUST2.BIN (src/main_executable_retail/archive_files.c).

Retail reconstruction of 8001F038 and 8001F69C..8001F8CC. The drive and the BIOS are stubs that record what they are asked; the
conversions between a sector number and minutes:seconds:sectors (CdPosToInt, CdIntToPos) run for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/archive_files.c'
FROM, TO, TOC, NAME = 0x80100000, 0x80110000, 0x80120000, 0x80130000
MAGICS = [int.from_bytes(m, 'little') for m in (b'DFS_', b'DBI_', b'DF2_', b'BPE_')]


def m_search(uc, regs):
    """CdSearchFile: fills the CdlFILE (24 bytes) with a place made from the name; the name's first byte 0 = no such file."""
    name = bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, 24))
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes((b * 7 + i) & 0xFF for i, b in enumerate(name)))
    return regs[0] if name[0] else 0


def m_memcpy(uc, regs):
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, regs[2])) if regs[2] else b'')
    return regs[0]


STUBS = {'memcpy': (0x8004B5BC, (32, 32, 32), m_memcpy), 'CdReadSync': (0x80044C08, (32, 32)),
         'CdControl': (0x80043F5C, (8, ('mem', 4), 32)), 'CdSearchFile': (0x80040FCC, (32, 32), m_search),
         'DrawSync': (0x80047F88, (32,)), 'EnterCriticalSection': (0x8004B6DC, ()), 'FlushCache': (0x8004B60C, ()),
         'ExitCriticalSection': (0x8004B6EC, ())}


def copy_state(rng):
    at = lambda base: base + 4 * rng.randrange(8) + rng.choice([0, 0, 0, 1, 2, 3])
    return dict(mem=[], bytes=[(FROM, rng.randbytes(0x200)), (TO, rng.randbytes(0x200))],
                args=[at(TO), at(FROM), rng.choice([0, 1, 2, 3, 4, 5, 8, 31, 256, rng.randrange(300)])])


def seek_state(rng):
    bcd = lambda n: n // 10 << 4 | n % 10
    loc = bytes([bcd(rng.randrange(2, 74)), bcd(rng.randrange(60)), bcd(rng.randrange(75)), rng.randrange(256)])
    entry = rng.randrange(40)
    return dict(mem=[(0x8005E7F0, TOC, 4), (TOC + 8 + 8 * entry, rng.choice([0, 0x800, rng.randrange(0x10000000)]), 4)],
                bytes=[(0x8005E7D8, loc)], args=[entry])


def name_state(rng):
    return dict(mem=[], bytes=[(NAME, bytes([rng.choice([0, 0x5C, 0x41])]) + rng.randbytes(23))], args=[NAME])


def install_state(rng):
    size, empty = rng.choice([0, 4, 0x40, rng.randrange(0x200)]), rng.choice([0, 1, 7, rng.randrange(0x100)])
    data = b''.join(v.to_bytes(4, 'little') for v in (MAGICS[1], size, empty)) + rng.randbytes(0x200)
    return dict(mem=[], bytes=[(FROM, data), (TO, rng.randbytes(0x400))], args=[FROM, TO])


def magic_state(rng):
    word = rng.choice(MAGICS + [rng.randrange(1 << 32), rng.choice(MAGICS) ^ 1 << rng.randrange(32)])
    return dict(mem=[(FROM, word, 4)], args=[FROM])


def poll_state(rng):
    return dict(mem=[], args=[], rets={'CdReadSync': [rng.choice([0, 5, 0xFFFFFFFF, rng.randrange(1 << 32)])]})


def unit(name, entry, ret, state):
    return dict(name=name, entry=entry, source=SRC, ret=ret, state=state, stubs=STUBS)


UNITS = [
    unit('Memcpy_Fast', 0x8001F038, 32, copy_state),
    unit('Archive_PollRead', 0x8001F69C, 32, poll_state),
    unit('Archive_SeekEntry', 0x8001F720, 0, seek_state),
    unit('func_8001F7A0', 0x8001F7A0, 0, lambda rng: dict(mem=[], args=[])),
    unit('Cd_SeekFile', 0x8001F7A8, 0, name_state),
    unit('Overlay_Install', 0x8001F7E0, 0, install_state),
    unit('IsDfsMagic', 0x8001F86C, 32, magic_state),
    unit('IsDbiMagic', 0x8001F884, 32, magic_state),
    unit('IsDf2Magic', 0x8001F8B4, 32, magic_state),
]
