"""main_exe_diff units: the routines of src/main_executable_retail/fever_load_step.c.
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


# ---- Fever_LoadStep 800313EC (readable/fever_load_step.c) -------------------------------------------------------------
# The read, the poll and the list builders are stubs (scripted poll results and counts); Archive_GetChild writes a
# child pointer (package + 0x100 * (child + 1)) through its out argument; the BIOS memcpy copies (at most 0x2000
# bytes); IsDfsMagic runs natively on the package's scripted first word. States give costumes 0..5
# and rows 20 (0x14).
_M_FV_ACT, _M_FV_COMP, _M_FV_PKG, _M_FV_CUR = FREE + 0xC000, FREE + 0xD000, FREE + 0xE000, FREE + 0x10000
_M_FV_OLDLIST, _M_FV_SHARED, _M_FV_CAMS = FREE + 0x14000, FREE + 0x15000, FREE + 0x15100


def _M_fv_child(uc, regs):
    _M_wr(uc, regs[2], struct.pack('<I', (regs[0] + 0x100 * (regs[1] + 1)) & 0xFFFFFFFF))
    return 0x40


def _M_fv_memcpy(uc, regs):
    n = min(regs[2], 0x2000)
    _M_wr(uc, regs[0], _M_rd(uc, regs[1], n))
    return regs[0]


def _M_fv_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    poll = rng.choice([0, 0, 1, 1, 1])
    st = rng.choice([0, 1, 1, 1, 2, rng.randrange(256)])
    add(_M_FV_ACT, _M_rand(rng, 0x830), 0x830)
    add(_M_FV_ACT + 4, rng.choice([5, 0, rng.randrange(18)]), 1)
    add(_M_FV_ACT + 5, rng.choice([0, 1, 0, 1, 2, 3]), 1)
    add(_M_FV_ACT + 6, rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(256)]), 1)
    count = rng.choice([0, 1, 10, 60, 125, 126, rng.randrange(127)])
    add(_M_FV_ACT + 0x820, count, 4)
    add(_M_FV_ACT + 0x824, _M_FV_OLDLIST, 4)
    add(_M_FV_OLDLIST, _M_rand(rng, 0x200), 0x200)
    add(_M_FV_COMP, _M_rand(rng, 0x830), 0x830)
    side = _M_FV_ACT + 5
    for s in range(4):
        add(0x80060E30 + 8 * s, _M_rand(rng, 4), 4)
        add(0x80060E34 + 8 * s, rng.choice([0, _M_FV_COMP]), 4)
    add(0x8008A2D0, st, 1)
    add(0x8008A2D4, _M_FV_PKG, 4)
    add(0x8008A30C, rng.choice([_M_FV_CUR, _M_FV_CUR + 4]), 4)
    add(0x8008A31C, _M_FV_ACT, 4)
    add(0x8005FBB0, rng.choice([1, 2, 1, 2, rng.randrange(1, 3)]), 1)
    for i in range(18):                                    # rows: 20 often
        add(0x80056704 + 4 * i, rng.choice([0x14, 0x14, rng.randrange(500)]), 2)
        add(0x80056706 + 4 * i, rng.choice([0x14, rng.randrange(500)]), 2)
    pkg = rng.choice([b'DFS_', b'DFS_', b'DFS_', b'DBI_'])
    for base in (_M_FV_PKG, _M_FV_CUR + 0x5BC, _M_FV_CUR + 0x5C0):
        add(base, int.from_bytes(pkg, 'little'), 4)
    add(_M_FV_SHARED, rng.choice([0, 3, 40, rng.randrange(200)]), 4)
    add(_M_FV_SHARED + 4, _M_FV_CAMS, 4)
    add(_M_FV_CAMS, _M_rand(rng, 0x400), 0x400)
    add(0x8005E668, _M_FV_SHARED, 4)
    return dict(mem=mem, args=[poll], rets={'Archive_PollRead': [rng.choice([0, 0, 1, 3, 0xFFFFFFFF, 0xFFFFFFFE])],
                                            'ClipList_Append': [rng.randrange(40)],
                                            'Records_IndexPointers': [rng.randrange(40)]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])

UNITS = [
    dict(name='Fever_LoadStep', entry=0x800313EC, source=READABLE / 'fever_load_step.c', ret=32, state=_M_fv_state,
         stubs={'Archive_StartRead': (0x8001F5E8, (16, 32)), 'Archive_PollRead': (0x8001F69C, ()), 'Archive_GetChild': (0x8001F8CC, (32, 32, 0), _M_fv_child), 'Memcpy_Bios': (0x8004B5BC, (32, 32, 32), _M_fv_memcpy), 'ClipList_Append': (0x800123E8, (32, 32)), 'ClipList_BuildLengths': (0x80012418, (32,)), 'ClipList_BuildEvents': (0x80012490, (32, 32, 32)), 'Records_IndexPointers': (0x800140EC, (32, 32))}),
]
