"""main_exe_diff units: the routines of src/main_executable_retail/scene_install.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/scene_install.c'

ARCHIVE, SPRITES, ACTORS, ARENA = 0x80150000, 0x80154000, 0x80160000, 0x80168000
P1_PACKAGE, P2_PACKAGE = 0x800DDF98, 0x80110000
STAGE_OBJECT = 0x8016C000


def word(uc, a):
    return struct.unpack('<I', bytes(uc.mem_read(a & 0x1FFFFFFF, 4)))[0]


def m_copy(uc, regs):
    """Memcpy_Fast(dst, src, n) -> dst + n"""
    n = regs[2] & 0xFFFF
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, n)))
    return regs[0] + n


def m_load(uc, regs):
    """Actor_LoadModelPackage(packed, side, mem, slots, ...): slots[0] = an actor; slots[1] = a companion for odd ids"""
    side = regs[1] & 1
    first, second = ACTORS + 0x4000 * side, ACTORS + 0x4000 * side + 0x2000
    uc.mem_write(regs[3] & 0x1FFFFFFF, struct.pack('<II', first, second if regs[0] & 1 else 0))
    return 0x2468 + regs[0]


def m_stage(uc, regs):
    """Stage_BuildModel(stage, arena, &object, ...): the object's address, and the bytes used"""
    uc.mem_write(regs[2] & 0x1FFFFFFF, struct.pack('<I', STAGE_OBJECT))
    return 0x1230 + regs[0]


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


def archive(rng, first=None):
    n = 8
    body, table = b'', b''
    for i in range(n):
        size = rng.choice([8, 12, 13, 32, 64])
        table += struct.pack('<II', 8 + 8 * n + len(body), size)
        child = bytearray(rng.randrange(256) for _ in range(size))
        child[4:8] = struct.pack('<I', rng.choice([6, 7, 9, 12, 15]))      # group count x 3 of a sound child
        body += bytes(child) + bytes(-size % 4)
    return (ARCHIVE, int.from_bytes(b'DFS_' + struct.pack('<I', n) + table + body, 'little'), 8 + 8 * n + len(body))


def sprites(mem, rng):
    names = SPRITES + 0x3000
    mem.append((names, int.from_bytes(b'A\0\0\0\0\0\0\0', 'little'), 8))
    for row in list(range(38)) + ['shared']:
        t = 0x800561DC if row == 'shared' else SPRITES + 0x140 * row
        k = rng.choice([0, 1]) if row == 'shared' else rng.choice([0, 1, 2, 3, 4, 5])
        for r in range(k + 1):
            fill(mem, t + 0x30 * r, 0x30, rng)
            mem.append((t + 0x30 * r, names + (0 if r < k else 1), 4))
        if row != 'shared':
            mem.append((0x800548CC + 4 * row, t, 4))
    fill(mem, 0x8005653C, 0x40, rng)                                      # both position tables
    fill(mem, 0x8005657C, 0x60, rng)                                      # the three matrices


def players(mem, rng):
    mem.append((0x8008A318, rng.choice([0xFF, 0, 3, 0x23, 0x12, 0x2B, rng.randrange(256)]), 1))
    mem.append((0x8008A319, rng.choice([0xFF, 0, 3, 0x23, 0x12, 0x12, 0x2B, rng.randrange(256)]), 1))


def base_state(rng):
    mem = [archive(rng)]
    sprites(mem, rng)
    players(mem, rng)
    mem.append((0x8005E6A4, rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFFFF]), 2))
    mem.append((0x8005FBB8, rng.choice([0, 1]), 1))
    mem.append((0x8008A308, rng.randrange(15), 1))
    mem.append((0x8008A310, P1_PACKAGE, 4))
    mem.append((0x8008A314, P2_PACKAGE, 4))
    mem.append((0x8008A304, ARENA, 4))
    mem.append((0x8008A2CC, ARENA + 0x800, 4))
    mem.append((0x8008A2F0, ARCHIVE + 0x48 + 0, 4))
    mem.append((0x8008A2F4, ARENA + 0x400, 4))
    mem.append((ARENA + 0x404, rng.choice([3, 5, 6, 9]), 4))
    mem.append((0x8008A2F8, P2_PACKAGE + 0x70000, 4))
    mem.append((0x8008A2FC, rnd(rng, 2), 2))
    for k, a in enumerate((0, 0x2000, 0x4000, 0x6000)):
        mem.append((0x80060E30 + 4 * k, 0 if k & 1 and rng.random() < .5 else ACTORS + a, 4))
        fill(mem, ACTORS + a, 0x10, rng)
        fill(mem, ACTORS + a + 0x1550, 0x60, rng)
    fill(mem, 0x80060E40, 8, rng)
    fill(mem, STAGE_OBJECT + 0x50, 0x50, rng)
    return mem


def state(args, rets):
    def make(rng):
        return dict(mem=base_state(rng), args=args(rng), rets={k: v(rng) for k, v in rets.items()})
    return make


def some(rng):
    return [rng.randrange(1, 4), rng.randrange(4, 6)]


LOAD = {'Actor_LoadModelPackage': (0x80030A4C, (8, 32, 32, 32, 32, 32), m_load), 'Actor_ResetMotion': (0x80019D18, (32,)),
        'Sound_OpenBankGroup': (0x8002CDF4, (32, 32))}
INSTALL = {'TimTable_DecompressUpload': (0x800302CC, (32, 32, 32)), 'Overlay_Install': (0x8001F7E0, (32, 32)),
           'Memcpy_Fast': (0x8001F038, (32, 32, 32), m_copy)}


def build_args(rng):
    return [ARCHIVE, rng.choice([0, 1, 2, 3, 300384, 358316, rng.randrange(400000)])]


UNITS = [
    dict(name='Scene_InstallP2Overlay', entry=0x80032508, source=SRC, ret=0,
         state=state(lambda r: [ARCHIVE], {'TimTable_DecompressUpload': some}), stubs=INSTALL),
    dict(name='Stage_Install', entry=0x800326F8, source=SRC, ret=0,
         state=state(lambda r: [ARCHIVE], {'TimTable_DecompressUpload': some, 'rand': lambda r: [r.randrange(0x8000)],
                                           'Sound_OpenBankGroup': lambda r: [r.randrange(8) for _ in range(4)]}),
         stubs={**INSTALL, 'Sound_OpenBankGroup': (0x8002CDF4, (32, 32)), 'rand': (0x8004B5DC, ()),
                'Stage_BuildModel': (0x80031740, (32, 32, 32, 32, 32), m_stage)}),
    dict(name='Scene_AllocStageWork', entry=0x800329B4, source=SRC, ret=0,
         state=state(lambda r: [], {'Match_ClearStageWork': lambda r: [r.randrange(0x2000)]}),
         stubs={'Match_ClearStageWork': (0x80031DE0, (32,))}),
    dict(name='Scene_BuildP1', entry=0x80032AC0, source=SRC, ret=0, state=state(build_args, {}), stubs=LOAD),
    dict(name='Scene_BuildP2', entry=0x80032D34, source=SRC, ret=0, state=state(build_args, {}), stubs=LOAD),
    dict(name='Scene_InstallShared', entry=0x80032FBC, source=SRC, ret=0,
         state=state(lambda r: [ARCHIVE], {'TimTable_DecompressUpload': some}),
         stubs={**INSTALL, 'Sound_OpenBankGroup': (0x8002CDF4, (32, 32))}),
    dict(name='Scene_ClearMissingSide', entry=0x800330B4, source=SRC, ret=0, state=state(lambda r: [], {}), stubs={}),
]
