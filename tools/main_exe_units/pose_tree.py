"""main_exe_diff units: a posed model's matrices (src/main_executable_retail/pose_tree.c).

Retail reconstruction of ModelTree_ComposeWorld 80013208, ModelTree_FinishWorld 80012E7C and ModelTree_ScaleY 8002BB14
on random trees of up to 10 nodes. The GTE routines (CompMatrix, MulMatrix0, Matrix_ScaleByVector) are stubs that record
the 32-byte matrices (and the 12-byte scale) they are given, and write a deterministic stand-in result (a byte mix of
their inputs) to their output, so the values flowing to the next call and to the children are compared too.
Copy32Bytes runs for real.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/pose_tree.c'
NODES, LOCALS, PARENT, SCALE, LIGHT = 0x80100000, 0x80140000, 0x80177000, 0x80177100, 0x80177200
NODE = 0xB0


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _mix(uc, out, a, b):
    uc.mem_write(out & 0x1FFFFFFF, bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))


def m_comp(uc, regs):                   # m2 = f(m0, m1)
    _mix(uc, regs[2], _rd(uc, regs[0], 32), _rd(uc, regs[1], 32))
    return regs[2]


def m_scale(uc, regs):                  # m = f(m, scale)
    _mix(uc, regs[0], _rd(uc, regs[0], 32), _rd(uc, regs[1], 12) * 3)
    return 0


STUBS = {'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32), 32), m_comp),
         'MulMatrix0': (0x8004561C, (('mem', 32), ('mem', 32), 32), m_comp),
         'Matrix_ScaleByVector': (0x8001337C, (('mem', 32), ('mem', 12)), m_scale)}


def _tree(rng, add, n):
    add(NODES, rng.randrange(1 << (8 * NODE * 10)), NODE * 10)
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
        add(node + 0x28, LOCALS + 0x20 * k, 4)
        for j in range(3):
            add(node + 8 + 4 * j, rng.choice([4096, 4096, 2048, 6000, rng.randrange(-8192, 8192)]) & 0xFFFFFFFF, 4)
    add(LOCALS, rng.randrange(1 << (8 * 0x20 * 10)), 0x20 * 10)


def compose_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _tree(rng, add, rng.choice([1, 2, 4, 10, rng.randrange(1, 11)]))
    add(PARENT, rng.randrange(1 << 256), 32)
    for j in range(3):
        add(SCALE + 4 * j, rng.choice([4096, 3000, rng.randrange(-0x10000, 0x10000)]) & 0xFFFFFFFF, 4)
    add(LIGHT, rng.randrange(1 << 256), 32)
    add(0x80060CB8, LIGHT, 4)
    add(0x8005E4D0, rng.randrange(1 << 256), 32)
    return dict(mem=mem, args=[rng.choice([NODES, NODES, 0]), PARENT, SCALE])


def scale_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _tree(rng, add, rng.choice([1, 3, 10, rng.randrange(1, 11)]))
    k = rng.choice([4096, 2048, 0, -4096, rng.randrange(-0x20000, 0x20000), rng.randrange(1 << 32)])
    return dict(mem=mem, args=[rng.choice([NODES, NODES, 0]), k & 0xFFFFFFFF])


def m_average(uc, regs):                # out (5th argument, on the stack) = f(v0, v1)
    import unicorn.mips_const as R
    sp = uc.reg_read(R.UC_MIPS_REG_SP)
    out = int.from_bytes(uc.mem_read((sp + 0x10) & 0x1FFFFFFF, 4), 'little')
    _mix(uc, out, _rd(uc, regs[0], 12), _rd(uc, regs[1], 12))
    return 0


def m_blend(uc, regs):                  # out (3rd argument) = f(a, b)
    _mix(uc, regs[2], _rd(uc, regs[0], 32), _rd(uc, regs[1], 32))
    return 0


ROOT_STUBS = dict(STUBS, LoadAverage12=(0x800479DC, (('mem', 12), ('mem', 12), 32, 32, 32), m_average),
                  Pose_BlendMatrix=(0x80012140, (('mem', 32), ('mem', 32), 32, 32, 32), m_blend))
ROOTM, POS = 0x80177300, 0x80177400


def root_state(rng):
    st = compose_state(rng)
    st['mem'] += [(ROOTM, rng.randrange(1 << 256), 32), (POS, rng.randrange(1 << 96), 12)]
    blend = rng.choice([0x1000, 0x1000, 0x800, 0x100, 0, 0x1001, 0x7FFF, -1, rng.randrange(-0x2000, 0x2000)])
    st['args'] = [NODES, PARENT, SCALE, ROOTM, blend & 0xFFFFFFFF, POS]
    return st


def pose_state(rng):
    st = root_state(rng)
    st['mem'].append((0x8005E330, rng.randrange(256), 1))
    return st


def pose_node_state(rng):
    st = compose_state(rng)
    st['mem'].append((0x8005E330, rng.choice([0, 1, 250, 255, rng.randrange(256)]), 1))
    return st


UNITS = [
    dict(name='Pose_RootTree', entry=0x80012AE0, source=SRC, ret=0, state=pose_state, stubs=ROOT_STUBS),
    dict(name='Pose_NodeTree', entry=0x80012D34, source=SRC, ret=0, state=pose_node_state, stubs=STUBS),
    dict(name='ModelTree_ComposeRoot', entry=0x80012F84, source=SRC, ret=0, state=root_state, stubs=ROOT_STUBS),
    dict(name='ModelTree_ComposeWorld', entry=0x80013208, source=SRC, ret=0, state=compose_state, stubs=STUBS),
    dict(name='ModelTree_FinishWorld', entry=0x80012E7C, source=SRC, ret=0, state=compose_state, stubs=STUBS),
    dict(name='ModelTree_ScaleY', entry=0x8002BB14, source=SRC, ret=0, state=scale_state),
    dict(name='Object_BuildMatrices', entry=0x80013430, source=SRC, ret=0, state=compose_state, stubs=STUBS),
]
