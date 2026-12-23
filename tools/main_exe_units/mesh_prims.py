"""main_exe_diff units: the mesh primitive renderers (src/main_executable_retail/mesh_prims.c), types 0-10, 12-26
and 28-31 (11 and 27 are with mesh_draw.c).

GTE: NCLIP is the only command they run, plus lwc2 / swc2 / mfc2. They read z / lit / ot from the caller's words
sp+0x10..0x1B, so those are compared after the call too (state 'caller_args').

State (as Mesh_Draw sets it up, and wider): count 0, 1, 2, 3, 5 or up to 48; records with vertex indices 0..255
(0..127 with the tables in the scratchpad 1F800000 / 1F800200 when the state uses Mesh_Draw's layout); xy tables
with few distinct values in some states (degenerate triangles: MAC0 = 0 must drop the primitive); depths 0..0x7FFF;
lit indices mostly small, some up to 0xFFFF; the ordering table at 80168000 (32 KB).
"""
import random
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/mesh_prims.c'
SCRATCH = 0x1F800000
PRIMS, XYT, ZT, PKT, OT, LIT = 0x80150000, 0x80152000, 0x80152400, 0x80160000, 0x80168000, 0x80120000

# (type, entry, end, record size, packet size, lit record words)  -- end = next routine
TYPES = [
    (0, 0x80036230, 0x80036310, 0x08, 0x14, 1), (6, 0x80036310, 0x80036424, 0x0C, 0x1C, 2),
    (2, 0x80036424, 0x80036508, 0x10, 0x20, 1), (4, 0x80036508, 0x80036618, 0x14, 0x28, 2),
    (8, 0x80036618, 0x80036778, 0x18, 0x40, 3), (1, 0x80036778, 0x80036874, 0x08, 0x18, 1),
    (7, 0x80036874, 0x800369B0, 0x0C, 0x24, 2), (3, 0x800369B0, 0x80036AAC, 0x10, 0x28, 1),
    (5, 0x80036AAC, 0x80036BE8, 0x18, 0x34, 2), (9, 0x80036BE8, 0x80036D90, 0x20, 0x58, 4),
    (10, 0x80036D90, 0x80036E44, 0x10, 0x20, 0),
    (12, 0x80036F20, 0x8003703C, 0x14, 0x3C, 2), (13, 0x8003703C, 0x80037188, 0x18, 0x4C, 2),
    (14, 0x80037188, 0x8003728C, 0x10, 0x34, 1), (15, 0x8003728C, 0x800373B0, 0x14, 0x40, 1),
    (16, 0x800373B0, 0x80037464, 0x08, 0x14, 0), (17, 0x80037464, 0x80037534, 0x08, 0x18, 0),
    (18, 0x80037534, 0x80037614, 0x08, 0x1C, 1), (19, 0x80037614, 0x80037710, 0x08, 0x20, 1),
    (20, 0x80037710, 0x80037824, 0x0C, 0x24, 2), (21, 0x80037824, 0x80037960, 0x10, 0x2C, 2),
    (22, 0x80037960, 0x80037A14, 0x08, 0x1C, 0), (23, 0x80037A14, 0x80037AE4, 0x08, 0x20, 0),
    (24, 0x80037AE4, 0x80037B98, 0x10, 0x1C, 0), (25, 0x80037B98, 0x80037C68, 0x14, 0x24, 0),
    (26, 0x80037C68, 0x80037D1C, 0x18, 0x28, 0),
    (28, 0x80037DF8, 0x80037EB8, 0x18, 0x44, 0), (29, 0x80037EB8, 0x80037F98, 0x20, 0x58, 0),
    (30, 0x80037F98, 0x8003804C, 0x10, 0x24, 0), (31, 0x8003804C, 0x8003811C, 0x14, 0x2C, 0),
]
# ---- state ------------------------------------------------------------------------------------------------------------
def gte_regs(rng):
    """Random GTE registers (Mesh_Draw's register sets; NCLIP reads only SXY0..2, the rest checks the file)."""
    c = [(r, rng.randrange(1 << 32)) for r in range(31)]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(gte_c=c, gte_d=d)


def prim_state(rng, rec_size, nlit):
    mem, blobs = [], []
    count = rng.choice([0, 0, 1, 2, 3, 5, rng.randint(1, 16), rng.randint(1, 48)])
    scratch_layout = rng.random() < .35          # Mesh_Draw: xy at 1F800000, z at 1F800200 (<= 128 vertices)
    nv = 0x80 if scratch_layout else 0x100
    vidx = lambda: rng.randrange(nv)
    # screen xy: plain random, small spans, or a handful of distinct points (degenerate / zero-area triangles)
    kind = rng.random()
    span = rng.choice([0x40, 0x200, 0x3FF])
    pts = [struct.pack('<hh', rng.randint(-span, span), rng.randint(-span, span)) for _ in range(rng.randint(1, 4))]
    if kind < .2:
        xy = b''.join(rng.choice(pts) for _ in range(nv))
    elif kind < .3:
        xy = b''.join(struct.pack('<hh', rng.randint(-2, 2), rng.randint(-2, 2)) for _ in range(nv))
    else:
        xy = b''.join(struct.pack('<hh', rng.randint(-span, span), rng.randint(-span, span)) for _ in range(nv))
    z = b''.join(struct.pack('<I', rng.choice([rng.randrange(0x8000), rng.randrange(0x800), 0, 0x7FFF]))
                 for _ in range(nv))
    lit_idx = lambda: rng.choice([rng.randrange(0x40), rng.randrange(0x400), rng.randrange(0x10000)])
    recs, used = bytearray(), set()
    for _ in range(count):
        a, b, c, d = vidx(), vidx(), vidx(), vidx()
        if rng.random() < .1:
            b = a
        rec = bytearray(rng.randbytes(rec_size))
        struct.pack_into('<I', rec, 0, d | a << 8 | b << 16 | c << 24)
        for k in range(1, 1 + nlit):
            lo, hi = lit_idx(), lit_idx()
            used.update((lo, hi))
            struct.pack_into('<I', rec, 4 * k, lo | hi << 16)
        recs += rec
    for i in used:                                # every lit word the routine can read
        mem.append((LIT + 4 * i, rng.randrange(1 << 32), 4))
    blobs.append((PRIMS, bytes(recs) + rng.randbytes(8)))
    scratch = bytearray(rng.randbytes(0x400))
    if scratch_layout:
        scratch[0:0x200] = xy
        scratch[0x200:0x400] = z
        xy_arg, z_arg = SCRATCH, SCRATCH + 0x200
    else:
        blobs += [(XYT, xy), (ZT, z)]
        xy_arg, z_arg = XYT, ZT
    blobs.append((PKT, rng.randbytes(0x58 * count + 0x10)))
    blobs.append((OT, rng.randbytes(0x8000)))
    args = [count, PKT, PRIMS, xy_arg, z_arg, LIT, OT]
    return dict(mem=mem, bytes=blobs, args=args, scratch=bytes(scratch), caller_args=12,
                clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


UNITS = [dict(name=f'MeshPrim_Type{t}', entry=entry, source=SRC, ret=32, gte=dict(ref=[(entry, end)]),
              state=lambda rng, rec=rec, nlit=nlit: prim_state(rng, rec, nlit))
         for t, entry, end, rec, pkt, nlit in TYPES]
