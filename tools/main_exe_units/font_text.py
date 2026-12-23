"""main_exe_diff units: the bitmap-font text routines (src/main_executable_retail/font_text.c).

PsyQ SetSprt / SetSemiTrans / SetDrawTPage run for real on both sides (the same library bytes); strlen is the BIOS
A(1Bh) call and is modelled.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/font_text.c'
FONT_TABLES, TEXT, PRIMS, OT = 0x80176000, 0x80177000, 0x80178000, 0x8017F000


def font_state(rng, width_only=False):
    """Three fabricated glyph tables ("SF", height, 96 {u, v, width}, some missing), the text (printable, spaces,
    the accent characters, bytes >= 0x80, up to 70 long), the primitive buffer and a 4-entry ordering table."""
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    for t in range(3):
        base = FONT_TABLES + 0x130 * t
        glyphs = bytearray(b'SF' + bytes([rng.choice([8, 10, rng.randrange(256)]), 0]))
        for _ in range(96):
            glyphs += bytes([rng.choice([0xFF, rng.randrange(255), rng.randrange(255)]), rng.randrange(256),
                             rng.choice([0, 5, 8, 9, rng.randrange(256)])])
        add(base, int.from_bytes(glyphs, 'little'), len(glyphs))
        add(0x8005F7A8 + 4 * t, base, 4)
    n = rng.choice([0, 1, 5, 20, 60, 61, 70])
    text = bytes(rng.choice([0x20, 0x41, 0x5E, 0x7E, 0x60, 0x7B, 0x7C, 0x7D, 0x2F, 0x80, 0xFF, rng.randrange(1, 256)])
                 for _ in range(n)) + bytes(1)
    add(TEXT, int.from_bytes(text, 'little'), len(text))
    add(0x80052E10, PRIMS, 4)                                          # g_PrimNext
    add(0x8006EE74, OT, 4)                                             # g_OrderingTableTop
    add(OT, rng.randrange(1 << 128), 16)
    font = rng.choice([0, 1, 2])
    if width_only:
        return dict(mem=mem, args=[TEXT, font | rng.choice([0, 0x100, 0xFF00])])
    args = [rng.randrange(256), rng.randrange(256), rng.randrange(256), rng.randrange(-300, 300) & 0xFFFFFFFF,
            rng.randrange(-300, 300) & 0xFFFFFFFF, rng.choice([0, 3, 15, 16, 19, rng.randrange(0x10000)]),
            rng.choice([0, 1, 2, 3, 4]), font, TEXT]
    return dict(mem=mem, args=args)


def c_strlen(uc, regs):
    data = bytes(uc.mem_read(regs[0] & 0x1FFFFFFF, 256))
    return data.index(0) if 0 in data else 256


UNITS = [
    dict(name='Font_DrawText', entry=0x8001F970, source=SRC, ret=32, state=font_state,
         stubs={'strlen': (0x8004B59C, (32,), c_strlen)}),
    dict(name='Font_TextWidth', entry=0x8001FD40, source=SRC, ret=32, state=lambda rng: font_state(rng, True)),
]
