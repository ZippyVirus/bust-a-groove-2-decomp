"""main_exe_diff units: three 2D drawing helpers (src/main_executable_retail/draw_helpers.c).

Hardware is never run: the library calls are stubs or models that record what they are given.
"""

import struct
from pathlib import Path
import unicorn.mips_const as R
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
DRAW, PAD = RD / 'draw_helpers.c', RD / 'pad_judge_core.c'
FREE = 0x80150000            # fabricated records: 0x80150000..0x8016BFFF
MODEL = 0x8016C000           # model state (compared RAM): scripts, logs
LOG = 0x8016E000             # model logs: count word, then 16-byte entries


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _w(uc, a):
    return int.from_bytes(_rd(uc, a, 4), 'little')


def _put(uc, a, v):
    _wr(uc, a, struct.pack('<I', v & 0xFFFFFFFF))


def _scripted(uc, slot):
    """The next word of model `slot`'s script (63 words, cycled; the counter lives in RAM)."""
    base = MODEL + 0x100 * slot
    n = _w(uc, base)
    _put(uc, base, n + 1)
    return _w(uc, base + 4 + 4 * (n % 63))


def _script(mem, slot, values):
    base = MODEL + 0x100 * slot
    mem.append((base, 0, 4))
    for i in range(63):
        mem.append((base + 4 + 4 * i, values[i % len(values)] & 0xFFFFFFFF, 4))


def _log(uc, data):
    k = _w(uc, LOG)
    _put(uc, LOG, k + 1)
    _wr(uc, LOG + 4 + 16 * (k % 64), bytes(data[:16]).ljust(16, b'\0'))


def _r(rng, n):
    return rng.getrandbits(8 * n)


def _s16(rng):
    return rng.choice([0, 1, -1, 5, 64, 127, 0x7FFF, -0x8000, rng.randrange(-300, 300), rng.randrange(0x10000)])


def _wide(rng, v):
    """A 16-bit argument with random upper bits (the callee narrows it)."""
    return (v & 0xFFFF) | (rng.choice([0, 0, rng.getrandbits(16)]) << 16)


def _clobber(rng):
    return [rng.getrandbits(32) for _ in range(12)]


# ==== drawing (draw_helpers.c) =========================================================================================
PRIM_NEXT, PRIMS, OT = 0x80052E10, FREE + 0x1000, FREE + 0x3000


def m_draw_text(uc, regs):
    """Font_DrawText(r, g, b, x, y, palette, semi, font, text): logs the text (up to its NUL, 12 bytes at most) and
    returns the next scripted width."""
    sp = uc.reg_read(R.UC_MIPS_REG_SP)
    p = _w(uc, sp + 0x20)
    data = _rd(uc, p, 12)
    _log(uc, data[:data.index(0) + 1] if 0 in data else data)
    return _scripted(uc, 0)


DRAW_STUBS = {'Font_DrawText': (0x8001F970, (32,) * 9, m_draw_text)}   # full words: the narrowing is the routine's


def _draw_common(rng, mem):
    mem.append((PRIM_NEXT, PRIMS + 4 * rng.randrange(16), 4))
    mem.append((PRIMS, _r(rng, 0x100), 0x100))
    mem.append((OT, _r(rng, 64), 64))
    mem.append((LOG, 0, 4))
    _script(mem, 0, [rng.choice([0, 8, 40, -1, 0x12345, rng.getrandbits(32)]) for _ in range(3)])


def _number_state(rng):
    mem = []
    _draw_common(rng, mem)
    value = rng.choice([0, 1, 5, 9, 10, 11, 99, 100, 12345, 999999999, 1000000000, 0x7FFFFFFF, -1, -9, -10, -100,
                        -0x7FFFFFFF, -0x80000000, rng.randrange(-100000, 100000), rng.getrandbits(32)])
    args = [_r(rng, 4), _r(rng, 4), _r(rng, 4), _r(rng, 4), _r(rng, 4), _r(rng, 4), _r(rng, 4), _r(rng, 4),
            value & 0xFFFFFFFF]
    return dict(mem=mem, args=args, clobber=_clobber(rng))


def _ft4_state(rng):
    mem = []
    _draw_common(rng, mem)
    scale = rng.choice([0x1000, 0x800, 0x1800, 0x2000, 0x10, 0, -0x1000, rng.randrange(0x4000), rng.getrandbits(32)])
    semi = rng.choice([0, 0, 1, 2, 3, 4, rng.getrandbits(32)])
    args = [_r(rng, 4), _r(rng, 4), _r(rng, 4), _wide(rng, _s16(rng)), _wide(rng, _s16(rng)), _r(rng, 4), _r(rng, 4),
            _r(rng, 4), _wide(rng, rng.choice([8, 16, 31, 32, 64, 255, 256, rng.randrange(-40, 300)])),
            _wide(rng, rng.choice([8, 16, 31, 32, 64, 255, 256, rng.randrange(-40, 300)])), _r(rng, 4),
            scale & 0xFFFFFFFF, semi, OT + 4 * rng.randrange(16)]
    return dict(mem=mem, args=args, clobber=_clobber(rng))


def _tile_state(rng):
    mem = []
    _draw_common(rng, mem)
    rect, col = FREE + 0x800, FREE + 0x810
    mem.append((rect, _r(rng, 8), 8))
    mem.append((col, _r(rng, 3) | rng.choice([0xFF, 0xFF, 0, 1, 2, 3, rng.randrange(256)]) << 24, 4))
    return dict(mem=mem, args=[rect, col, OT + 4 * rng.randrange(16)], clobber=_clobber(rng))


def _rotated_state(rng):
    mem = []
    _draw_common(rng, mem)
    sprite = FREE + 0x800
    mem.append((sprite, _r(rng, 0x18), 0x18))
    for off in (0x10, 0x12):
        mem.append((sprite + off, rng.choice([0, 1, 7, 32, 255, 256, rng.randrange(0x10000)]), 2))
    scale = rng.choice([0, 0x1000, 0x800, 0x2000, rng.randrange(0x4000), rng.getrandbits(32)])
    args = [_r(rng, 4), _r(rng, 4), _r(rng, 4), _wide(rng, _s16(rng)), _wide(rng, _s16(rng)), sprite, scale,
            _wide(rng, rng.choice([0, 0x400, 0x800, 0xC00, rng.randrange(0x10000)])), rng.choice([0, 0, 1, 2, 3, 4]),
            OT + 4 * rng.randrange(16)]
    return dict(mem=mem, args=args, clobber=_clobber(rng))


def _gradient_state(rng):
    mem = []
    _draw_common(rng, mem)
    rect, colours = FREE + 0x800, [FREE + 0x810 + 4 * k for k in range(4)]
    mem.append((rect, _r(rng, 8), 8))
    for c in colours:
        mem.append((c, _r(rng, 3) | rng.choice([0xFF, 0xFF, 0, 1, 2, 3, rng.randrange(256)]) << 24, 4))
    return dict(mem=mem, args=[rect, *colours, OT + 4 * rng.randrange(16)], clobber=_clobber(rng))


UNITS = [
    dict(name='Font_DrawNumber', entry=0x8001FC48, source=DRAW, ret=32, stubs=DRAW_STUBS, state=_number_state),
    dict(name='Tile_AddRect', entry=0x8002E96C, source=DRAW, ret=0, state=_tile_state),
    dict(name='PolyFT4_DrawScaledCentered_Exe', entry=0x8002D68C, source=DRAW, ret=0, state=_ft4_state),
]
UNITS += [
    dict(name='PolyFT4_DrawSpriteRotated', entry=0x8002D868, source=DRAW, ret=0, state=_rotated_state),
    dict(name='PolyG4_AddRect', entry=0x8002EA88, source=DRAW, ret=0, state=_gradient_state),
]
