"""overlay_diff units for the options routines of Title and Options (src/title_retail/options*.c)."""
import struct
from pathlib import Path

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
SOURCES = [ROOT / 'src/title_retail' / name for name in ('options.c', 'options_draw.c', 'options_menu.c')]
LEDGER = overlay_units.ledger(ROOT / 'decomp/title/retail_ledger.csv')
PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', ROOT / 'include/bag2_options.h', *SOURCES])
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['title'])
BSS, END = 0x80191AB8, 0x80191C00
ROWS = 5                                      # rows of the sound page; main list menus are shorter
# What a routine reaches through a function table. Popup state 0 (800951E0) is an empty routine and runs as it is.
TABLES = {'Options_Update': (0x8009311C, 0x8009387C, 0x80094A74),
          'Options_MemoryCardPage': (0x80094AB4, 0x80026038, 0x80025844, 0x8002414C),
          'Options_PopupUpdate': (0x800951E8, 0x800952DC, 0x800956A0, 0x800959CC)}


def give_child(uc, regs):
    """Archive_GetChild stores the child's address through its third argument."""
    uc.mem_write(regs[2] & 0x1FFFFFFF, struct.pack('<I', 0x80123450))
    return 1


def stubs_for(name):
    out = overlay_units.callees(IMAGE, LEDGER, PROTOS, name)
    out.update({f'table_{a:08X}': (a, ()) for a in TABLES.get(name, ())})
    if 'Archive_GetChild' in out:
        out['Archive_GetChild'] = (*out['Archive_GetChild'], give_child)
    return out


# The first batch keeps its states; the later routines read more of the screen's variables.
OLD = set(overlay_units.defined(SOURCES[:1], LEDGER))


def state_for(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        bss = bytearray(rng.randbytes(END - BSS))
        mem = []

        def put(a, v, n):
            assert BSS <= a <= END - n, f'{a:08X} is outside the block'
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
        if name not in OLD:
            mm(0x80191AA8, r(0, 2), 1)                # below the block: 1 and 2 = on the way out
            put(0x80191AB9, {'Options_PopupUpdate': r(0, 5), 'Options_PopupOnOff': r(2, 3)}.get(name, pick([0, 0, 0, 1])), 1)
            put(0x80191AD5, r(0, 2), 1)
            put(0x80191AD7, r(0, 2), 1)
            for i in (3, 4, 5, 6):
                put(0x80191AD5 + i, r(0, 1), 1)
            for i in (4, 5):
                put(0x80191B38 + 4 * i, pick([0, 19, 20, 21, r(0, 40)]), 4)
            put(0x80191B20, r(0, 13), 2)
            put(0x80191B5C, r(0, 1), 4)
            mm(0x8005E7BC, r(0, 3), 4)
            for i in range(14):
                mm(0x8006EEE8 + 8 * i, pick([0xFFFF, 0xFFFF, r(0, 0xFFFF)]), 2)
            # the settings now and as they were on entry, mostly equal
            now = [r(0, 1), r(0, 127), r(0, 0x1000), r(0, 1), pick([1, 1, 0])]
            then = [v if r(0, 7) else v ^ 1 for v in now]
            put(0x80191B60 + 0x10, then[0], 1)
            put(0x80191B60 + 0x12, then[1], 2)
            put(0x80191B60 + 0x14, then[2], 2)
            put(0x80191B60 + 0x16, then[3], 1)
            put(0x80191B60 + 0x80, then[4], 1)
        put(0x80191BEC, pick([180, 184, 250, 251, 252, 255, r(150, 280)]), 4)
        buttons = [0, 0, 0x10, 0x40, 0x1000, 0x2000, 0x4000, 0x8000]
        for side in range(2):
            for off in (0, 2):
                mm(0x8005FD60 + 8 * side + off, pick(buttons + [rng.getrandbits(16)]), 2)
        mm(0x8005E6B8, r(0, 1), 1)
        mm(0x8008A350, r(0, 14), 2)
        mm(0x8006EFA8, r(0, 0x7FFF), 2)
        mm(0x8008A332, r(0, 127), 1)
        if name not in OLD:
            mm(0x8005E6B8, now[0], 1)
            mm(0x8008A332, now[1], 1)
            mm(0x8006EFA8, now[2], 2)
            mm(0x8004F666, now[3], 1)
            mm(0x8004F6D0, now[4], 1)
            mm(0x8008A350, pick([-1, -1, r(0, 14)]), 2)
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
            'Options_DrawScaled': lambda: [r(0, 255), r(0, 255), r(0, 255), r(-99, 500), r(-99, 300), r(0, 255), r(0, 255),
                                           r(0, 0xFFFF), r(0, 255), r(0, 255), r(-20, 300), r(-20, 300), r(0, 0x1F),
                                           r(0, 4), r(0, 1), 0x80150000],
            'Options_DrawSolidRect': lambda: [r(0, 255), r(0, 255), r(0, 255), r(-99, 500), r(-99, 300), r(0, 512),
                                              r(0, 240), r(0, 1)],
            'Options_DrawBlendRect': lambda: [r(0, 255), r(0, 255), r(0, 255), r(-99, 500), r(-99, 300), r(0, 512),
                                              r(0, 240), r(1, 4), r(0, 1)],
            'Options_DrawPanelLayer': lambda: [r(-20, 20), r(-20, 20), r(0, 1)],
            'Options_DrawHeading': lambda: [r(0, 5)],
            'Options_DrawSlider': lambda: [r(-99, 500), r(-99, 300), r(0, 32), r(0, 3)],
            'Options_SliderInput': lambda: [r(0, 1)],
        }.get(name, lambda: [])()
        return dict(mem=mem, bytes=[(BSS, bss), (0x80158000, rng.randbytes(0x400)), (0x80150000, rng.randbytes(16))],
                    args=args, rets={n: [rng.getrandbits(8) for _ in range(16)] for n in PROTOS},
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])
    return make


UNITS = [dict(name=name, entry=LEDGER[name][0], source=source, state=state_for(name),
              stubs=stubs_for(name), ret=PROTOS[name][2],
              cflags=overlay_units.CFLAGS)
         for name, source in overlay_units.defined(SOURCES, LEDGER).items()]
