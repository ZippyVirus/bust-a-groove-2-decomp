"""main_exe_diff units: the routines of src/main_executable_retail/memcard_save.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
XA, VOL, PAD, MC = RD / 'xa_track_map.c', RD / 'xa_volume_native.c', RD / 'pad_read.c', RD / 'memcard_save.c'

# Model state (free RAM, below the runner's stub slots at 80171000)
MODEL_RAM = 0x8016C000
SCRIPT = MODEL_RAM            # per model: counter word, then 63 scripted words (MODEL_RAM + 0x100 * slot)
CARD = 0x8016F000             # memory card file image (1 KB), CARD_POS: the file position
CARD_POS = 0x8016EFF0
W = lambda uc, a: int.from_bytes(uc.mem_read(a & 0x1FFFFFFF, 4), 'little')
PUT = lambda uc, a, v: uc.mem_write(a & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))


def scripted(uc, slot):
    """The next word of model `slot`'s script (63 words, cycled); the counter lives in RAM."""
    base = SCRIPT + 0x100 * slot
    n = W(uc, base)
    PUT(uc, base, n + 1)
    return W(uc, base + 4 + 4 * (n % 63))


def script(mem, slot, values):
    base = SCRIPT + 0x100 * slot
    mem.append((base, 0, 4))
    for i in range(63):
        mem.append((base + 4 + 4 * i, values[i % len(values)] & 0xFFFFFFFF, 4))


def m_open(uc, regs):
    PUT(uc, CARD_POS, 0)
    return scripted(uc, 2)


def m_lseek(uc, regs):
    v = scripted(uc, 3)
    if v != 0xFFFFFFFF:
        PUT(uc, CARD_POS, regs[1])
    return v


def m_read(uc, regs):
    """read(fd, buf, n): the card image from the position; script: n read (low half), bit 16 flips the byte at the
    offset in bits 20..29 (a bad read-back)."""
    v = scripted(uc, 4)
    pos, n = W(uc, CARD_POS) & 0x3FF, min(regs[2], 0x400)
    data = bytearray(uc.mem_read((CARD + pos) & 0x1FFFFFFF, n))
    if v & 0x10000 and n:
        data[(v >> 20) % n] ^= 0x5A
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes(data))
    PUT(uc, CARD_POS, pos + n)
    r = v & 0xFFFF
    return 0xFFFFFFFF if r == 0xFFFF else r


def m_write(uc, regs):
    v = scripted(uc, 5)
    pos, n = W(uc, CARD_POS) & 0x3FF, min(regs[2], 0x400)
    uc.mem_write((CARD + pos) & 0x1FFFFFFF, bytes(uc.mem_read(regs[1] & 0x1FFFFFFF, n)))
    PUT(uc, CARD_POS, pos + n)
    return 0xFFFFFFFF if v == 0xFFFF else v


def rnd(rng, n):
    return rng.randrange(1 << (8 * n))


def fill(mem, a, n, rng):
    mem.append((a, rnd(rng, n), n))


# ---- memory card -----------------------------------------------------------------------------------------------
SAVE = 0x8004F650
CARD_IO = {'open': (0x8004B6FC, (('mem', 20), 32), m_open), 'lseek': (0x8004B70C, (32, 32, 32), m_lseek),
           'read': (0x8004B71C, (32, 32, 32), m_read), 'write': (0x8004B72C, (32, ('mem', 0x400), 32), m_write),
           'close': (0x8004B73C, (32,)),
           'MemCard_Ready': (0x800238C0, (32,)), 'MemCard_Probe': (0x80023814, (32,)),
           'MemCard_FileMissing': (0x80023978, (32,))}


def card_record(rng, valid):
    words = [rnd(rng, 4) for _ in range(63)]
    x = 0
    for w in words:
        x ^= w
    return b''.join(struct.pack('<I', w) for w in words) + struct.pack('<I', x if valid else x ^ (1 << rng.randrange(32)))


def card_state(rng, port_args=True):
    mem = []
    fill(mem, SAVE, 0x84, rng)
    image = bytearray(rnd(rng, 0x400).to_bytes(0x400, 'little'))
    image[0x200:0x300] = card_record(rng, rng.random() < 0.6)
    image[0x300:0x400] = card_record(rng, rng.random() < 0.6)
    mem.append((CARD, int.from_bytes(image, 'little'), 0x400))
    mem.append((CARD_POS, 0, 4))
    mem.append((0x8005285F, rng.choice([1, 1, 2, 0x81, rng.randrange(256)]), 1))   # header block count (signed)
    fd = lambda: rng.choice([3, 3, 3, 0, 0xFFFFFFFF])
    script(mem, 2, [fd() for _ in range(5)] + [3])
    script(mem, 3, [rng.choice([0x200, 0x200, 0xFFFFFFFF, 0])])
    script(mem, 4, [rng.choice([0x400, 0x400, 0x200, 0x200, 0x200, 0xFFFF, 0x10, 0x10400 | rng.randrange(1024) << 20,
                                0x10200 | rng.randrange(512) << 20]) for _ in range(4)])
    script(mem, 5, [rng.choice([0x400, 0x400, 0x400, 0xFFFF, 0x3FF])])
    rets = {'MemCard_Ready': [rng.choice([0, 0, 0, 1, 0xFFFFFFFF])],
            'MemCard_Probe': [rng.choice([0, 0, 0, 1, 2])],
            'MemCard_FileMissing': [rng.choice([0, 1, 0xFFFFFFFF])],
            'close': [rng.randrange(1 << 32)]}
    return dict(mem=mem, args=[rng.choice([0, 0x10, 1])], rets=rets)


def record_state(rng):
    rec = card_record(rng, rng.random() < 0.5)
    if rng.random() < 0.2:
        rec = bytes(252) + rec[252:]
    return dict(mem=[(CARD, int.from_bytes(rec, 'little'), 0x100)], args=[CARD])


UNITS = [
    dict(name='SaveRecord_Bad', entry=0x80023C48, source=MC, ret=32, state=record_state),
    dict(name='MemCard_Save', entry=0x800239CC, source=MC, ret=32, state=card_state, stubs=dict(CARD_IO)),
    dict(name='MemCard_Load', entry=0x80023C90, source=MC, ret=32, state=card_state, stubs=dict(CARD_IO)),
]
