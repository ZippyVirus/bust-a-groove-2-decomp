"""overlay_diff units for the options routines of Title and Options (src/title_retail/options.c)."""
from pathlib import Path

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'src/title_retail/options.c'
LEDGER = overlay_units.ledger(ROOT / 'decomp/title/retail_ledger.csv')
PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', ROOT / 'include/bag2_options.h', SOURCE])
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['title'])
BSS, END = 0x80191AB8, 0x80191C00
ROWS = 5                                      # rows of the sound page; main list menus are shorter


def state_for(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        bss = bytearray(rng.randbytes(END - BSS))
        mem = []

        def put(a, v, n):
            bss[a - BSS:a - BSS + n] = (v & ((1 << 8 * n) - 1)).to_bytes(n, 'little')

        def mm(a, v, n):
            mem.append((a, v & ((1 << 8 * n) - 1), n))

        put(0x80191AB8, r(0, 2), 1)
        put(0x80191AB9, pick([0, 0, 1, 4]), 1)
        for i in range(4):
            put(0x80191AD5 + i, r(0, ROWS - 1), 1)
        put(0x80191ADA, r(0, 1), 1)
        put(0x80191B1A, r(0, 1), 1)
        put(0x80191B1B, r(0, 1), 1)
        put(0x80191B1C, r(0, 11), 2)
        put(0x80191B1E, r(0, 2), 2)
        for i in range(4):
            put(0x80191B38 + 4 * i, pick([0, 19, 20, 21, r(0, 40)]), 4)
        put(0x80191B28, r(0, 1), 4)
        put(0x80191B30, pick([0, 9, 10, 19, 20, r(0, 40)]), 4)
        put(0x80191B50, r(0, 3), 4)
        put(0x80191B54, r(0, 34), 4)
        put(0x80191B58, r(0, 1), 1)
        for a in (0x80191AF0, 0x80191BE4, 0x80191BE8, 0x80191AEC):
            put(a, pick([0, 0, 1]), 4)
        put(0x80191AF4, r(-2, 2), 4)
        for a in (0x80191AC4, 0x80191AC8, 0x80191ACC, 0x80191AD0, 0x80191AF8, 0x80191AFC):
            put(a, r(0, 200), 4)
        put(0x80191BEC, pick([180, 184, 250, 251, 252, 255, r(150, 280)]), 4)
        buttons = [0, 0, 0x10, 0x40, 0x1000, 0x2000, 0x4000, 0x8000]
        for side in range(2):
            for off in (0, 2):
                mm(0x8005FD60 + 8 * side + off, pick(buttons + [rng.getrandbits(16)]), 2)
        mm(0x8005E6B8, r(0, 1), 1)
        mm(0x8008A350, r(0, 14), 2)
        mm(0x8006EFA8, r(0, 0x7FFF), 2)
        mm(0x8008A332, r(0, 127), 1)
        for a in (0x8004F667, 0x8004F668):
            mm(a, r(0, 1), 1)
        mm(0x8006EE88, 0x80150000, 4)
        mm(0x8006EE74, 0x80151000, 4)
        mm(0x80052E10, 0x80158000, 4)
        # the sprite records the archive loader fills at run time
        for i in range(24):
            for base in (0x8009BEF8, 0x8009BFE8, 0x8009C0A8):
                mem.append((base + 48 * i + 14, rng.getrandbits(16), 2))
                mem.append((base + 48 * i + 20, rng.getrandbits(32), 4))
        args = {
            'Options_DrawCursor': lambda: [r(0, 3)],
            'Options_InputUp': lambda: [r(0, 3)], 'Options_InputDown': lambda: [r(0, 3)],
            'Options_PopupInputUp': lambda: [r(0, 3)], 'Options_PopupInputDown': lambda: [r(0, 3)],
            'Options_DrawPopupFrame': lambda: [r(-99, 500), r(-99, 300), r(0, 300), r(0, 200), r(0, 255),
                                               r(0, 255), r(0, 255), r(0, 7)],
        }.get(name, lambda: [])()
        return dict(mem=mem, bytes=[(BSS, bss), (0x80158000, rng.randbytes(0x400)), (0x80150000, rng.randbytes(16))],
                    args=args, rets={n: [rng.getrandbits(8) for _ in range(16)] for n in PROTOS},
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])
    return make


UNITS = [dict(name=name, entry=LEDGER[name][0], source=source, state=state_for(name),
              stubs=overlay_units.callees(IMAGE, LEDGER, PROTOS, name), ret=PROTOS[name][2],
              cflags=overlay_units.CFLAGS)
         for name, source in overlay_units.defined([SOURCE], LEDGER).items()]
