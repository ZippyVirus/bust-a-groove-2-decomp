"""main_exe_diff units: a loaded model's node tree setup (src/main_executable_retail/model_tree.c).

Retail reconstruction of Model_LinkNodes 80022170, ModelNode_InitMatrices 80022578, FlatMesh_BuildPrims 80021D5C and
Model_BuildPackets 8002254C with its nested walker 800223D8 (proven through the wrapper: the walker takes the display
buffer through the static-chain register, so it has no standard entry). States are random trees of up to 12 nodes
(every node reached once). RotMatrixZYX (GTE), Mesh_BuildPackets 8001FF34 (proven separately as part of the mesh
work) and SystemError are stubs recording their arguments; the PsyQ packet setters run for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/model_tree.c'
NODES, FILE, MATS, FLAT, PKT = 0x80100000, 0x80170000, 0x80140000, 0x80150000, 0x80160000
NODE = 0xB0
STUBS = {'RotMatrixZYX': (0x8001EEF8, (32, 32)), 'Mesh_BuildPackets': (0x8001FF34, (32, 32, 32)),
         'SystemError': (0x8004B64C, (32, 32))}


def _tree(rng, n):
    """child / sibling indices of a random tree rooted at node 0 (-1 = none)."""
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
    return child, sib


def _nodes(rng, add, n):
    add(NODES, rng.randrange(1 << (8 * NODE * 12)), NODE * 12)
    child, sib = _tree(rng, n)
    ptr = lambda i: 0 if i < 0 else NODES + NODE * i
    for k in range(n):
        add(NODES + NODE * k + 0x94, ptr(sib[k]), 4)
        add(NODES + NODE * k + 0x98, ptr(child[k]), 4)
    return child, sib


def link_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    add(NODES, rng.randrange(1 << (8 * NODE * 12)), NODE * 12)
    n = rng.choice([0, -1, 1, 2, 5, 12, rng.randrange(13)])
    words = [n & 0xFFFFFFFF]
    for _ in range(max(n, 0) * 4):
        words.append(rng.choice([-1, -1, -5, 0, rng.randrange(max(n, 1)), rng.randrange(12), -0x80000000]) & 0xFFFFFFFF)
    for i, w in enumerate(words + [rng.randrange(1 << 32)]):
        add(FILE + 4 * i, w, 4)
    return dict(mem=mem, args=[FILE, NODES])


def matrix_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    n = rng.choice([1, 2, 5, 12, rng.randrange(1, 13)])
    _nodes(rng, add, n)
    add(MATS, rng.randrange(1 << (8 * 0x20 * 13)), 0x20 * 13)
    root = rng.choice([NODES, NODES, 0])
    return dict(mem=mem, args=[root, MATS], rets={'RotMatrixZYX': [rng.randrange(1 << 32)]})


def _flat(rng, add, k):
    a = FLAT + 0x40 * k
    add(a, rng.randrange(1 << (8 * 0x40)), 0x40)
    add(a + 0x14, rng.choice([0, 1, 3, 5, 0xFFFF]), 2)          # 0xFFFF = -1: no faces
    add(a + 0x16, rng.choice([0, 1, 2, 4, 0x8000]), 2)
    return a


def flat_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    mesh = _flat(rng, add, 0)
    add(PKT, rng.randrange(1 << (8 * 0x400)), 0x400)
    return dict(mem=mem, args=[mesh, PKT + 4 * rng.randrange(8)])


def packets_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    n = rng.choice([1, 2, 5, 12, rng.randrange(1, 13)])
    _nodes(rng, add, n)
    for k in range(n):
        node = NODES + NODE * k
        t = rng.choice([0, 1, 1, 2, 3, 4, 4, 5, 0x80000000])
        add(node + 0xA0, t, 4)
        if t == 2:
            add(node + 0x8C, NODES + NODE * rng.randrange(12), 4)
        elif t == 4:
            add(node + 0x8C, _flat(rng, add, k), 4)
    add(PKT, rng.randrange(1 << (8 * 0x1000)), 0x1000)
    rets = sorted(PKT + 4 * rng.randrange(0x380) for _ in range(rng.randrange(1, 6)))
    return dict(mem=mem, args=[rng.choice([NODES, NODES, 0]), rng.randrange(1 << 32), PKT, rng.choice([0, 1, 1, 2, 3])],
                rets={'Mesh_BuildPackets': rets, 'SystemError': [0]})


UNITS = [
    dict(name='Model_LinkNodes', entry=0x80022170, source=SRC, ret=32, state=link_state),
    dict(name='ModelNode_InitMatrices', entry=0x80022578, source=SRC, ret=32, state=matrix_state, stubs=STUBS),
    dict(name='FlatMesh_BuildPrims', entry=0x80021D5C, source=SRC, ret=32, state=flat_state),
    dict(name='Model_BuildPackets', nested=[0x800223D8], entry=0x8002254C, source=SRC, ret=32, state=packets_state, stubs=STUBS),
]
