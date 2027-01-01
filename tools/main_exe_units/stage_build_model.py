"""main_exe_diff units: the routines of src/main_executable_retail/stage_build_model.c.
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
# libcd and the BIOS string calls are stubs. Modelled: memset / strcat do their work (the path is then recorded as
# 80 bytes at each call); CdSearchFile writes the next scripted 24-byte CdlFILE record and returns the next scripted
# value (NULL, -1 or a pointer); CdRead writes the scripted directory (6144 bytes: up to 767 rows) into its buffer,
# with that attempt's scripted first word (garbage, or "DF2_"); CdReadSync returns a scripted sequence (> 0 polls, 0
# done, < 0 error); CdIntToPos writes a function of its sector into the CdlLOC it is given. Counters and scripts sit
# in FREE + 0x2000.. (compared RAM). IsDf2Magic 8001F8B4 and Memcpy_Fast 8001F038 run natively.
_M_AR = FREE + 0x2000           # +0 counters, +0x40 search returns (8 words), +0x60 magic words (8), +0x80 CdlFILE


def _M_ctr(uc, k):
    n = struct.unpack('<I', _M_rd(uc, _M_AR + 4 * k, 4))[0]
    _M_wr(uc, _M_AR + 4 * k, struct.pack('<I', n + 1))
    return n


# ---- Stage_BuildModel 80031740 (readable/stage_build_model.c) ---------------------------------------------------------
# A fabricated package (8 children of 0x200 bytes; each child's first word, the model's node count, is 1..40) and a
# random arena. Archive_GetChild points its out argument at the child and returns the next scripted size; the copies
# (Memcpy_Fast) and Copy32Bytes run natively. Model_BuildNodes writes a root chain (NEXT +0x9C) through the node array
# with a scripted step and returns a cursor; the other builders are stubs returning a deterministic function of their
# cursor, the counters scripted counts.
_M_SB_PKG, _M_SB_DEST, _M_SB_SIZES = FREE + 0x18000, FREE + 0x19000, FREE + 0x18F00


def _M_sb_child(uc, regs):
    k = _M_ctr(uc, 8) % 8                      # counter word at _M_AR + 0x20
    _M_wr(uc, regs[2], struct.pack('<I', (_M_SB_PKG + 0x200 * (regs[1] & 7)) & 0xFFFFFFFF))
    return struct.unpack('<I', _M_rd(uc, _M_SB_SIZES + 4 * k, 4))[0]


def _M_sb_nodes(uc, regs):
    n = struct.unpack('<I', _M_rd(uc, regs[0], 4))[0]
    step = 1 + _M_rd(uc, regs[0] + 4, 1)[0] % 3
    k = 0
    while k < n:
        nxt = k + step
        _M_wr(uc, regs[1] + 0xB0 * k + 0x9C, struct.pack('<I', regs[1] + 0xB0 * nxt if nxt < n else 0))
        k = nxt
    return (regs[1] + 0x40 * n + 0x10) & 0xFFFFFFFF


_M_SB_STUBS = {
    'Archive_GetChild': (0x8001F8CC, (32, 32, 0), _M_sb_child),
    'Model_BuildNodes': (0x80022170, (32, 32), _M_sb_nodes),
    'Model_LoadNode': (0x80022290, (32, 32, 32), lambda uc, r: (r[1] + 0x24 + (r[0] & 0xFF)) & 0xFFFFFFFF),
    'Stage_CountNodes': (0x80029FE4, (32,)),
    'Model_NodeMatrix': (0x80022578, (32, 32), lambda uc, r: (r[1] + 0x20) & 0xFFFFFFFF),
    'Records_IndexPointers': (0x800140EC, (32, 32)), 'ClipList_Append': (0x800123E8, (32, 32)),
    'Stage_CopyClipLengths': (0x800316EC, (32,)), 'ClipList_BuildEvents': (0x80012490, (32, 32, 32)),
    'Model_BindTextures': (0x8002254C, (32, 32, 32, 32), lambda uc, r: (r[2] + 8 + 4 * r[3]) & 0xFFFFFFFF),
}


def _M_sb_state(rng):
    mem = [(_M_AR, 0, 0x40)]
    pkg = bytearray(_M_rand(rng, 0x1000).to_bytes(0x1000, 'little'))
    for c in range(8):
        struct.pack_into('<I', pkg, 0x200 * c, rng.choice([1, 2, 5, 12, 30, 40, rng.randrange(1, 41)]))
    mem.append((_M_SB_PKG, int.from_bytes(pkg, 'little'), 0x1000))
    sizes = [rng.choice([4, 8, 0x13, 0x100, 0x1FF, 0x200, rng.randrange(4, 0x200)]) for _ in range(8)]
    mem.append((_M_SB_SIZES, int.from_bytes(b''.join(struct.pack('<I', s) for s in sizes), 'little'), 32))
    mem.append((_M_SB_DEST, _M_rand(rng, 0x6000), 0x6000))
    kind = rng.choice([1, 2, 1, 2, 0, 5, 11, rng.randrange(13), rng.randrange(13) | rng.choice([0, 0x100, 0x10000])])
    out = rng.choice([0x8008A2C8, FREE + 0x18FF0])
    return dict(mem=mem, args=[kind, _M_SB_DEST, out, _M_SB_PKG, rng.randrange(6)],
                rets={'Stage_CountNodes': [rng.randrange(256) for _ in range(5)],
                      'Records_IndexPointers': [rng.randrange(30)], 'ClipList_Append': [rng.randrange(60)]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])

UNITS = [
    dict(name='Stage_BuildModel', entry=0x80031740, source=READABLE / 'stage_build_model.c', ret=32,
         state=_M_sb_state, stubs=_M_SB_STUBS),
]
