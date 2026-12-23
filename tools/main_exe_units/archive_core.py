"""main_exe_diff units: archive, decompression and TIM-table helpers (src/main_executable_retail/archive_core.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
ACTOR_SRC, ARCH_SRC, MC_SRC = READABLE / 'actor_core.c', READABLE / 'archive_core.c', READABLE / 'memcard_retry.c'
FREE = 0x80150000            # fabricated records: 0x80150000..0x8016FFFF


def _clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


def gte_regs(rng):
    """Random GTE control and data registers (the routines here read none of them; the trace compares the file)."""
    c = [(r, rng.randrange(1 << 32)) for r in range(31)]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(gte_c=c, gte_d=d)


# ==== archive_core.c ===================================================================================================
def shared_state(rng):
    mem = [(0x8005E668, rng.randrange(1 << 32), 4), (0x8005E66C, rng.randrange(1 << 32), 4)]
    dst = rng.choice([0x800DDF88, FREE + 0x100, FREE + rng.randrange(0x1000) * 4])
    buf = rng.choice([0x800DDF98, FREE + 0x8000])
    return dict(mem=mem, args=[dst, buf], clobber=_clobber(rng),
                rets={'SharedArchive_LoadEntry8': [rng.choice([0, 4, 0x1F00, rng.randrange(1 << 32)])]})


def load_state(rng):
    polls = []
    for _ in range(rng.randint(1, 6)):
        polls.append(rng.choice([5, 3, 1, 1, -1, -2, 0x7FFFFFFF, -0x80000000]) & 0xFFFFFFFF)
    polls.append(0)
    polls += [rng.choice([0, 2, -1 & 0xFFFFFFFF]) for _ in range(rng.randint(0, 3))]
    return dict(mem=[], args=[rng.choice([0, 4, 8, 13, 241, 500, rng.randrange(1 << 16)]), FREE + 0x100],
                clobber=_clobber(rng),
                rets={'Archive_StartRead': [rng.randrange(1 << 20) for _ in range(rng.randint(1, 4))],
                      'Archive_PollRead': polls})


def magic_state(rng):
    w = rng.choice([b'BPE_', b'BPE_', b'DBI_', b'DFS_', b'BPE\0', b'bpe_', b'BPF_', b'APE_', rng.randbytes(4)])
    return dict(mem=[(FREE + 0x100, int.from_bytes(w, 'little'), 4)], args=[FREE + 0x100], clobber=_clobber(rng))


def child_state(rng):
    arch = FREE + 0x1000
    index = rng.choice([0, 1, 1, 2, 3, 5, 12, 100, rng.randrange(400), -1 & 0xFFFFFFFF, -3 & 0xFFFFFFFF])
    return dict(mem=[], bytes=[(arch - 0x20, rng.randbytes(0x20 + 0x1000))],
                args=[arch, index, FREE + 0x100], clobber=_clobber(rng))


def copy_state(rng):
    src = FREE + 0x1000 + 4 * rng.randrange(8)
    dst = rng.choice([FREE + 0x2000, src + 4 * rng.randint(-8, 8), src])
    return dict(mem=[], bytes=[(FREE + 0x1000, rng.randbytes(0x80)), (FREE + 0x2000, rng.randbytes(0x40))],
                args=[dst, src], clobber=_clobber(rng))


# ---- Bpe_Decompress 80035DC4 ------------------------------------------------------------------------------------------
BPE_SRC, BPE_DST, BPE_END = FREE + 0xA000, FREE + 0xC000, FREE + 0x100


def bpe_block(rng):
    """One encoded block (pair table, u16 count, packed bytes); pairs are acyclic and at most 6 levels deep."""
    npairs = rng.choice([0, 1, 3, 10, 40, rng.randint(0, 120)])
    pair_codes = rng.sample(range(256), npairs)
    depth = {}
    order = list(pair_codes)
    rng.shuffle(order)
    defs = {}
    for c in order:                                  # each pair uses literals or pairs defined before it
        pool = [x for x in range(256) if x not in pair_codes or (x in defs and depth[x] < 5)]
        l, r = rng.choice(pool), rng.choice(pool)
        defs[c] = (l, r)
        depth[c] = 1 + max(depth.get(l, 0), depth.get(r, 0))
    table = bytearray()
    c = 0
    while c < 256:
        # a skip run of literal codes, then exactly one entry; or b + 1 entries
        if rng.random() < .5 and c not in defs:
            k = 1
            while c + k < 256 and (c + k) not in defs and k < 128 and rng.random() < .9:
                k += 1
            table.append(0x7F + k)
            c += k
            if c == 256:
                break
            n = 1
        else:
            n = rng.randint(1, min(128, 256 - c))
            table.append(n - 1)
        for _ in range(n):
            if c in defs:
                l, r = defs[c]
                if l == c:                           # a pair whose left is its own code reads as a literal
                    l = (c + 1) % 256 if (c + 1) % 256 not in defs else c
                    defs[c] = (l, r)
                table.append(l)
                if l != c:
                    table.append(r)
            else:
                table.append(c)                      # an explicit literal entry
            c += 1
    count = rng.choice([0, 1, 2, 10, 50, rng.randint(0, 200)])
    packed = bytes(rng.randrange(256) for _ in range(count))
    return bytes(table) + struct.pack('>H', count) + packed


def bpe_state(rng):
    blocks = b''.join(bpe_block(rng) for _ in range(rng.choice([0, 1, 1, 1, 2, 3])))
    size = 8 + len(blocks)
    data = b'BPE_' + struct.pack('>I', size) + blocks
    src = BPE_SRC + rng.randrange(8)
    dst = BPE_DST + rng.randrange(8)
    return dict(mem=[], bytes=[(src, data), (BPE_DST, rng.randbytes(0x400)), (BPE_END, rng.randbytes(4))],
                args=[src, dst, BPE_END], scratch=rng.randbytes(0x400), clobber=_clobber(rng), **gte_regs(rng))


# ---- TimTable_Resolve 80030310 ----------------------------------------------------------------------------------------
def _hud():
    import importlib.util
    spec = importlib.util.spec_from_file_location('main_exe_units_tim_m3', Path(__file__).parent / 'tim_table_load.py')
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


_HUD = _hud()
TIM_ARCHIVE, TIM_TABLE = FREE + 0x10000, FREE + 0x18000


def resolve_state(rng):
    mem = []
    n = rng.choice([0, 1, 2, 3, 4, 6])
    _HUD.sprites(rng, mem, TIM_TABLE, n)
    start = rng.choice([0, 1, 2, 5])
    data = _HUD.archive(rng, [_HUD.tim(rng) for _ in range(start + n)])
    mem.append((TIM_ARCHIVE, int.from_bytes(data, 'little'), len(data)))
    return dict(mem=mem, args=[TIM_TABLE, TIM_ARCHIVE, start], clobber=_clobber(rng))

UNITS = [
    dict(name='Match_LoadSharedArchive', entry=0x8001DFAC, source=ARCH_SRC, ret=32, state=shared_state,
         stubs={'SharedArchive_LoadEntry8': (0x8003227C, (32, 32, 32))}),
    dict(name='Copy32Bytes', entry=0x8001F0C8, source=ARCH_SRC, ret=0, state=copy_state),
    dict(name='Archive_LoadEntry', entry=0x8001F6C0, source=ARCH_SRC, ret=32, state=load_state,
         stubs={'Archive_StartRead': (0x8001F5E8, (32, 32)), 'Archive_PollRead': (0x8001F69C, ())}),
    dict(name='IsBpeMagic', entry=0x8001F89C, source=ARCH_SRC, ret=32, state=magic_state),
    dict(name='Archive_GetChild', entry=0x8001F8CC, source=ARCH_SRC, ret=32, state=child_state),
    dict(name='TimTable_Resolve', entry=0x80030310, source=ARCH_SRC, ret=32, state=resolve_state),
    dict(name='Bpe_Decompress', entry=0x80035DC4, source=ARCH_SRC, ret=32, state=bpe_state,
         gte=dict(ref=[(0x80035DC4, 0x80035F60)])),
]
