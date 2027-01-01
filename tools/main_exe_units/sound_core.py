"""main_exe_diff units: the sound-bank and SFX-voice helpers (src/main_executable_retail/sound_core.c).

Hardware is never run: the library calls are stubs or models that record what they are given.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
SOUND, XA, FRAME = RD / 'sound_core.c', RD / 'xa_control.c', RD / 'frame_core.c'
FREE = 0x80150000            # fabricated records: 0x80150000..0x8016BFFF
MODEL = 0x8016C000           # model state (compared RAM): scripts, logs


def _rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _w(uc, a):
    return int.from_bytes(_rd(uc, a, 4), 'little')


def _put(uc, a, v):
    _wr(uc, a, struct.pack('<I', v & 0xFFFFFFFF))


def _r(rng, n):
    return rng.getrandbits(8 * n)


def _s16(rng):
    return rng.choice([0, 1, -1, 5, 64, 127, 0x7FFF, -0x8000, rng.randrange(-300, 300), rng.randrange(0x10000)])


def _wide(rng, v):
    """A 16-bit argument with random upper bits (the callee narrows it)."""
    return (v & 0xFFFF) | (rng.choice([0, 0, rng.getrandbits(16)]) << 16)


def _clobber(rng):
    return [rng.getrandbits(32) for _ in range(12)]


# ==== sound (sound_core.c) =============================================================================================
SFX_TABLE, SFX_COUNT, BANK_VAB, BANK_COUNT = 0x80080678, 0x8006EE98, 0x8006EEA0, 0x8006EEE0
BANK_CURRENT, SLOTS, VSTATUS = 0x80080670, 0x8006EEE8, 0x8006EEC8
MASTER, OPTION, SOUND_MODE = 0x8006EFA8, 0x80080BA0, 0x8005E6B8
STATUS_SRC = MODEL + 0x800    # the 24 status bytes SpuGetAllKeysStatus "reads from the SPU"


def m_keys_status(uc, regs):
    """SpuGetAllKeysStatus(status): the state's 24 bytes, a different set on each call."""
    k = _w(uc, STATUS_SRC)
    _put(uc, STATUS_SRC, k + 1)
    _wr(uc, regs[0], _rd(uc, STATUS_SRC + 4 + 24 * (k % 2), 24))
    return 0


SOUND_STUBS = {
    'Sound_RegisterBankSfx': (0x8002CBE0, (32, 32, 32, 32)),
    'SsVabClose': (0x8003F27C, (16,)),
    'SsUtAllKeyOff': (0x8003B09C, (16,)),
    'SpuGetAllKeysStatus': (0x80038400, (32,), m_keys_status),
    'SsUtKeyOffV': (0x8003C0C8, (16,)),
    'SsUtSetVVol': (0x8003CD2C, (32, 32, 32)),
    'SsUtSetReverbType': (0x8003CB7C, (16,)),
    'SsUtReverbOn': (0x8003CD0C, ()),
    'Sound_SetReverbDepth': (0x8002D518, (16, 16)),
    'SsSetRVol': (0x800398DC, (32, 32)),
}


def _sound_common(rng, mem):
    count = rng.choice([0, 1, 2, 3, 5, 8, 12, 16, rng.randrange(20), rng.randrange(40)])
    mem.append((BANK_COUNT, count, 4))
    for i in range(10):                                    # 10 words: the voice status bytes follow at 8006EEC8
        mem.append((BANK_VAB + 4 * i, rng.choice([i, rng.randrange(16), rng.getrandbits(32)]), 4))
    vab, ids = 0, []
    for i in range(0x6E):                                  # SFX entries in bank order (vab ascending), some noise
        if rng.random() < 0.08:
            vab += 1
        v = rng.choice([vab] * 6 + [rng.randrange(-2, 20), rng.randrange(0x10000)])
        mem.append((SFX_TABLE + 12 * i, v & 0xFFFF, 2))
        mem.append((SFX_TABLE + 12 * i + 2, _r(rng, 10), 10))
    mem.append((SFX_COUNT, rng.choice([0, 5, 40, 109, 110, rng.randrange(111), rng.getrandbits(32)]), 4))
    mem.append((BANK_CURRENT, _r(rng, 4), 4))
    for s in range(24):
        mem.append((SLOTS + 8 * s, rng.choice([0xFFFF, 0xFFFF, 0x8001, 0x0003, 0x8000 | rng.randrange(16),
                                               rng.randrange(0x10000)]), 2))
        mem.append((SLOTS + 8 * s + 2, _r(rng, 6), 6))
    mem.append((VSTATUS, _r(rng, 24), 24))
    mem.append((MASTER, rng.choice([0, 64, 127, 0x7FFF, -1 & 0xFFFF, rng.randrange(0x10000)]), 2))
    mem.append((OPTION, rng.choice([0, 64, 127, 0x7FFF, -1 & 0xFFFF, rng.randrange(0x10000)]), 2))
    mem.append((SOUND_MODE, rng.choice([0, 0, 1, 1, 2, rng.randrange(256)]), 1))
    mem.append((STATUS_SRC, 0, 4))
    for k in range(48):
        mem.append((STATUS_SRC + 4 + k, rng.choice([0, 1, 2, 3, 0, 1, rng.randrange(256)]), 1))


def _sound_state(rng, args, rets=None):
    mem = []
    _sound_common(rng, mem)
    st = dict(mem=mem, args=args(rng), clobber=_clobber(rng))
    st['rets'] = rets(rng, st) if rets else {n: [rng.choice([0, 0, 1, -1, rng.getrandbits(32)]) for _ in range(5)]
                                              for n in SOUND_STUBS}
    return st


def _group_state(rng):
    mem = []
    _sound_common(rng, mem)
    g = FREE
    n = rng.choice([0, 1, 2, 3, 5, 8, 0x40, rng.randrange(12), rng.randrange(0x2000)])
    words = 3 * n + rng.choice([0, 0, 0, 1, 2])            # a count that is not a multiple of 3 rounds down
    mem.append((g, _r(rng, 4), 4))
    mem.append((g + 4, words, 4))
    for i in range(min(3 * n + 70, 400)):
        mem.append((g + 8 + 4 * i, rng.choice([rng.randrange(0x40000), rng.getrandbits(32)]), 4))
    if n > 100:                                            # the entries a large group's index reads
        for t in range(3):
            for i in range(70):
                mem.append((g + 8 + 4 * (t * n + i), rng.getrandbits(32), 4))
    index = rng.choice([0, 1, n - 1, n, n + 1, rng.randrange(max(1, min(n, 64))), rng.randrange(66),
                        0xFFFFFFFF, 0x80000000]) & 0xFFFFFFFF
    if index >= 66 and index < 0x80000000:
        index = 65
    return dict(mem=mem, args=[g, index], clobber=_clobber(rng),
                rets={'Sound_RegisterBankSfx': [rng.choice([0, 3, -1, 0x7FFF, 0x8000, rng.getrandbits(32)])]})


def _close_args(rng):
    return [_wide(rng, rng.choice([0, 1, 2, 3, 4, 6, 8, 15, 16, -1, -2, rng.randrange(20), rng.randrange(-3, 40)]))]


def _slot_args(rng, k):
    slot = rng.choice([rng.randrange(24)] * 6 + [rng.randrange(-4, 30), rng.randrange(-200, 200)])
    return [_wide(rng, slot)] + [_wide(rng, _s16(rng)) for _ in range(k)]


def _reverb_rets(rng, st):
    t = (st['args'][0] & 0xFFFF)
    t = t - 0x10000 if t & 0x8000 else t
    return {'SsUtSetReverbType': [rng.choice([t, t, t, t & 0xFFFF, rng.randrange(-2, 10), rng.getrandbits(32)])],
            'SsSetRVol': [rng.getrandbits(32)], 'Sound_SetReverbDepth': [rng.getrandbits(32)]}


def _reverb_args(rng):
    return [_wide(rng, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1, rng.randrange(0x10000)])),
            _wide(rng, _s16(rng)), _wide(rng, _s16(rng))]


# ---- Sound_Reset, Sound_RegisterBankSfx, Sfx_SetSlotPitch -------------------------------------------------------------
HEAP, HEAP_SIZE, EFFECTS = 0x8006EFB0, 0x116C0, FREE


def m_tone(uc, regs):
    """SsUtGetVagAtr(bank, program, tone, attr): 32 bytes that depend on the bank and the program."""
    _wr(uc, regs[3], bytes((regs[0] * 31 + regs[1] * 7 + i * 5) & 0xFF for i in range(32)))
    return 0


def m_memcpy(uc, regs):
    if regs[2]:
        _wr(uc, regs[0], _rd(uc, regs[1], regs[2]))
    return regs[0]


REGISTER_STUBS = {
    'memcpy': (0x8004B5BC, (32, 32, 32), m_memcpy),      # Memcpy_Fast's own way out for odd addresses
    'SsVabOpenHead': (0x8003F6AC, (32, 16)), 'SsVabTransBody': (0x8003FE7C, (32, 16)),
    'SsVabTransCompleted': (0x8004002C, (16,)), 'SsUtGetVagAtr': (0x8003BB1C, (16, 16, 16, 32), m_tone),
    'SystemError': (0x8004B64C, (8, 32)), 'SsSetMVol': (0x8003988C, (16, 16)), 'SsSetMono': (0x8003F25C, ()),
    'SsSetStereo': (0x8003F26C, ()), 'Sound_SetCdReverb': (0x8002D614, (32,)), 'SsUtAllKeyOff': (0x8003B09C, (16,)),
    'SsUtChangePitch': (0x8003B9EC, (16,) * 7)}


def _register_state(rng):
    size = rng.choice([0, 4, 0x20, 0x220, rng.randrange(0x400)])
    cursor = HEAP + rng.choice([0, 0x1000, HEAP_SIZE - size, HEAP_SIZE - size + 4, rng.randrange(0, 0x8000, 4)])
    count = rng.choice([0, 1, 5, 20, rng.randrange(40)])
    bank = rng.choice([0, 1, 3, 15, 0xFFFFFFFF, 0xFFFF])
    mem = [(BANK_CURRENT, cursor, 4), (BANK_COUNT, rng.randrange(7), 4), (EFFECTS, count, 4),
           (SFX_COUNT, rng.choice([0, 10, 0x6D - count, 0x6E - count]), 4)]
    rets = {'SsVabOpenHead': [bank], 'SsVabTransBody': [rng.choice([bank, bank, bank, 0xFFFFFFFF])],
            'SsVabTransCompleted': [rng.choice([1, 0, 0xFFFFFFFF])]}
    return dict(mem=mem, bytes=[(EFFECTS + 4, rng.randbytes(8 * 40)), (FREE + 0x1000, rng.randbytes(0x420))], rets=rets,
                args=[FREE + 0x1000, size, FREE + 0x2000, EFFECTS], clobber=_clobber(rng))


def _reset_state(rng):
    mem = [(SOUND_MODE, rng.choice([0, 1, 1, 2]), 1), (BANK_COUNT, _r(rng, 4), 4), (SFX_COUNT, _r(rng, 4), 4)]
    return dict(mem=mem, args=[], clobber=_clobber(rng),
                bytes=[(SFX_TABLE, rng.randbytes(0x6E * 12)), (SLOTS, rng.randbytes(24 * 8)), (BANK_VAB, rng.randbytes(40))])


def _pitch_state(rng):
    mem = [(SLOTS + 2 * k, rng.choice([0xFFFF, 0x8003, _r(rng, 2)]) if k % 4 == 0 else _r(rng, 2), 2) for k in range(96)]
    return dict(mem=mem, args=[_wide(rng, rng.randrange(24)), _wide(rng, _s16(rng))], clobber=_clobber(rng),
                rets={'SsUtChangePitch': [rng.choice([0, 0xFFFFFFFF, _r(rng, 4)])]})


UNITS = [
    dict(name='Sound_OpenBankGroup', entry=0x8002CDF4, source=SOUND, ret=32, state=_group_state, stubs=SOUND_STUBS),
    dict(name='Sound_CloseBanksFrom', entry=0x8002CE88, source=SOUND, ret=0, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, _close_args)),
    dict(name='Sfx_StopAll', entry=0x8002CF88, source=SOUND, ret=0, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, lambda r: [])),
    dict(name='Sound_UpdateVoiceSlots', entry=0x8002CFCC, source=SOUND, ret=0, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, lambda r: [])),
    dict(name='Sfx_StopVoice', entry=0x8002D2DC, source=SOUND, ret=32, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, lambda r: _slot_args(r, 0))),
    dict(name='Sfx_SetSlotVolume', entry=0x8002D3C0, source=SOUND, ret=32, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, lambda r: _slot_args(r, 2))),
    dict(name='Sound_SetReverb', entry=0x8002D494, source=SOUND, ret=32, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, _reverb_args, _reverb_rets)),
    dict(name='Sound_SetMixLevel', entry=0x8002D574, source=SOUND, ret=32, stubs=SOUND_STUBS,
         state=lambda rng: _sound_state(rng, lambda r: [_wide(r, _s16(r)), _wide(r, _s16(r))])),
]
UNITS += [
    dict(name='Sound_Reset', entry=0x8002CACC, source=SOUND, ret=0, state=_reset_state, stubs=REGISTER_STUBS),
    dict(name='Sound_RegisterBankSfx', entry=0x8002CBE0, source=SOUND, ret=32, state=_register_state, stubs=REGISTER_STUBS),
    dict(name='Sfx_SetSlotPitch', entry=0x8002D33C, source=SOUND, ret=32, state=_pitch_state, stubs=REGISTER_STUBS),
]
