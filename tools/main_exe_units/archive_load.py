"""main_exe_diff units: the routines of src/main_executable_retail/archive_load.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
FREE = 0x80150000            # free RAM for fabricated records: 0x80150000..0x8016FFFF


def _M_rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _M_wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _M_rand(rng, n):
    return rng.getrandbits(8 * n)


# ---- Archive_OpenToc 8001F454 / Archive_StartRead 8001F5E8 (readable/archive_load.c) --------------------------------
# libcd and the BIOS strcat are stubs; memset (the path's initialiser, which GCC 12 expands in place) is modelled but
# not compared. Modelled: strcat does its work (the path is then recorded as 80 bytes at each call); CdSearchFile writes the next scripted 24-byte CdlFILE record and returns the next scripted
# value (NULL, -1 or a pointer); CdRead writes the scripted directory (6144 bytes: up to 767 rows) into its buffer,
# with that attempt's scripted first word (garbage, or "DF2_"); CdReadSync returns a scripted sequence (> 0 polls, 0
# done, < 0 error); CdIntToPos writes a function of its sector into the CdlLOC it is given. Counters and scripts sit
# in FREE + 0x2000.. (compared RAM). IsDf2Magic 8001F8B4 and Memcpy_Fast 8001F038 run natively.
_M_AR = FREE + 0x2000           # +0 counters, +0x40 search returns (8 words), +0x60 magic words (8), +0x80 CdlFILE
_M_AR_DATA = FREE + 0x3000      # 6144 bytes: the directory sectors CdRead delivers
_M_AR_TOC = FREE + 0x5000       # Archive_StartRead: a retail TOC (g_ArchiveToc)


def _M_ctr(uc, k):
    n = struct.unpack('<I', _M_rd(uc, _M_AR + 4 * k, 4))[0]
    _M_wr(uc, _M_AR + 4 * k, struct.pack('<I', n + 1))
    return n


def _M_memset(uc, regs):
    _M_wr(uc, regs[0], bytes([regs[1] & 0xFF]) * regs[2])
    return regs[0]


def _M_strcat(uc, regs):
    d = _M_rd(uc, regs[0], 256)
    s = _M_rd(uc, regs[1], 64)
    d0, s0 = d.index(0), s.index(0)
    _M_wr(uc, regs[0] + d0, s[:s0 + 1])
    return regs[0]


def _M_search(uc, regs):
    n = _M_ctr(uc, 0) % 8
    _M_wr(uc, regs[0], _M_rd(uc, _M_AR + 0x80 + 24 * n, 24))
    v = struct.unpack('<I', _M_rd(uc, _M_AR + 0x40 + 4 * n, 4))[0]
    return regs[0] if v == 1 else v


def _M_cdread(uc, regs):
    n = _M_ctr(uc, 1) % 8
    _M_wr(uc, regs[1], _M_rd(uc, _M_AR_DATA, min(regs[0], 3) * 2048))
    _M_wr(uc, regs[1], _M_rd(uc, _M_AR + 0x60 + 4 * n, 4))
    return 1


def _M_inttopos(uc, regs):
    i = regs[0] & 0xFFFFFFFF
    _M_wr(uc, regs[1], bytes([i & 0xFF, (i >> 8) & 0xFF, (i >> 16) & 0xFF, (i * 7) & 0xFF]))
    return regs[1]


_M_AR_STUBS = {
    '_memset': (0x8004B5CC, (), _M_memset),
    'strcat': (0x8004B55C, (('mem', 80), 'str'), _M_strcat),
    'CdSearchFile': (0x80040FCC, (32, ('mem', 80)), _M_search),
    'CdControl': (0x80043F5C, (8, ('mem', 4), 32)),
    'CdRead': (0x80044A6C, (32, 32, 32), _M_cdread),
    'CdReadSync': (0x80044C08, (32, 32)),
    'CdPosToInt': (0x80040F4C, (32,)),
    'CdIntToPos': (0x80043E0C, (32, 32), _M_inttopos),
}


def _M_dir_bytes(rng, count):
    rows = b''.join(struct.pack('<II', rng.choice([rng.randrange(1 << 20) << 11, _M_rand(rng, 4)]),
                                rng.choice([0, 1, 15, 16, 0x7FF, 0x800, 0x801, rng.randrange(0x100000),
                                            _M_rand(rng, 4)])) for _ in range(767))
    return b'DF2_' + struct.pack('<I', count) + rows[:6144 - 8]


def _M_toc_state(rng):
    count = rng.choice([0, 1, 501, 567, 568, 569, 600, 767, rng.randrange(1000), _M_rand(rng, 4)])
    mem = [(_M_AR, 0, 0x40)]
    attempts = rng.choice([1, 1, 2, 3])
    rets = [rng.choice([0, 0xFFFFFFFF]) for _ in range(rng.choice([0, 0, 1, 2]))] + [1]
    rets = (rets * 8)[:8]
    mem.append((_M_AR + 0x40, int.from_bytes(b''.join(struct.pack('<I', v) for v in rets), 'little'), 32))
    magic = [0x5F324644 if k >= attempts - 1 else rng.choice([_M_rand(rng, 4), 0x5F494244]) for k in range(8)]
    mem.append((_M_AR + 0x60, int.from_bytes(b''.join(struct.pack('<I', v) for v in magic), 'little'), 32))
    mem.append((_M_AR + 0x80, _M_rand(rng, 24 * 8), 24 * 8))
    mem.append((_M_AR_DATA, int.from_bytes(_M_dir_bytes(rng, count), 'little'), 6144))
    name = rng.choice([b'bust2.bin', b'BUST2.BIN', b'Bu{t2`z.b', bytes(rng.randrange(1, 256) for _ in range(9))]) + b'\0'
    mem.append((_M_AR + 0x200, int.from_bytes(name, 'little'), len(name)))
    for a, n in ((0x8005E7D8, 24), (0x8005E7F0, 4)):                 # the old record and pointer: overwritten
        mem.append((a, _M_rand(rng, n), n))
    sync = rng.choice([[0], [2, 1, 0], [1, 0xFFFFFFFF, 0], [3, 0], [0xFFFFFFFF, 0]])
    return dict(mem=mem, args=[_M_AR + 0x200], rets={'CdReadSync': sync, 'CdPosToInt': [_M_rand(rng, 4)]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])


def _M_read_state(rng):
    mem = [(_M_AR_TOC, int.from_bytes(_M_dir_bytes(rng, 501), 'little'), 6144), (0x8005E7F0, _M_AR_TOC, 4),
           (0x8005E7D8, _M_rand(rng, 4), 4)]
    entry = rng.choice([0, 1, 49, 200, 500, rng.randrange(568)])
    return dict(mem=mem, args=[entry, rng.choice([FREE + 0x8000, 0x800DDF98, _M_rand(rng, 4)])],
                rets={'CdPosToInt': [rng.choice([0, 22, rng.randrange(1 << 18), _M_rand(rng, 4)])]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])

UNITS = [
    dict(name='Archive_OpenToc', entry=0x8001F454, source=READABLE / 'archive_load.c', ret=32, state=_M_toc_state,
         stubs=_M_AR_STUBS),
    dict(name='Archive_StartRead', entry=0x8001F5E8, source=READABLE / 'archive_load.c', ret=32, state=_M_read_state,
         stubs=dict(_M_AR_STUBS, CdRead=(0x80044A6C, (32, 32, 32)))),
]
