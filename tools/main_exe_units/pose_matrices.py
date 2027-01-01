"""main_exe_diff units: node-tree and joint-matrix helpers (src/main_executable_retail/pose_matrices.c).

Retail reconstruction of Pose_SampleMatrices 800129DC, Pose_CopyValidMatrices 800135AC
and Model_CountNodes 80029FE4 (with its nested walker 80029F88). RotMatrixZYX is a stub that
records its inputs and writes a deterministic stand-in output; Copy32Bytes runs for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/pose_matrices.c'
NODES, SAMPLE, OUT, MAP, SRCM = 0x80100000, 0x80120000, 0x80140000, 0x80177000, 0x80150000
NODE = 0xB0


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def m_rot(uc, regs):                    # writes the 3x3 part (18 bytes), like the real routine
    a = _rd(uc, regs[0], 8)
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes((a[i % 8] * 7 + i) & 0xFF for i in range(18)))
    return 0


STUBS = {'RotMatrixZYX': (0x8001EEF8, (('mem', 8), 32), m_rot)}


def _tree(rng, add, n):
    add(NODES, rng.randrange(1 << (8 * NODE * 12)), NODE * 12)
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
        add(NODES + NODE * k + 0x94, ptr(sib[k]), 4)
        add(NODES + NODE * k + 0x98, ptr(child[k]), 4)


def sample_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    add(SAMPLE, rng.randrange(1 << (8 * 0x800)), 0x800)
    for ch in range(32):                                    # channel-present words (some zero)
        add(SAMPLE + 0x180 + (ch + 1) * 12, rng.choice([0, 0, 1, rng.randrange(1 << 32)]), 4)
    joint_map = bytes(rng.choice([0xFF, rng.randrange(32), rng.randrange(32)]) for _ in range(30))
    add(MAP, int.from_bytes(joint_map, 'little'), 30)
    add(OUT, rng.randrange(1 << (8 * 0x400)), 0x3C0)
    return dict(mem=mem, args=[SAMPLE, OUT, MAP])


def copy_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    add(SRCM, rng.randrange(1 << (8 * 0x3C0)), 0x3C0)
    add(OUT, rng.randrange(1 << (8 * 0x3C0)), 0x3C0)
    for i in range(30):
        if rng.random() < 0.4:
            add(SRCM + 0x20 * i + 0x14, 0x80000000, 4)
    return dict(mem=mem, args=[SRCM, OUT])


def count_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    n = rng.choice([1, 2, 7, 12, rng.randrange(1, 13)])
    _tree(rng, add, n)
    roots = [NODES, NODES, 0] + ([NODES + NODE] if n > 1 else [])   # node 1 roots a subtree only if it exists
    return dict(mem=mem, args=[rng.choice(roots)])


UNITS = [
    dict(name='Pose_SampleMatrices', entry=0x800129DC, source=SRC, ret=0, state=sample_state, stubs=STUBS),
    dict(name='Pose_CopyValidMatrices', entry=0x800135AC, source=SRC, ret=0, state=copy_state),
    dict(name='Model_CountNodes', nested=[0x80029F88], entry=0x80029FE4, source=SRC, ret=32, state=count_state),
]
