"""main_exe_diff units: a model file becomes a node tree (src/main_executable_retail/model_load.c).

Retail reconstruction of Mesh_Fixup 80021E24 and Model_LoadNode 80022290. The states build whole files: a random tree, and behind one
another the records of its nodes in the order the routine reads them. A mesh type above 4 is left out: retail then returns whatever
the register held. SystemError (a node type above 4) is a stub.
"""
import importlib.util
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/model_load.c'
NODES, FILE, TEXTURE = 0x80100000, 0x80120000, 0x80170000
PRIM_BYTES = (8, 8, 16, 16, 20, 24, 12, 12, 24, 32, 16, 20, 20, 24, 16, 20, 8, 8, 8, 8, 12, 16, 8, 8, 16, 20, 24, 32, 24, 32, 16, 20)

_spec = importlib.util.spec_from_file_location('model_tree_units', Path(__file__).with_name('model_tree.py'))
_tree = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_tree)


def mesh(rng, kind):
    """One mesh of the given type as it stands in the file, the address fields holding noise."""
    if kind == 3:
        n = rng.choice([0, 1, 9])
        return struct.pack('<I4si', 3, rng.randbytes(4), n) + rng.randbytes(8 * n)
    if kind == 4:
        n, t, q = (rng.choice([0, 1, 7]) for _ in range(3))
        return struct.pack('<I12si2h', 4, rng.randbytes(12), n, t, q) + rng.randbytes(0x34 + 8 * (n + t + q))
    counts = [rng.choice([0, 0, 1, 2, 5]) for _ in range(32)]
    nverts, a, b, out, back = (rng.choice([0, 1, 4]) for _ in range(5))
    head = struct.pack('<I', kind) + rng.randbytes(0x90) + struct.pack('<2i4i32h', nverts, rng.randrange(99), a, b, out, back, *counts)
    groups = b''
    for _ in range(a + b):
        n = rng.choice([0, 1, 3])
        groups += struct.pack('<2I', rng.randrange(1 << 32), n) + rng.randbytes(8 * n)
    rest = nverts * 8, (out + back) * 4 + sum(n * size for n, size in zip(counts, PRIM_BYTES))
    return head + rng.randbytes(0x120 - len(head)) + rng.randbytes(rest[0]) + groups + rng.randbytes(rest[1])


def fixup_state(rng):
    data = mesh(rng, rng.choice([0, 1, 1, 2, 3, 4]))
    return dict(mem=[], bytes=[(FILE, data + rng.randbytes(16))], args=[FILE])


def load_state(rng):
    mem = []
    n = rng.choice([1, 2, 5, 12])
    child, sib = _tree._nodes(rng, lambda a, v, size: mem.append((a, v, size)), n)
    file = bytearray()

    def record(k):
        if k < 0:
            return
        kind = rng.choice([0, 1, 1, 2, 3, 4, 4, 5, 0xFFFFFFFF])
        if kind in (1, 3, 4):
            file.extend(mesh(rng, kind))
        elif kind == 2:
            file.extend(struct.pack('<Ii', 2, rng.randrange(-3, 12)))
        elif kind == 0:
            file.extend(bytes(4))
        else:                                                       # unknown: the transform starts at the type word
            file.extend(struct.pack('<I', kind) + rng.randbytes(36))
            record(sib[k])
            record(child[k])
            return
        file.extend(rng.randbytes(40))
        record(sib[k])
        record(child[k])

    root = rng.choice([0, 0, 0, -1])
    record(root)
    return dict(mem=mem, bytes=[(FILE, bytes(file) + rng.randbytes(16))], args=[NODES if root == 0 else 0, FILE, TEXTURE],
                rets={'SystemError': [0]})


UNITS = [dict(name='Mesh_Fixup', entry=0x80021E24, source=SRC, ret=32, state=fixup_state),
         dict(name='Model_LoadNode', entry=0x80022290, source=SRC, ret=32, state=load_state,
              stubs={'SystemError': (0x8004B64C, (32, 32))})]
