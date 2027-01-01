"""overlay_diff units for the title screen's routines (src/title_retail/title_screen.c)."""
from pathlib import Path
import struct

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'src/title_retail/title_screen.c'
LEDGER = overlay_units.ledger(ROOT / 'decomp/title/retail_ledger.csv')
PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', ROOT / 'include/bag2_options.h', SOURCE])
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['title'])
BSS, END = 0x80191C30, 0x80191CF0
TABLE, LIST, TOP = 0x8006EE88, 0x80150000, 0x80151000
# Title_Update calls its step through g_TitleSteps.
STEPS = {f'step_{a:08X}': (a, ()) for a in (0x80098BF8, 0x80098EA8, 0x8009996C)}


def give_child(uc, regs):
    """Archive_GetChild stores the child's address through its third argument."""
    uc.mem_write(regs[2] & 0x1FFFFFFF, struct.pack('<I', 0x80123450))
    return 1


def stubs_for(name):
    out = overlay_units.callees(IMAGE, LEDGER, PROTOS, name)
    if name == 'Title_Update':
        out.update(STEPS)
    if 'Archive_GetChild' in out:
        out['Archive_GetChild'] = (*out['Archive_GetChild'], give_child)
    return out


def state_for(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        bss = bytearray(rng.randbytes(END - BSS))
        mem = []

        def put(a, v, n=4):
            assert BSS <= a <= END - n, f'{a:08X} is outside the block'
            bss[a - BSS:a - BSS + n] = (v & ((1 << 8 * n) - 1)).to_bytes(n, 'little')

        def mm(a, v, n):
            mem.append((a, v & ((1 << 8 * n) - 1), n))

        put(0x80191C30, pick([0, 0, r(1, 14)]))             # dance view sum
        put(0x80191C34, pick([4, 14, 22]))                  # idle seconds
        put(0x80191C3C, r(0, 2))                            # step
        put(0x80191C40, r(0, 4))                            # cursor
        put(0x80191C44, pick([0, 5, 25, 230, 231, 255, r(0, 255)]))
        put(0x80191C48, r(0, 1))
        put(0x80191C4C, r(0, 1))
        put(0x80191C50, r(0, 30))                           # drop speed
        put(0x80191C90, pick([25, 24, r(-60, 30)]))         # logo and rows
        put(0x80191C94, pick([104, 105, r(100, 260)]))
        put(0x80191CB8, r(0, 0x4000))
        put(0x80191CBC, pick([0, 2, r(0, 24)]))
        put(0x80191CC0, r(0, 1))
        for i in range(2):
            put(0x80191CC8 + 4 * i, pick([0, 19, 20, 21, r(0, 40)]))
        put(0x80191CD4, pick([8, 9, 10, 10]))
        put(0x80191CD8, r(0, 13), 2)
        for i in range(5):
            put(0x80191CE0 + 2 * i, r(0, 400), 2)
        buttons = [0, 0, 0, 0x40, 0x800, 0x1000, 0x4000]
        for side in range(2):
            for off in (0, 2):
                mm(0x8005FD60 + 8 * side + off, pick(buttons + [rng.getrandbits(16)]), 2)
            mm(0x800606FC + 2 * side, pick([0x4100, 0x7300, 0x5300, 0xFF, 0x41FF]), 2)
        for i in range(14):
            mm(0x8006EEE8 + 8 * i, pick([0xFFFF, 0xFFFF, r(0, 0xFFFF)]), 2)
            mm(0x8004F66F + i, r(0, 1), 1)
        mm(0x8008A350, pick([-1, -1, r(0, 30)]), 2)
        if r(0, 2) == 0:                                    # the last frame of the menu: black, song and sound over
            put(0x80191C44, 255)
            put(0x80191C48, 1)
            put(0x80191C4C, pick([1, 1, 1, 0]))
            mm(0x8008A350, -1, 2)
            for i in range(14):
                mm(0x8006EEE8 + 8 * i, 0xFFFF, 2)
        mm(0x8005E7B4, r(6, 9), 4)
        mm(0x8005E7B8, r(0, 40), 4)                         # phase: also the index of the two wobble tables
        mm(0x8005E7BC, pick([0, 1, r(0, 40), 239, 240, 840, 1319, 1320]), 4)
        mm(TABLE, LIST, 4)
        mm(0x8006EE74, TOP, 4)
        mm(0x80052E10, 0x80158000, 4)
        for i in range(8):                                  # the records the archive loader fills at run time
            mm(0x8009C638 + 48 * i + 14, rng.getrandbits(16), 2)
            mm(0x8009C638 + 48 * i + 20, rng.getrandbits(32), 4)
        quad = [r(0, 255), r(0, 255), r(0, 255), r(-99, 500), r(-99, 300), r(0, 255), r(0, 255), r(0, 0xFFFF)]
        args = {
            'Title_DrawMirroredQuad': quad + [r(1, 255), r(1, 240), r(0, 0x1F), r(0, 4), LIST],
            'Title_DrawLogoWobble': quad + [r(1, 255), r(1, 240), r(-20, 300), r(-20, 300), r(0, 0x1F), r(0, 4), r(0, 4), LIST],
        }.get(name, [])
        return dict(mem=mem, bytes=[(BSS, bss), (0x80158000, rng.randbytes(0x800)), (LIST, rng.randbytes(16)),
                                    (TOP, rng.randbytes(16))],
                    args=args, rets={n: [rng.getrandbits(8) for _ in range(16)] for n in PROTOS},
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])
    return make


UNITS = [dict(name=name, entry=LEDGER[name][0], source=source, state=state_for(name), stubs=stubs_for(name),
              ret=PROTOS[name][2], cflags=overlay_units.CFLAGS)
         for name, source in overlay_units.defined([SOURCE], LEDGER).items()]
