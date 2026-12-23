"""main_exe_diff units: the TIM-table loaders (src/main_executable_retail/tim_table_load.c).

Archive_GetChild, IsDfsMagic, Memcpy_Fast, Records_IndexPointers (800140EC) and GetClut are pure retail code and run
in both images. The GPU (LoadImage, LoadTPage, DrawSync) and the CD (Archive_LoadEntry) are stubs; Bpe_Decompress is
modelled: the fabricated "compressed" child is {u32 length, raw TIM}, copied to the destination buffer.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/tim_table_load.c'
ARCHIVE, TABLE, NAMES, DST = 0x80150000, 0x80158000, 0x80159000, 0x80160000


def bpe_model(uc, regs):
    """Bpe_Decompress(src, dst, &size): the fabricated child holds {length, data}; returns nothing useful."""
    n = int.from_bytes(uc.mem_read(regs[0] & 0x1FFFFFFF, 4), 'little')
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes(uc.mem_read((regs[0] + 4) & 0x1FFFFFFF, n)))
    uc.mem_write(regs[2] & 0x1FFFFFFF, struct.pack('<I', n))
    return 0


def memcpy_model(uc, regs):
    """BIOS A(2Ah) memcpy(dst, src, n), reached from Memcpy_Fast for unaligned buffers."""
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, regs[2])))
    return regs[0]


def tim(rng):
    """A TIM: magic 0x10, flags (mode 0..2, bit 3 CLUT), optional CLUT block, pixel block (length, rect, data)."""
    mode = rng.choice([0, 1, 2, 2, rng.randrange(8)])
    clut = rng.random() < 0.7
    rect = lambda: struct.pack('<4h', rng.randrange(-50, 1024), rng.randrange(-20, 512), rng.randrange(0, 256),
                               rng.randrange(0, 256))
    out = struct.pack('<II', 0x10, mode | (8 if clut else 0) | rng.choice([0, 0x10, 0x100]))
    if clut:
        data = bytes(rng.randrange(256) for _ in range(rng.choice([4, 32, 30])))
        out += struct.pack('<I', 12 + len(data) + rng.choice([0, 0, 1, 2])) + rect() + data
        out += bytes(-len(out) % 4)
    data = bytes(rng.randrange(256) for _ in range(16))
    out += struct.pack('<I', 12 + len(data)) + rect() + data
    return out


def archive(rng, children):
    """A DFS_ archive: magic, count, (offset, size) per child, the children (4-byte aligned)."""
    head = 8 + 8 * len(children)
    body, table = b'', b''
    for c in children:
        table += struct.pack('<II', head + len(body), len(c))
        body += c + bytes(-len(c) % 4)
    return b'DFS_' + struct.pack('<I', len(children)) + table + body


def sprites(rng, mem, base, n):
    """n TimSprite records (random positions, some compressed) and the "" terminator."""
    for i in range(n + 1):
        r = base + 0x30 * i
        name = NAMES + 16 * i
        mem.append((name, int.from_bytes(b'HUD\0' if i < n else b'\0\0\0\0', 'little'), 4))
        mem.append((r, name, 4))
        mem.append((r + 4, rng.choice([0, 1, 1, 2]) if i < n else 0, 1))
        for off in (6, 8, 0xA, 0xC):
            mem.append((r + off, rng.choice([-1 & 0xFFFF, 0x8000, rng.randrange(0, 1024)]), 2))
        mem.append((r + 0xE, rng.randrange(1 << 64), 8))                     # u, v, w, h: overwritten or not
        mem.append((r + 0x14, rng.randrange(1 << 224), 28))


def children(rng, n, compressed):
    out = []
    for i in range(n):
        t = tim(rng)
        out.append(struct.pack('<I', len(t)) + t if compressed[i] == 1 else t)
    return out


def table_state(rng, entry_args):
    mem = []
    n = rng.choice([0, 1, 2, 3, 4])
    sprites(rng, mem, TABLE, n)
    comp = {m[0]: m[1] for m in mem}
    flags = [comp[TABLE + 0x30 * i + 4] for i in range(n)]
    start = rng.choice([0, 1, 2])
    kids = [tim(rng) for _ in range(start)] + children(rng, n, flags)
    data = archive(rng, kids)
    mem.append((ARCHIVE, int.from_bytes(data, 'little'), len(data)))
    rets = {'LoadTPage': [rng.randrange(0x10000) for _ in range(5)]}
    return dict(mem=mem, args=entry_args(start), rets=rets)


def shared_state(rng):
    """SharedArchive_LoadEntry8(dst, out, buf): child 0 = length-prefixed records ending in 0, then the HUD
    sprites' TIMs from child 1 (g_HudSprites is replaced by a fabricated table at the same address)."""
    mem = []
    n = rng.choice([0, 1, 2, 3])
    sprites(rng, mem, 0x80055FCC, n)
    comp = {m[0]: m[1] for m in mem}
    flags = [comp[0x80055FCC + 0x30 * i + 4] for i in range(n)]
    recs = b''
    for _ in range(rng.choice([0, 1, 3, 6])):
        k = rng.choice([4, 8, 12, 32])            # whole words: the walk advances by length & ~3; 0 ends the list
        recs += struct.pack('<I', k) + bytes(rng.randrange(1, 256) for _ in range(k))
    recs += bytes(4) + bytes(rng.randrange(256) for _ in range(rng.choice([0, 1, 2, 3])))
    data = archive(rng, [recs] + children(rng, n, flags))
    mem.append((ARCHIVE, int.from_bytes(data, 'little'), len(data)))
    mem.append((0x80157000, rng.randrange(1 << 64), 8))
    rets = {'LoadTPage': [rng.randrange(0x10000) for _ in range(5)]}
    # dst is a word-aligned buffer in play: Records_IndexPointers reads it with lw
    return dict(mem=mem, args=[DST + rng.choice([0, 4, 8]), 0x80157000, ARCHIVE], rets=rets)


GPU = {'LoadImage': (0x80048234, (('mem', 8), 32)),
       'LoadTPage': (0x8004AB0C, (32, 32, 32, 16, 16, 16, 16)),
       'DrawSync': (0x80047F88, (32,)),
       'Bpe_Decompress': (0x80035DC4, (32, 32, 32), bpe_model)}
UNITS = [
    dict(name='TimTable_LoadCore', entry=0x8002FF80, source=SRC, ret=32, stubs=GPU,
         state=lambda rng: table_state(rng, lambda start: [TABLE, 0x80170800, ARCHIVE, start])),
    dict(name='TimTable_DecompressUpload', entry=0x800302CC, source=SRC, ret=32, stubs=GPU,
         state=lambda rng: table_state(rng, lambda start: [TABLE, ARCHIVE, start])),
    dict(name='SharedArchive_LoadEntry8', entry=0x8003227C, source=SRC, ret=32,
         stubs={**GPU, 'Archive_LoadEntry': (0x8001F6C0, (32, 32)), 'memcpy': (0x8004B5BC, (32, 32, 32), memcpy_model)},
         state=shared_state),
]
