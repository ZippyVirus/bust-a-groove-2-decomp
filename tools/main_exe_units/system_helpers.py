"""main_exe_diff units: memory-card event and sound helpers (src/main_executable_retail/system_helpers.c).

Retail reconstruction of MemCard_WaitHwEvent 80023720, MemCard_ClearHwEvents 800237BC, Sound_SetReverbDepth 8002D518 and
Sound_SetCdReverb 8002D614. BIOS / library calls are stubs: TestEvent returns a scripted sequence (always containing a
1 so the wait ends), SpuSetCommonAttr's model copies the two fields the routine sets (mask, CD reverb) to a compared RAM
slot (the rest of the stack structure is not written by either side).
"""
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/system_helpers.c'
SEEN = 0x80177F00


def m_spu(uc, regs):
    a = regs[0] & 0x1FFFFFFF
    data = bytes(uc.mem_read(a, 4)) + bytes(uc.mem_read(a + 0x14, 4))
    uc.mem_write(SEEN & 0x1FFFFFFF, data)
    return 0


STUBS = {'TestEvent': (0x8004B68C, (32,)), 'SsUtSetReverbDepth': (0x8003C13C, (16, 16)),
         'SpuSetCommonAttr': (0x8003915C, (32,), m_spu)}


def events_state(rng):
    mem = [(0x800608F0 + 4 * k, rng.randrange(1 << 32), 4) for k in range(4)]
    seq = [rng.choice([0, 0, 0, 2, 0xFFFFFFFF]) for _ in range(rng.randrange(0, 9))] + [1]
    return dict(mem=mem, args=[], rets={'TestEvent': seq})


def reverb_state(rng):
    s16 = lambda: rng.choice([0, 0x10, 0x7F, 0x7FFF, -1, -0x8000, rng.randrange(-0x8000, 0x8000)]) & 0xFFFFFFFF
    return dict(mem=[(0x8005E6B8, rng.choice([0, 1, 1, 2, 0xFF]), 1)], args=[s16(), s16()])


def cdrev_state(rng):
    return dict(mem=[(SEEN, rng.randrange(1 << 64), 8)], args=[rng.choice([0, 1, 1, 2, 0xFFFFFFFF, rng.randrange(1 << 32)])])


UNITS = [
    dict(name='MemCard_WaitHwEvent', entry=0x80023720, source=SRC, ret=32, state=events_state, stubs=STUBS),
    dict(name='MemCard_ClearHwEvents', entry=0x800237BC, source=SRC, ret=0, state=events_state, stubs=STUBS),
    dict(name='Sound_SetReverbDepth', entry=0x8002D518, source=SRC, ret=0, state=reverb_state, stubs=STUBS),
    dict(name='Sound_SetCdReverb', entry=0x8002D614, source=SRC, ret=0, state=cdrev_state, stubs=STUBS),
]
