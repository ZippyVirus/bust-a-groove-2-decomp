"""main_exe_diff units: the shadow cast along the light (src/main_executable_retail/cast_shadow.c).

Retail reconstruction of FlatMesh_Draw 8002A2E4 and Model_DrawReflection 8002A46C with its nested walker 8002A374.
PointList_Project, the flat-mesh linkers 8003811C / 800381BC and the GTE matrix routines are stubs recording their
inputs (CompMatrix also writes a deterministic stand-in result); Copy32Bytes and the PsyQ packet setters run for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/cast_shadow.c'
NODES, POSED, MESHES, MAP, MAT, LIGHT, OT, PRIMS = (0x80100000, 0x80110000, 0x80120000, 0x80177000, 0x80177100,
                                                    0x80177200, 0x80180000, 0x80178000)
NODE = 0xB0


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def m_comp(uc, regs):
    a, b = _rd(uc, regs[0], 32), _rd(uc, regs[1], 32)
    uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))
    return regs[2]


STUBS = {'PointList_Project': (0x8001F278, (32, 32, 32, 32)),
         'FlatMesh_LinkTris': (0x8003811C, (16, 32, 32, 32, 32)),
         'FlatMesh_LinkQuads': (0x800381BC, (16, 32, 32, 32, 32)),
         'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 32), m_comp),
         'SetRotMatrix': (0x80045F4C, (('mem', 32),)), 'SetTransMatrix': (0x80045FDC, (('mem', 32),))}

# The linkers are in the same file as their caller: without these switches the compiler merges them into it and no call is left.
CALLS = ('-fno-inline', '-fno-partial-inlining', '-fno-ipa-cp', '-fno-ipa-sra', '-fno-ipa-ra')


def _mesh(rng, add, k):
    a = MESHES + 0x40 * k
    add(a, rng.randrange(1 << (8 * 0x40)), 0x40)
    return a


def _common(rng, add):
    add(0x8006EE88, OT, 4)
    add(OT + 4 * 0xFE7, rng.randrange(1 << 32), 4)
    add(0x80052E10, PRIMS, 4)
    add(PRIMS, rng.randrange(1 << (8 * 0x40)), 0x40)
    add(0x8006EE90, rng.choice([0, 1]), 4)


def draw_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _common(rng, add)
    return dict(mem=mem, args=[_mesh(rng, add, 0), rng.randrange(1 << 32)],
                rets={'FlatMesh_LinkTris': [rng.randrange(1 << 32)], 'FlatMesh_LinkQuads': [rng.randrange(1 << 32)]})


def shadow_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _common(rng, add)
    n = rng.choice([1, 3, 8, 12, rng.randrange(1, 13)])
    add(NODES, rng.randrange(1 << (8 * NODE * 12)), NODE * 12)
    add(POSED, rng.randrange(1 << (8 * NODE * 16)), NODE * 16)
    child, sib = [-1] * n, [-1] * n
    for k in range(1, n):
        p = rng.randrange(k)
        if child[p] < 0:
            child[p] = k
        else:
            c = child[p]
            while sib[c] >= 0:
                c = sib[c]
            sib[c] = k
    ptr = lambda i: 0 if i < 0 else NODES + NODE * i
    for k in range(n):
        node = NODES + NODE * k
        add(node + 0x94, ptr(sib[k]), 4)
        add(node + 0x98, ptr(child[k]), 4)
        add(node + 0xA0, rng.choice([4, 4, 1, 0, 3]), 4)
        add(node + 0x8C, _mesh(rng, add, k), 4)
    add(MAP, int.from_bytes(bytes(rng.randrange(16) for _ in range(16)), 'little'), 16)
    add(MAT, rng.randrange(1 << 256), 32)
    add(0x8005E4D0, rng.randrange(1 << 256), 32)
    ly = rng.choice([4096, 3000, 1, 0, -100, rng.randrange(-0x8000, 0x8000)])
    add(LIGHT, rng.choice([0, 1024, -2048, rng.randrange(-0x8000, 0x8000)]) & 0xFFFF, 2)
    add(LIGHT + 2, ly & 0xFFFF, 2)
    add(LIGHT + 4, rng.choice([0, 512, rng.randrange(-0x8000, 0x8000)]) & 0xFFFF, 2)
    add(0x80060CB8, LIGHT, 4)
    return dict(mem=mem, args=[NODES, POSED, MAP, MAT],
                rets={'FlatMesh_LinkTris': [rng.randrange(1 << 32)], 'FlatMesh_LinkQuads': [rng.randrange(1 << 32)]})


# ---- the packet linkers, for real on the GTE model ---------------------------------------------------------------------
FACES, XY = 0x80150000, 0x80151000


def link_state(rng, size):
    n = rng.choice([0, 1, 2, rng.randrange(1, 40)])
    spread = rng.choice([8, 200, 0x8000])           # small: many points coincide, so NCLIP gives 0
    xy = b''.join((rng.randrange(-spread, spread) & 0xFFFF).to_bytes(2, 'little') for _ in range(512))
    return dict(mem=[(OT, rng.randrange(1 << 32), 4)], args=[n, PRIMS, FACES, XY, OT],
                bytes=[(FACES, rng.randbytes(8 * n)), (XY, xy), (PRIMS, rng.randbytes(size * n + 0x20))],
                gte_d=[(r, rng.randrange(1 << 32)) for r in (8, 9, 10, 11, 12, 13, 14)])


UNITS = [
    dict(name='FlatMesh_Draw', entry=0x8002A2E4, source=SRC, ret=32, state=draw_state, stubs=STUBS,
         cflags=CALLS),
    dict(name='Model_DrawReflection', nested=[0x8002A374], entry=0x8002A46C, source=SRC, ret=0, state=shadow_state, stubs=STUBS,
         cflags=CALLS),
]
UNITS += [
    dict(name='FlatMesh_LinkTris', entry=0x8003811C, source=SRC, ret=32, state=lambda rng: link_state(rng, 0x14),
         gte=dict(ref=[(0x8003811C, 0x800381BC)])),
    dict(name='FlatMesh_LinkQuads', entry=0x800381BC, source=SRC, ret=32, state=lambda rng: link_state(rng, 0x18),
         gte=dict(ref=[(0x800381BC, 0x80038268)])),
]
