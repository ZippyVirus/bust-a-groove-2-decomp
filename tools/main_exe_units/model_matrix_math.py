"""main_exe_diff units: the matrix leaf routines (src/main_executable_retail/model_matrix_math.c).

The C computes with the CPU what retail computes on the GTE, so memory and the return value are compared; the GTE
command trace and final register file are not (compare_gte=False).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/model_matrix_math.c'
A, B, OUT = 0x80100000, 0x80100100, 0x80100200


def matrix_state(rng):
    mem = []
    for address in (A, B, OUT):
        for i in range(10):
            mem.append((address + i * 2, rng.randrange(-32768, 32768), 2))
        for i in range(3):
            mem.append((address + 0x14 + i * 4, rng.randrange(-0x1000000, 0x1000000), 4))
    return dict(mem=mem, args=[A, B, rng.choice((OUT, OUT, A, B))])


def scale_state(rng):
    state = matrix_state(rng)
    state['mem'].extend((B + 4 * i, rng.getrandbits(32), 4) for i in range(3))
    state['args'] = [A, B]
    return state





UNITS = [dict(name=name, entry=entry, source=SRC, state=state, ret=32,
              gte=dict(ref=[(entry, end)], compare_gte=False))
         for name, entry, end, state in (('MulMatrix0', 0x8004561C, 0x80045728, matrix_state),
                                         ('CompMatrix', 0x8004572C, 0x8004588C, matrix_state),
                                         ('Matrix_ScaleByVector', 0x8001337C, 0x80013430, scale_state))]
UNITS += [
    dict(name=name, entry=entry, source=SRC, state=scale_state, ret=32, gte=dict(ref=[(entry, entry + 180)], compare_gte=False))
    for name, entry in (('Matrix_ScaleColumns', 0x8001F110), ('Matrix_ScaleRows', 0x8001F1C4))
]
