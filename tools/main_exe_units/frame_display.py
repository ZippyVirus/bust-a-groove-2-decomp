"""main_exe_diff units: the main loop (src/main_executable_retail/frame_display.c).
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'

# ---- state helpers ----------------------------------------------------------------------------------------------------
class St:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes_ = rng, [], []

    def m(self, a, v, n):
        self.mem.append((a, v & ((1 << 8 * n) - 1), n))

    def b(self, a, data):
        self.bytes_.append((a, bytes(data)))

    def done(self, args, **kw):
        return dict(mem=self.mem, bytes=self.bytes_, args=args, **kw)

# ---- Game_Main 8001E840 (the loop is cut after a scripted number of state updates) ------------------------------------
GM_SRC = READABLE / 'frame_display.c'
GM_SCRIPT = 0x8016F000                  # +0 updates so far, +4 limit, +8/+C/+10 &g_GlobalState/&g_DrawOTHead/&g_DrawTopHead,
GM_OT = 0x80160000
HANDLERS = [0x8001EBE8, 0x80024B18, 0x8008F858, 0x8008F92C]


def _w(uc, a, v):
    uc.mem_write(a & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))


def _r(uc, a):
    return struct.unpack('<I', bytes(uc.mem_read(a & 0x1FFFFFFF, 4)))[0]


def state_update_model(uc, regs):
    """A state handler stand-in: sets the next g_GlobalState and both buffers' OT/top heads from the script (what an
    update and Frame_Begin leave); on the scripted last update it returns to the harness's sentinel with the entry's
    sp and callee-saved registers, which ends Game_Main's endless loop at the same point on both sides."""
    import main_exe_diff as PE
    from unicorn import mips_const as UR
    n = _r(uc, GM_SCRIPT)
    _w(uc, GM_SCRIPT, n + 1)
    e = GM_SCRIPT + 0x20 + 0x14 * (n % 8)
    _w(uc, _r(uc, GM_SCRIPT + 8), _r(uc, e))
    for k in range(2):
        _w(uc, _r(uc, GM_SCRIPT + 0xC) + 4 * k, _r(uc, e + 4 + 4 * k))
        _w(uc, _r(uc, GM_SCRIPT + 0x10) + 4 * k, _r(uc, e + 0xC + 4 * k))
    if n + 1 >= _r(uc, GM_SCRIPT + 4):
        uc.reg_write(UR.UC_MIPS_REG_RA, PE.RET)
        uc.reg_write(UR.UC_MIPS_REG_SP, PE.SP)
        for i, r in enumerate(PE.SAVED):
            uc.reg_write(r, 0x5A5A0000 + i)
    return 0


def game_main_state(rng):
    st = St(rng)
    st.m(GM_SCRIPT, 0, 4)
    st.m(GM_SCRIPT + 4, rng.choice([1, 2, 3, 4, rng.randint(1, 8)]), 4)
    st.m(GM_SCRIPT + 8, 0x8005E7B4, 4)
    st.m(GM_SCRIPT + 0xC, 0x8005E7D0, 4)
    st.m(GM_SCRIPT + 0x10, 0x8005E698, 4)
    head = lambda: rng.choice([0, GM_OT + 0x4000 + 4 * rng.randrange(0x100), GM_OT + 0x7FFC])
    for k in range(8):
        e = GM_SCRIPT + 0x20 + 0x14 * k
        st.m(e, rng.randrange(4), 4)
        for j in range(4):
            st.m(e + 4 + 4 * j, head(), 4)
    for k, h in enumerate(HANDLERS):
        st.m(0x8004F778 + 4 * k, h, 4)
    st.m(0x8005E6A0, rng.choice([0, 0, 1, rng.randrange(1 << 32)]), 4)
    for a in (0x8005E6CC, 0x8005E7B0, 0x8005E6C8, 0x8005E6C4, 0x8005E6B4, 0x8005E7CC):
        st.m(a, rng.randrange(1 << 32), 4)
    for k in range(2):
        st.m(0x8005E7D0 + 4 * k, head(), 4)
        st.m(0x8005E698 + 4 * k, head(), 4)
    st.b(0x8005E6D0, rng.randbytes(0xB8))
    st.b(0x8005E788, rng.randbytes(0x28))
    st.b(GM_OT, rng.randbytes(0x8000))
    seq = [rng.randrange(1, 4) for _ in range(rng.randint(0, 3))] + [rng.choice([0, 0, -1 & 0xFFFFFFFF])]
    return st.done([], rets={'Timer_Get32': [rng.randrange(1 << 32) for _ in range(5)], 'FUN_80047F88': seq,
                             'rand': [rng.randrange(1 << 15)]},
                   clobber=[rng.randrange(1 << 32) for _ in range(12)])


GM_STUBS = {n: (a, w) for n, a, w in (
    ('FUN_80038268', 0x80038268, ()), ('FUN_80047C0C', 0x80047C0C, (32,)), ('SetDispMask', 0x80047EF0, (32,)),
    ('FUN_80047D80', 0x80047D80, (32,)), ('FUN_80045254', 0x80045254, ()), ('Vram_ClearAll', 0x8001EEAC, ()),
    ('FUN_8004031C', 0x8004031C, ()), ('FUN_800403AC', 0x800403AC, (32,)), ('FUN_80047E90', 0x80047E90, (32,)),
    ('Timer_Init', 0x80022758, ()), ('FUN_80023EE4', 0x80023EE4, ()), ('FUN_80022838', 0x80022838, ()),
    ('FUN_8002CA9C', 0x8002CA9C, ()), ('Xa_Init', 0x8003564C, ()), ('FUN_8002CACC', 0x8002CACC, ()),
    ('Display_Init', 0x8001EDAC, ()), ('Archive_OpenToc', 0x8001F454, (('mem', 10),)), ('FUN_8001F8F0', 0x8001F8F0, ()),
    ('Pad_Read', 0x80022940, (32,)), ('Timer_Get32', 0x800227EC, ()), ('VSync', 0x8004010C, (32,)),
    ('Pad_SetVibration', 0x80022BE4, (32, 32, 32)), ('Timer_Reset', 0x800227C4, ()),
    ('PutDispEnv', 0x800487B8, (32,)), ('DrawOTagEnv', 0x800486AC, (32, 32)),
    ('PutDrawEnv', 0x800485EC, (32,)), ('rand', 0x8004B5DC, ()), ('FUN_80047F88', 0x80047F88, (32,)))}
GM_STUBS.update({f'StateHandler{k}': (a, (), state_update_model) for k, a in enumerate(HANDLERS)})

UNITS = [
    dict(name='Game_Main', entry=0x8001E840, source=GM_SRC, ret=0, state=game_main_state, stubs=GM_STUBS),
]
