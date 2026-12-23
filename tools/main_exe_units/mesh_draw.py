"""main_exe_diff units: one mesh through the GTE and the stage path (src/main_executable_retail/mesh_draw.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
MESH_SRC = READABLE / 'mesh_draw.c'
SCRATCH = 0x1F800000

# ---- state helpers ----------------------------------------------------------------------------------------------------
class St:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes_ = rng, [], []

    def m(self, a, v, n):
        self.mem.append((a, v & ((1 << 8 * n) - 1), n))

    def b(self, a, data):
        self.bytes_.append((a, bytes(data)))

    def done(self, args, **kw):
        return dict(mem=self.mem, bytes=self.bytes_, args=args, **kw)


def s16(rng, lo=-0x8000, hi=0x7FFF):
    return rng.randint(lo, hi) & 0xFFFF


def gte_regs(rng, h=None):
    """Plausible GTE registers: a rotation matrix of unit-ish rows (or random), translation, light/colour matrices,
    BK/FC, the screen offset and H (the game's 0x180, or random), DQA/DQB, ZSF3/4; random data registers."""
    c = []
    for r in range(5):                                   # rotation
        c.append((r, rng.choice([rng.randrange(1 << 32), (s16(rng, -0x1000, 0x1000) | s16(rng, -0x1000, 0x1000) << 16)])))
    for r in (5, 6, 7):                                  # TR
        c.append((r, rng.choice([rng.randint(-0x4000, 0x4000), rng.randint(0, 0x8000), rng.randrange(1 << 32)])))
    for r in range(8, 21):                               # light, BK, light colour
        c.append((r, rng.choice([rng.randrange(1 << 32), s16(rng, -0x1000, 0x1000) | s16(rng, -0x1000, 0x1000) << 16,
                                 rng.randint(0, 0x1000)])))
    for r in (21, 22, 23):                               # FC
        c.append((r, rng.choice([rng.randint(0, 0xFF0), rng.randrange(1 << 32)])))
    c += [(24, rng.choice([0x1000000, 0x1400000, rng.randrange(1 << 32)])),
          (25, rng.choice([0x780000, 0x800000, rng.randrange(1 << 32)])),
          (26, h if h is not None else rng.choice([0x180, 0x200, 0x100, rng.randrange(0x10000)])),
          (27, rng.choice([rng.randrange(0x10000), 0xFFFF - 0x80])), (28, rng.randrange(1 << 32)),
          (29, rng.randrange(0x10000)), (30, rng.randrange(0x10000))]
    d = [(r, rng.randrange(1 << 32)) for r in list(range(0, 15)) + list(range(16, 29)) + [30]]
    return dict(gte_c=c, gte_d=d)


def svec_words(rng, n, extra=2, span=0x2000):
    out = bytearray()
    for _ in range(n + extra):
        out += struct.pack('<4h', *(rng.randint(-span, span) for _ in range(3)), rng.randint(-0x8000, 0x7FFF))
    return out


# ---- Mesh_TransformVertices 80035F60 -----------------------------------------------------------------------------------
VERTS, XY, Z = 0x80150000, 0x80158000, 0x8015C000


def transform_state(rng):
    st = St(rng)
    n = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, rng.randint(12, 0x80), rng.randint(1, 0x200)])
    span = rng.choice([0x100, 0x2000, 0x7FFF])
    st.b(VERTS, svec_words(rng, n, 2, span))
    st.b(XY, bytes(rng.randrange(256) for _ in range(4 * n + 16)))
    st.b(Z, bytes(rng.randrange(256) for _ in range(4 * n + 16)))
    xy, z = rng.choice([(XY, Z), (SCRATCH, SCRATCH + 0x200), (XY, SCRATCH + 0x200)])
    if xy == SCRATCH:
        n = min(n, 0x80)
    return st.done([VERTS, xy, z, n], scratch=bytes(rng.randrange(256) for _ in range(0x400)),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


# ---- Mesh_LightNormals 8003602C ----------------------------------------------------------------------------------------
NORMALS, LIT = 0x80150000, 0x80158000


def light_state(rng):
    st = St(rng)
    ga, gb = rng.choice([0, 1, 2, 3, 5]), rng.choice([0, 0, 1, 2, 3])
    data, total = bytearray(), 0
    for _ in range(ga):
        n = rng.choice([1, 2, 3, 4, 5, 6, 7, 8, rng.randint(1, 40)])
        data += struct.pack('<II', rng.randrange(1 << 32), n) + svec_words(rng, n, 0, 0x1000)
        total += n
    data += svec_words(rng, 3, 0, 0x1000)          # what the triple loop preloads past the last group
    if gb:
        data = data[:-24]
    for _ in range(gb):
        n = rng.choice([1, 2, 3, rng.randint(1, 12)])
        data += struct.pack('<II', rng.randrange(1 << 24) | rng.choice([1, 2, 3, 4, 8]) << 24, n)
        data += svec_words(rng, n, 0, 0x1000)
        total += n
    data += svec_words(rng, 2, 0, 0x1000)
    st.b(NORMALS, data)
    st.b(LIT, rng.randbytes(4 * total + 16))
    return st.done([NORMALS, LIT, ga, gb], clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


# ---- the two renderers that waited after NCLIP: types 11 (80036E44) and 27 (80037D1C) ---------------------------------
PKT, PRIMS, XYT, ZT, OTB = 0x80150000, 0x80154000, 0x80156000, 0x80156400, 0x80160000


def prim_state(rng, prim_size):
    st = St(rng)
    count = rng.choice([0, 1, 2, 3, 5, rng.randint(1, 40)])
    st.b(PKT, rng.randbytes(0x34 * count + 8))
    st.b(PRIMS, rng.randbytes(prim_size * count + 8))
    span = rng.choice([0x40, 0x200, 0x400])
    st.b(XYT, b''.join(struct.pack('<hh', rng.randint(-span, span), rng.randint(-span, span)) for _ in range(256)))
    st.b(ZT, b''.join(struct.pack('<I', rng.choice([rng.randrange(0x10000), rng.randrange(0x800)]))
                      for _ in range(256)))
    st.b(OTB, rng.randbytes(0x10000))
    return st.done([count, PKT, PRIMS, XYT, ZT, rng.randrange(1 << 32), OTB],
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


GTE_LIB = [(0x80045F4C, 0x80046030), (0x800460AC, 0x800460DC)]    # Set*Matrix, stsz3/stsxy3, RotTransPers


def view_words(rng):
    """A camera-like MATRIX: rows near unit length, t with depth mostly in the billboard range."""
    m = [rng.randint(-0x300, 0x300) for _ in range(9)]
    for k in (0, 4, 8):
        m[k] = rng.choice([0x1000, 0xC00, -0x1000, rng.randint(-0x1000, 0x1000)])
    if rng.random() < .15:
        m = [rng.randint(-0x8000, 0x7FFF) for _ in range(9)]
    tr = [rng.randint(-0x600, 0x600), rng.randint(-0x600, 0x600), rng.choice([rng.randint(0x100, 0x4400),
                                                                              rng.randint(-0x8000, 0x10000)])]
    if rng.random() < .15:          # no rotation: SZ3 = t.z exactly, the billboards' depth limits (otz 0x60 / 0x105F)
        m = [0] * 9
        tr[2] = rng.choice([0x17C, 0x17F, 0x180, 0x183, 0x417C, 0x417F, 0x4180, 0x4183])
    return m, tr


# ---- Mesh_Draw 80029588, Stage_DrawNode 80029DBC, Stage_DrawNodeList 80029F04 -------------
RENDERERS = [0x80036230, 0x80036778, 0x80036424, 0x800369B0, 0x80036508, 0x80036AAC, 0x80036310, 0x80036874,
             0x80036618, 0x80036BE8, 0x80036D90, 0x80036E44, 0x80036F20, 0x8003703C, 0x80037188, 0x8003728C,
             0x800373B0, 0x80037464, 0x80037534, 0x80037614, 0x80037710, 0x80037824, 0x80037960, 0x80037A14,
             0x80037AE4, 0x80037B98, 0x80037C68, 0x80037D1C, 0x80037DF8, 0x80037EB8, 0x80037F98, 0x8003804C]


def renderer_model(uc, regs):
    """A renderer stand-in: the packet cursor advances by 0x10 per primitive (the count is the s16 in a0)."""
    n = ((regs[0] & 0xFFFF) ^ 0x8000) - 0x8000
    return (regs[1] + 0x10 * n) & 0xFFFFFFFF


RENDER_STUBS = {f'MeshPrim_{k:02d}': (a, (32,) * 7, renderer_model) for k, a in enumerate(RENDERERS)}
MESH_GTE = [(0x80029588, 0x80029F84), (0x80035F60, 0x80036230)]     # Mesh_Draw, the node walk,
OT_PTR, DISPLAY_BUFFER = 0x8006EE88, 0x8006EE90


def build_mesh(rng, base, slots, lit_room):
    """A type-1 mesh at base with its arrays after the 0x120-byte header; returns (bytes, end)."""
    nverts = rng.choice([0, 1, 2, 3, 4, 5, 8, 12, rng.randint(1, 0x40), rng.randint(0x40, 0x90)])
    nin = rng.choice([0, 0, 1, 3, rng.randint(0, 16), rng.randint(0, 0x30)])
    nout = rng.choice([0, 0, 1, 3, rng.randint(0, 16)]) if nverts else 0
    if nverts + nin > 0xFF:
        nin = 0xFF - nverts
    h = bytearray(rng.randbytes(0x120))
    body = bytearray()
    at = [base + 0x120]

    def put(data):
        a = at[0]
        body.extend(data)
        at[0] += len(data)
        return a
    verts = put(svec_words(rng, nverts, 2, rng.choice([0x200, 0x1000, 0x7FFF])))
    groups, total = bytearray(), 0
    ga, gb = rng.choice([0, 1, 2, 3]), rng.choice([0, 0, 1, 2])
    for _ in range(ga):
        n = rng.choice([1, 2, 3, 4, 5, rng.randint(1, 12)])
        groups += struct.pack('<II', rng.randrange(1 << 32), n) + svec_words(rng, n, 0, 0x1000)
        total += n
    for _ in range(gb):
        n = rng.choice([1, 2, rng.randint(1, 5)])
        groups += struct.pack('<II', rng.randrange(1 << 24) | rng.choice([1, 2, 3]) << 24, n) + \
            svec_words(rng, n, 0, 0x1000)
        total += n
    groups += svec_words(rng, 3, 0, 0x1000)
    normals = put(groups)
    copy_out = put(b''.join(struct.pack('<I', rng.randrange(nverts) | (rng.randrange(256) << 8) |
                                         rng.randrange(slots) << 16) for _ in range(nout)))
    copy_in = put(b''.join(struct.pack('<I', rng.randrange(slots) | (nverts + k) << 16) for k in range(nin)))
    struct.pack_into('<5I', h, 0, 1, verts, normals, copy_out, copy_in)
    struct.pack_into('<6i', h, 0x94, nverts, rng.randint(0, max(0, lit_room - total)), ga, gb, nout, nin)
    for k in range(32):
        struct.pack_into('<H', h, 0xAC + 2 * k, rng.choice([0, 0, 0, 0, 1, 2, rng.randint(0, 9), rng.randrange(0x10000)]))
    if rng.random() < .2:
        h[0xAC:0xEC] = bytes(0x40)
    box = [rng.randint(-0x800, 0x800) for _ in range(3)]
    size = [rng.randint(0, 0x800) for _ in range(3)]
    struct.pack_into('<4h4h', h, 0xF0, *box, 0, *(b + s for b, s in zip(box, size)), 0)
    return bytes(h) + bytes(body), at[0]


MESH, SHARED_XY, SHARED_Z, MESH_LIT, MESH_OT = 0x80150000, 0x80160000, 0x80162000, 0x80164000, 0x80168000


def mesh_draw_state(rng):
    st = St(rng)
    data, end = build_mesh(rng, MESH, 0x400, 0x300)
    st.b(MESH, data)
    st.b(SHARED_XY, rng.randbytes(0x1000))
    st.b(SHARED_Z, rng.randbytes(0x800))
    st.b(MESH_LIT, rng.randbytes(0xC10))
    st.m(OT_PTR, MESH_OT, 4)
    third = rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFE, 0, 0x80150000, rng.randrange(1 << 32)])
    return st.done([MESH, 0x8015C000, third, SHARED_XY, SHARED_Z, MESH_LIT], scratch=rng.randbytes(0x400),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **gte_regs(rng))


WORK = 0x80150000                                   # the Stage_DrawNode unit's work area (0x15050 bytes)
NODES, NODE_MESHES, NODE_LIST = 0x80166000, 0x80167000, 0x8016E000
EDGE_H, EDGE_OFX, EDGE_OFY = 0x180, 0x1000000, 0x780000     # the projection the edge boxes are made for


def edge_box(rng):
    """A box whose eight corners project (identity rotation, no translation, H 0x180, offset 256/120) into a band
    around the screen limits (x -16 / 0x210, y -16 / 0x100), or behind the 32,767 depth limit."""
    z0 = rng.choice([0x200, 0x400, 0x800, 0x1000])
    if rng.random() < .1:
        z0 = rng.choice([0x7FF0, 0x7FFC, 0x8000])
    z1 = z0 + rng.randint(0, 8)
    side = rng.randrange(4)
    lim = (-16, 0x210, -16, 0x100)[side]
    a, b = sorted(rng.randint(lim - 0x18, lim + 0x18) for _ in range(2))
    inside = sorted(rng.randint(0x40, 0xB0) for _ in range(2))
    ox, oy = (256, 120)
    if side < 2:
        xs, ys = (a, b), inside
    else:
        xs, ys = (inside[0] + 0x40, inside[1] + 0x40), (a, b)
    zmin = z0
    fx = lambda s: (s - ox) * zmin // EDGE_H
    fy = lambda s: (s - oy) * zmin // EDGE_H
    lo = [fx(xs[0]), fy(ys[0]), z0]
    hi = [fx(xs[1]), fy(ys[1]), z1]
    return [max(-0x8000, min(0x7FFF, v)) for v in lo], [max(-0x8000, min(0x7FFF, v)) for v in hi]


def node_tree(rng, st, lit_room=0x200, edge=False):
    """Up to 9 nodes (0xB0 each) as a random tree, 1-3 meshes; returns (root, number of nodes). With `edge`, most
    meshes get a box near a culling limit and the nodes drawing them an identity screen matrix."""
    meshes, at, edgy = [], NODE_MESHES, set()
    for _ in range(rng.randint(1, 3)):
        data, end = build_mesh(rng, at, 0x1E00, lit_room)
        data = bytearray(data)
        if edge and rng.random() < .7:
            lo, hi = edge_box(rng)
            struct.pack_into('<4h4h', data, 0xF0, *lo, 0, *hi, 0)
            edgy.add(at)
        st.b(at, data)
        meshes.append(at)
        at = (end + 0xF) & ~0xF
    n = rng.choice([1, 2, 3, rng.randint(1, 9)])
    nodes = [bytearray(rng.randbytes(0xB0)) for _ in range(n)]
    for k, nd in enumerate(nodes):
        mesh = rng.choice(meshes)
        m, tr = view_words(rng)
        if mesh in edgy and rng.random() < .85:
            m, tr = [0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000], [0, 0, 0]
        struct.pack_into('<9hH3i', nd, 0x6C, *m, rng.randrange(0x10000), *tr)      # screen
        struct.pack_into('<I', nd, 0x8C, mesh)
        struct.pack_into('<III', nd, 0x94, 0, 0, 0)
        struct.pack_into('<I', nd, 0xA0, rng.choice([1, 1, 1, 0, 2, rng.randrange(1 << 32)]))
    for k in range(1, n):
        while True:
            parent = rng.randrange(k)
            slot = rng.choice([0x94, 0x98])
            if struct.unpack_from('<I', nodes[parent], slot)[0] == 0:
                struct.pack_into('<I', nodes[parent], slot, NODES + 0xB0 * k)
                break
    for k, nd in enumerate(nodes):
        st.b(NODES + 0xB0 * k, nd)
    return NODES, n


def edge_gte(rng, edge):
    regs = gte_regs(rng, h=rng.choice([0x180, 0x200]))
    if edge:
        c = dict(regs['gte_c'])
        c[24], c[25], c[26] = EDGE_OFX, EDGE_OFY, EDGE_H
        regs['gte_c'] = sorted(c.items())
    return regs


def node_list(rng, st, n):
    counts, visible = NODE_LIST + 0x10, NODE_LIST + 0x40
    st.b(counts, b''.join(struct.pack('<h', rng.choice([0, 0, 1, 5, rng.randint(-8, 64)])) for _ in range(n + 1)))
    st.b(visible, bytes(rng.choice([0, 1, 1, 1, rng.randrange(256)]) for _ in range(n + 1)))
    return counts, visible


def draw_node_state(rng):
    st = St(rng)
    edge = rng.random() < .5
    root, n = node_tree(rng, st, edge=edge)
    counts, visible = node_list(rng, st, n)
    st.b(NODE_LIST, struct.pack('<iII', rng.choice([15, 15, rng.randrange(16)]), counts, visible))
    st.b(WORK, rng.randbytes(0x2000))
    st.b(WORK + 0x7800, rng.randbytes(0x1000))
    st.b(WORK + 0x15040, struct.pack('<iIII', rng.choice([-1, 0, 3]), rng.randrange(1 << 32), NODE_LIST,
                                     rng.randrange(1 << 32)))
    st.m(OT_PTR, MESH_OT, 4)
    st.m(DISPLAY_BUFFER, rng.choice([0, 1]), 4)
    root = rng.choice([root, root, root, 0])
    return st.done([root], regs={'v0': WORK}, scratch=rng.randbytes(0x400),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **edge_gte(rng, edge))


def draw_node_list_state(rng):
    st = St(rng)
    edge = rng.random() < .5
    root, n = node_tree(rng, st, edge=edge)
    counts, visible = node_list(rng, st, n)
    st.m(OT_PTR, MESH_OT, 4)
    st.m(DISPLAY_BUFFER, rng.choice([0, 1]), 4)
    return st.done([root, counts, visible], scratch=rng.randbytes(0x400),
                   clobber=[rng.randrange(1 << 32) for _ in range(12)], **edge_gte(rng, edge))


def mesh_draw_model(uc, regs):
    """Mesh_Draw stand-in for the argument-recording Stage_DrawNode unit: returns the packet cursor + 0x100."""
    return (regs[1] + 0x100) & 0xFFFFFFFF

UNITS = [
    dict(name='Mesh_TransformVertices', entry=0x80035F60, source=MESH_SRC, ret=0, state=transform_state, stubs={},
         gte=dict(ref=[(0x80035F60, 0x80036028)])),
    dict(name='Mesh_LightNormals', entry=0x8003602C, source=MESH_SRC, ret=0, state=light_state, stubs={},
         gte=dict(ref=[(0x8003602C, 0x80036230)])),
    dict(name='MeshPrim_Type11', entry=0x80036E44, source=MESH_SRC, ret=32, state=lambda r: prim_state(r, 0x14),
         stubs={}, gte=dict(ref=[(0x80036E44, 0x80036F20)])),
    dict(name='MeshPrim_Type27', entry=0x80037D1C, source=MESH_SRC, ret=32, state=lambda r: prim_state(r, 0x20),
         stubs={}, gte=dict(ref=[(0x80037D1C, 0x80037DF8)])),
    dict(name='Mesh_Draw', entry=0x80029588, source=MESH_SRC, ret=32, state=mesh_draw_state, stubs=RENDER_STUBS,
         gte=dict(ref=MESH_GTE)),
    dict(name='Stage_DrawNode_MeshArgs', symbol='Stage_DrawNode', entry=0x80029DBC, source=MESH_SRC, ret=0,
         state=draw_node_state, stubs={'Mesh_Draw': (0x80029588, (32,) * 6, mesh_draw_model)},
         gte=dict(ref=MESH_GTE, native=GTE_LIB, same_bytes=[(0x80029588, 12)])),
    dict(name='Stage_DrawNode', entry=0x80029DBC, source=MESH_SRC, ret=0, state=draw_node_state, stubs=RENDER_STUBS,
         gte=dict(ref=MESH_GTE, native=GTE_LIB, same_bytes=[(0x80029588, 12)])),
    dict(name='Stage_DrawNodeList', entry=0x80029F04, source=MESH_SRC, ret=32, state=draw_node_list_state,
         stubs=RENDER_STUBS, gte=dict(ref=MESH_GTE, native=GTE_LIB)),
]
