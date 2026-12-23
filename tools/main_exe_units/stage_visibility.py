"""main_exe_diff units: the routines of src/main_executable_retail/stage_visibility.c.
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


# ---- Exe_FrameUpdateB 8002F1EC (readable/stage_visibility.c) ----------------------------------------------------------
# A fabricated stage record (n <= 0x60 objects, the root chain as long as the count) at FREE + 0x8000. The PRE / POST
# step tables (80052F44 / 80052F78, 13 kinds) are filled with distinct fake steps (stubs); kind 0's PRE step is
# Hamm's DRAW wrapper 801DB6B8 (a stub too) a third of the time, with its call word at 801DB704 right or wrong. GTE / draw calls are stubs: RotTransPers writes
# sxy = (vx, vy), flag = -1 when vz bit 14 is set, and returns otz = vz & 0x1FFF (sometimes in 0x60..0x105F).
_M_ST = FREE + 0x8000
_M_ST_PRE, _M_ST_POST = FREE + 0x7800, FREE + 0x7A00


def _M_st_rtp(uc, regs):
    vx, vy, vz = struct.unpack('<3h', _M_rd(uc, regs[0], 6))
    _M_wr(uc, regs[1], struct.pack('<hh', vx, vy))
    _M_wr(uc, regs[2], struct.pack('<i', vz * 3))
    _M_wr(uc, regs[3], struct.pack('<i', -1 if vz & 0x4000 else 0))
    return vz & 0x1FFF


_M_ST_STUBS = {
    'Stage_BeginFrame': (0x8002FC80, (32,)), 'SetBackColor': (0x8004603C, (32, 32, 32)),
    'SetColorMatrix': (0x80045FAC, (32,)), 'SetRotMatrix': (0x80045F4C, (32,)), 'SetTransMatrix': (0x80045FDC, (32,)),
    'RotTransPers': (0x800460AC, (('mem', 6), 0, 0, 0), _M_st_rtp),
    'Stage_SetObjectMatrix': (0x80013430, (32, 32, 32)), 'Stage_DrawNodeList': (0x80029F04, (32, 32, 32)),
    'HammStage_Draw': (0x801DB6B8, ()),
}


def _M_st_state(rng):
    s = _M_ST
    kind = rng.choice([0, 0, 0, 5, 5, 6, 6, 12, 12] + list(range(13)))
    n = rng.choice([0, 1, 3, 5, 8, 12, 30, 0x60, rng.randrange(0x61)])
    mem = [(s, _M_rand(rng, 0x100), 0x100), (s, kind, 1), (s + 1, n, 1)]
    bufs = dict(counts=s + 0x200, vis=s + 0x300, l16=s + 0x400, l8=s + 0x800, mats=s + 0x1000, recs=s + 0x2000)
    mem += [(s + 8, bufs['counts'], 4), (s + 0xC, bufs['vis'], 4), (s + 0x10, bufs['l16'], 4),
            (s + 0x14, bufs['l8'], 4), (s + 0x28, bufs['mats'], 4), (s + 0x30, bufs['recs'], 4)]
    mem.append((bufs['counts'], _M_rand(rng, 0x60), 0x60))
    mem.append((bufs['vis'], _M_rand(rng, 0x60), 0x60))
    mats = bytearray(_M_rand(rng, 32 * 0x60).to_bytes(32 * 0x60, 'little'))
    for i in range(0x60):
        vz = rng.choice([rng.randrange(0x60, 0x1060), rng.randrange(0x60, 0x1060), rng.randrange(0x60),
                         rng.randrange(0x1060, 0x2000), rng.randrange(0x10000)])
        if rng.random() < 0.2:
            vz |= 0x4000
        vx, vy = rng.randrange(-0x1800, 0x1800), rng.randrange(-0x1800, 0x1800)
        otz = vz & 0x1FFF
        if otz and rng.random() < 0.5:                       # on the range tests' edges
            r = (0x240000 if kind == 5 else 0xC0000) // otz
            vx = rng.choice([-r, -r + 1, r + 0x1FF, r + 0x200, vx])
            vy = rng.choice([-r, -r + 1, r + 0xEF, r + 0xF0, vy])
        struct.pack_into('<hxxhxxh', mats, i * 32 + 0x14, max(-0x8000, min(0x7FFF, vx)), max(-0x8000, min(0x7FFF, vy)),
                         vz - 0x10000 if vz >= 0x8000 else vz)
    mem.append((bufs['mats'], int.from_bytes(mats, 'little'), len(mats)))
    objs = FREE + 0xA000
    chain = n if rng.random() < 0.9 else rng.randrange(n + 1)
    mem.append((s + 0x20, objs if chain else 0, 4))
    for i in range(chain):
        mem.append((objs + 0xA0 * i + 0x9C, objs + 0xA0 * (i + 1) if i + 1 < chain else 0, 4))
    for k in range(13):
        mem.append((0x80052F44 + 4 * k, _M_ST_PRE + 16 * k, 4))
        mem.append((0x80052F78 + 4 * k, _M_ST_POST + 16 * k, 4))
    if rng.random() < 0.35:
        mem.append((0x80052F44, 0x801DB6B8, 4))
    mem.append((0x801DB704, 0x0C078859 if rng.random() < 0.7 else _M_rand(rng, 4), 4))
    mem.append((0x801E67D8, rng.choice([0, 0, 1, 0x80, rng.randrange(256)]), 1))
    mem.append((0x801E53C7, rng.choice([0, 0, 1, rng.randrange(256)]), 1))
    mem.append((0x8008A2C8, s, 4))
    mem.append((0x80060CB8, _M_rand(rng, 4), 4))
    return dict(mem=mem, args=[], rets={'Stage_DrawNodeList': [rng.randrange(40) for _ in range(7)]},
                clobber=[_M_rand(rng, 4) for _ in range(12)])


_M_ST_STUBS.update({f'StagePre_{k:02d}': (_M_ST_PRE + 16 * k, ()) for k in range(13)})
_M_ST_STUBS.update({f'StagePost_{k:02d}': (_M_ST_POST + 16 * k, ()) for k in range(13)})

UNITS = [
    dict(name='Exe_FrameUpdateB', entry=0x8002F1EC, source=READABLE / 'stage_visibility.c', ret=0, state=_M_st_state,
         stubs=_M_ST_STUBS),
]
