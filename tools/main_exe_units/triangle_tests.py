"""main_exe_diff units: triangle tests (src/main_executable_retail/triangle_tests.c).

Retail reconstruction of Triangle_ContainsPoint 800187B0 and Segment_HitPlane 80018998. The four vector helpers use the GTE; they are
stubs here that compute the cross product, the shift and the dot product in Python, so a wrong input changes the result.
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/triangle_tests.c'
POINTS = 0x80100000             # five VECTORs (a, b, c, p0, p1)
OUT = 0x80100100


def _read(uc, a, n=3):
    return struct.unpack(f'<{n}i', bytes(uc.mem_read(a & 0x1FFFFFFF, 4 * n)))


def _write(uc, a, values):
    uc.mem_write(a & 0x1FFFFFFF, b''.join(struct.pack('<I', v & 0xFFFFFFFF) for v in values))


def cross(uc, regs):
    (ax, ay, az), (bx, by, bz) = _read(uc, regs[0]), _read(uc, regs[1])
    _write(uc, regs[2], (ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx))
    return 0


def shorten(n):
    def model(uc, regs):
        v = _read(uc, regs[0], n)
        shift = max(0, max(abs(x).bit_length() for x in v) - 15)
        _write(uc, regs[1], [x >> shift for x in v])
        return 0
    return model


def dot(uc, regs):
    return sum(x * y for x, y in zip(_read(uc, regs[0]), _read(uc, regs[1])))


STUBS = {'OuterProduct0': (0x80047B4C, (('mem', 12), ('mem', 12), 32), cross),
         'Vec_ScaleToShort': (0x80035CFC, (('mem', 12), 32), shorten(3)),
         'Gte_Dot': (0x80035C48, (('mem', 12), ('mem', 12)), dot),
         'Ratio_ScaleToShort': (0x80035D68, (('mem', 8), 32), shorten(2))}


def state(rng, line):
    size = rng.choice([100, 1000, 30000])
    pts = [[rng.randint(-size, size) for _ in range(3)] for _ in range(5)]
    if rng.random() < 0.5:                                          # a point inside, a line that crosses the plane inside
        w = [rng.randint(1, 50) for _ in range(3)]
        pts[3] = [sum(w[i] * pts[i][k] for i in range(3)) // sum(w) + rng.randint(-1, 1) for k in range(3)]
        if line:
            d = [rng.randint(-200, 200) for _ in range(3)]
            pts[4] = [pts[3][k] + d[k] for k in range(3)]
            pts[3] = [pts[3][k] - d[k] for k in range(3)]
    if rng.random() < 0.1:
        pts[4] = list(pts[3])                                       # no direction: the "parallel" exit
    data = b''.join(struct.pack('<4i', *p, rng.randrange(1 << 31)) for p in pts)
    a = [POINTS + 16 * i for i in range(5)]
    return dict(mem=[], bytes=[(POINTS, data), (OUT, rng.randbytes(16))], args=[a[3], a[4], *a[:3], OUT] if line else a[:4])


UNITS = [dict(name='Triangle_ContainsPoint', entry=0x800187B0, source=SRC, ret=32, state=lambda r: state(r, False), stubs=STUBS),
         dict(name='Segment_HitPlane', entry=0x80018998, source=SRC, ret=32, state=lambda r: state(r, True), stubs=STUBS)]
