"""main_exe_diff units: the YES/NO box 80026AC8..80027A7C (src/main_executable_retail/yesno_box.c).

Retail reconstruction of the vanilla USA routines. Each unit runs its routine on a randomized box record, cursor,
pad, font-sheet fields, packet buffer and ordering-table buckets; callees inside the component run for real on both
sides (retail code beside its C), the PsyQ packet setters run for real (library code, same bytes), and Sfx_Play
(proven separately as its own unit) is a stub recording its arguments.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/yesno_box.c'

BOX, CURSOR, RESULT = 0x80060A20, 0x80060A3C, 0x80060A3D
PAD = 0x8005FD60
PRIM_NEXT, OT_PTR, OT_TOP_PTR = 0x80052E10, 0x8006EE88, 0x8006EE74
SHEETS = (0x80052048, 0x80052078)
PRIMS, OT, OT_TOP = 0x80178000, 0x8017F000, 0x8017F100
SFX = {'Sfx_Play': (0x8002D230, (32, 32, 32, 32))}


def _gfx(rng, add):
    """Packet allocator, both ordering tables (bucket 0 holds a random link), stale packet bytes, font sheets."""
    add(PRIM_NEXT, PRIMS, 4)
    add(PRIMS, rng.randrange(1 << (8 * 0x200)), 0x200)
    add(OT_PTR, OT, 4)
    add(OT, rng.randrange(1 << 32), 4)
    add(OT_TOP_PTR, OT_TOP, 4)
    add(OT_TOP, rng.randrange(1 << 32), 4)
    for s in SHEETS:
        add(s + 0xE, rng.choice([0, 0x40, 0x80, rng.randrange(256)]), 1)       # u
        add(s + 0xF, rng.choice([0, 0x80, 0xF0, rng.randrange(256)]), 1)       # v
        add(s + 0x14, rng.choice([0x3C38, 0x3C3B, rng.randrange(0x10000)]), 2)  # clut
        add(s + 0x16, rng.choice([0x000E, 0x001C, rng.randrange(0x10000)]), 2)  # tpage


def _box(rng, add):
    add(BOX, rng.choice([1, 1, 1, 2, 2, 2, 0, 3, 0x80, 0xFF, rng.randrange(256)]), 1)
    add(BOX + 1, rng.randrange(256), 1)
    add(BOX + 2, rng.choice([0x164, rng.randrange(-100, 600) & 0xFFFF, rng.randrange(0x10000)]), 2)
    add(BOX + 4, rng.choice([0xA6, rng.randrange(-100, 600) & 0xFFFF, rng.randrange(0x10000)]), 2)
    add(BOX + 6, rng.choice([0xB, 0xB, 0x10B, rng.randrange(0x10000)]), 2)
    add(BOX + 8, rng.choice([2, 2, 0x302, rng.randrange(0x10000)]), 2)
    add(BOX + 0xA, rng.choice([0, 0, 1, 0x7FFF, 0x8000, 0xFFFF, rng.randrange(0x10000)]), 2)
    add(BOX + 0xC, rng.choice([0, 0, 0, 1, 0x80, 0xFF, rng.randrange(256)]), 1)
    tw, th = rng.choice([0x2E, 0x2E, 0, 0xFF, rng.randrange(256)]), rng.choice([0xA, 0xA, 0, 0xFF, rng.randrange(256)])
    add(BOX + 0xF, tw, 1)
    add(BOX + 0x10, th, 1)
    add(BOX + 0xD, rng.choice([0, 11, 33, 44, tw, max(tw - 1, 0), 250, rng.randrange(256)]), 1)
    add(BOX + 0xE, rng.choice([0, 2, 8, th, max(th - 1, 0), 255, rng.randrange(256)]), 1)
    add(BOX + 0x11, rng.randrange(1 << 8), 1)
    add(CURSOR, rng.choice([0, 1, 0, 1, 2, 0x7F, 0x80, 0xFF, rng.randrange(256)]), 1)
    add(RESULT, rng.randrange(256), 1)


def _pad(rng):
    return rng.choice([0, 0, 0x40, 0x1000, 0x4000, 0x5000, 0x1040, 0x4040, 0xFFFF, rng.randrange(0x10000)])


def open_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _box(rng, add)
    return dict(mem=mem, args=[])


def update_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _gfx(rng, add)
    _box(rng, add)
    for side in range(2):
        add(PAD + 8 * side, rng.randrange(0x10000), 2)       # held: not read
        add(PAD + 8 * side + 2, _pad(rng), 2)                # newly pressed
    return dict(mem=mem, args=[rng.choice([0, 1, 0x100, 0x118, 0xFFFFFF00, rng.randrange(1 << 32)])],
                rets={'Sfx_Play': [rng.randrange(1 << 32)]})


def draw_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _gfx(rng, add)
    _box(rng, add)
    return dict(mem=mem, args=[])


# Arguments are drawn from their declared C types, as an o32 caller passes them (u8/u16 zero-extended, s16
# sign-extended; int any word). Retail additionally re-masks u8/s16 arguments inside the callee, which matters only
# for a caller breaking the ABI; GCC assumes a conforming caller (it merges r | g << 8 into one store).
def _int(rng, lo, hi):
    return rng.choice([rng.randrange(lo, hi), rng.randrange(lo, hi), rng.randrange(1 << 32)]) & 0xFFFFFFFF


def _u8(rng):
    return rng.choice([0, 0x80, 0xD8, 0xFF, rng.randrange(256)])


def _s16(rng, lo, hi):
    return rng.choice([rng.randrange(lo, hi), rng.randrange(lo, hi), rng.randrange(-0x8000, 0x8000)]) & 0xFFFFFFFF


def _u16(rng):
    return rng.randrange(0x10000)


def frame_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _gfx(rng, add)
    args = [_int(rng, -100, 600), _int(rng, -100, 600), _int(rng, 0, 256), _int(rng, 0, 256),
            _u8(rng), _u8(rng), _u8(rng), rng.randrange(1 << 32)]
    return dict(mem=mem, args=args)


def fill_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _gfx(rng, add)
    args = [_u8(rng), _u8(rng), _u8(rng), _s16(rng, -100, 600), _s16(rng, -100, 600), _s16(rng, 0, 300),
            _s16(rng, 0, 300), rng.choice([0, 1, 0xFF, _u8(rng)])]
    return dict(mem=mem, args=args)


def quad_state(rng):
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    _gfx(rng, add)
    args = [_u8(rng), _u8(rng), _u8(rng), _s16(rng, -100, 600), _s16(rng, -100, 600), _u8(rng), _u8(rng),
            _u16(rng), _s16(rng, 0, 64), _s16(rng, 0, 64), _s16(rng, 0, 300), _s16(rng, 0, 300), _u16(rng),
            rng.choice([0, 0, 1, 2, 3, 4, 0x100, rng.randrange(1 << 32)]),
            rng.choice([0, 0, 1, 0x100, rng.randrange(1 << 32)]),
            rng.choice([OT, OT_TOP])]
    return dict(mem=mem, args=args)


UNITS = [
    dict(name='Dialog_OpenYesNo', entry=0x80026AC8, source=SRC, ret=0, state=open_state),
    dict(name='Dialog_UpdateYesNo', entry=0x80026B28, source=SRC, ret=32, state=update_state, stubs=SFX),
    dict(name='Dialog_DrawYesNo', entry=0x80026D94, source=SRC, ret=0, state=draw_state),
    dict(name='Prim_FillRect', entry=0x80027060, source=SRC, ret=0, state=fill_state),
    dict(name='Dialog_DrawFrame', entry=0x80027190, source=SRC, ret=0, state=frame_state),
    dict(name='Prim_DrawTexturedQuad', entry=0x8002788C, source=SRC, ret=0, state=quad_state),
]
