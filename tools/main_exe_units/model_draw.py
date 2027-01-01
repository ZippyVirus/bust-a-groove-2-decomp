"""main_exe_diff units: drawing a node tree (src/main_executable_retail/model_draw.c).

Retail reconstruction of Model_DrawTreeEntry 80029D4C (nested walker 80029C6C) and Model_DrawTreeTypedEntry 8002A2AC (nested walker 8002A00C),
both proven through the wrapper: a walker takes its parent's frame in v0 and has no standard entry. The matrix routines are stubs that
mix their inputs, so that a wrong matrix, scale or order changes what follows. Mesh_Draw (tested in mesh_draw.py) is a stub; its last
three arguments point into the work area on the stack and are not compared.
"""
import importlib.util
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/model_draw.c'
NODES, MATS, LIGHT, PARENT, SCALE = 0x80100000, 0x80140000, 0x80141000, 0x80142000, 0x80143000

_spec = importlib.util.spec_from_file_location('model_tree_units', Path(__file__).with_name('model_tree.py'))
_tree = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_tree)


def _read(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def compose(k):
    def model(uc, regs):
        a, b = _read(uc, regs[0], 32), _read(uc, regs[1], 32)
        uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x + k * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))
        return regs[2]
    return model


def rotate(uc, regs):
    r = _read(uc, regs[0], 8)
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes((r[i % 6] * (i + 1)) & 0xFF for i in range(18)))
    return 0


def scale(uc, regs):
    m, s = struct.unpack('<9H', _read(uc, regs[0], 18)), struct.unpack('<3I', _read(uc, regs[1], 12))
    uc.mem_write(regs[0] & 0x1FFFFFFF, struct.pack('<9H', *((v * s[i % 3] >> 4) & 0xFFFF for i, v in enumerate(m))))
    return 0


LOAD = {'SetLightMatrix': (0x80045F7C, (('mem', 32),)), 'SetRotMatrix': (0x80045F4C, (('mem', 32),)),
        'SetTransMatrix': (0x80045FDC, (('mem', 32),)), 'Mesh_Draw': (0x80029588, (32, 32, ('mem', 32)))}
POSE = {**LOAD, 'RotMatrixZYX': (0x8001EEF8, (('mem', 8), 32), rotate), 'Matrix_ScaleColumns': (0x8001F110, (32, ('mem', 12)), scale),
        'CompMatrix': (0x8004572C, (('mem', 32), ('mem', 32)), compose(3)), 'MulMatrix0': (0x8004561C, (('mem', 32), ('mem', 32)), compose(5))}


def state(rng, pose):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    n = rng.choice([1, 2, 5, 12])
    _tree._nodes(rng, add, n)
    for k in range(n):
        node = NODES + 0xB0 * k
        add(node + 0x28, MATS + 32 * k, 4)
        add(node + 0xA0, rng.choice([0, 1, 1, 2, 2, 3, 4, 0x80000000]), 4)
        add(node + 0x8C, NODES + 0xB0 * rng.randrange(12), 4)
        if rng.random() < 0.7:
            for i in range(3):
                add(node + 8 + 4 * i, rng.choice([0x1000, 0x800, 0x1800, -0x1000, 1]) & 0xFFFFFFFF, 4)
                add(node + 0x18 + 4 * i, rng.randrange(-5000, 5000) & 0xFFFFFFFF, 4)
    add(0x8006EE90, rng.randrange(2), 4)
    add(0x80060CB8, LIGHT, 4)
    root = rng.choice([NODES, NODES, NODES, 0])
    return dict(mem=mem, args=[root, PARENT, SCALE] if pose else [root],
                bytes=[(MATS, rng.randbytes(32 * 12)), (LIGHT, rng.randbytes(32)), (PARENT, rng.randbytes(32)), (0x8005E4D0, rng.randbytes(32)),
                       (SCALE, struct.pack('<4i', *(rng.choice([0x1000, 0x1000, 0x900, -0x2000, rng.randrange(-1 << 31, 1 << 31)]) for _ in range(4))))],
                rets={'Mesh_Draw': [rng.randrange(1 << 32)]})


UNITS = [dict(name='Model_DrawTreeEntry', nested=[0x80029C6C], entry=0x80029D4C, source=SRC, ret=0, state=lambda r: state(r, False), stubs=LOAD),
         dict(name='Model_DrawTreeTypedEntry', nested=[0x8002A00C], entry=0x8002A2AC, source=SRC, ret=0, state=lambda r: state(r, True), stubs=POSE)]
