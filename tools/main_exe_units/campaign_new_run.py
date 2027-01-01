"""main_exe_diff units: the routines of src/main_executable_retail/campaign_new_run.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
CAMP, EFX, LIBP = RD / 'campaign_new_run.c', RD / 'effect_dancer_point.c', RD / 'libapi_pad_patch.c'


def m_copy(uc, regs):
    """Memcpy_Fast(dst, src, n) -> dst + n"""
    n = regs[2] & 0xFFFF
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, n)))
    return regs[0] + n


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- campaign --------------------------------------------------------------------------------------------------
def campaign_state(rng):
    mem = []
    for a, n in ((0x8005FB4C, 8), (0x8005FB56, 2), (0x8005FB61, 1), (0x8005FB71, 1), (0x8005FB78, 17),
                 (0x8005FB90, 8), (0x8005FBA4, 4), (0x8005FBBC, 3), (0x8005FBD8, 1), (0x8005FC7C, 1),
                 (0x800526AC, 68), (0x8002EF8A, 68)):
        fill(mem, a, n, rng)
    rets = {'rand': [rng.choice([0, 1, 2, 3, 7, 0x7FFF, rng.randrange(0x8000), rng.randrange(-50, 0) & 0xFFFFFFFF])]}
    return dict(mem=mem, args=[], rets=rets)


ARCHIVE, SPRITES, POS, DATA_DST = 0x80150000, 0x80154000, 0x80158000, 0x8015A000


def map_state(rng):
    mem = []
    n = 8
    body, table = b'', b''
    for i in range(n):
        size = rng.choice([0, 4, 8, 13, 32, 64])
        table += struct.pack('<II', 8 + 8 * n + len(body), size)
        body += bytes(rng.randrange(256) for _ in range(size)) + bytes(-size % 4)
    data = b'DFS_' + struct.pack('<I', n) + table + body
    mem.append((ARCHIVE, int.from_bytes(data, 'little'), len(data)))
    # 38 sprite tables (one per CharTexSlots row): 0x30-byte records, name pointer first, "" ends
    names = SPRITES + 0x3000
    mem.append((names, int.from_bytes(b'A\0\0\0\0\0\0\0', 'little'), 8))
    for row in range(38):
        t = SPRITES + 0x140 * row
        k = rng.choice([0, 1, 2, 3, 6])
        for r in range(k + 1):
            fill(mem, t + 0x30 * r, 0x30, rng)
            mem.append((t + 0x30 * r, names + (0 if r < k else 1), 4))
        mem.append((0x800548CC + 4 * row, t, 4))
    fill(mem, 0x8005653C, 8 * 8, rng)
    fill(mem, 0x8005623C, 0x30, rng)
    for k in range(2):
        mem.append((0x8008A318 + k, rng.choice([0xFF, 0, 3, 0x23, 19, 0x40, rng.randrange(256)]), 1))
    mem.append((0x8008A304, DATA_DST, 4))
    fill(mem, 0x8008A2F0, 8, rng)
    fill(mem, DATA_DST, 0x50, rng)
    return dict(mem=mem, args=[ARCHIVE], rets={'TimTable_DecompressUpload': [rng.randrange(1, 6) for _ in range(2)]})


def defaults_state(rng):
    return dict(mem=[], bytes=[(0x8005FB40, rng.randbytes(0xC0))], args=[])


UNITS = [
    dict(name='Campaign_InitNewRun', entry=0x8001FE24, source=CAMP, ret=0, state=campaign_state,
         stubs={'rand': (0x8004B5DC, ())}),
    dict(name='CampaignMap_Load', entry=0x8003235C, source=CAMP, ret=0, state=map_state,
         stubs={'TimTable_DecompressUpload': (0x800302CC, (32, 32, 32)), 'Dbi_Install': (0x8001F7E0, (32, 32)), 'Sound_OpenBankGroup': (0x8002CDF4, (32, 32)), 'Memcpy_Fast': (0x8001F038, (32, 32, 32), m_copy)}),
]
UNITS += [
    dict(name='Players_SetDefaults', entry=0x8001FEF4, source=CAMP, ret=0, state=defaults_state),
]
