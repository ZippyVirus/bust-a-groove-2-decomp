"""main_exe_diff units: the routines of src/main_executable_retail/overlay_loader.c.
"""

import struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
FREE = 0x80150000            # free RAM for fabricated records: 0x80150000..0x8016FFFF

# ==== MISC (begin) ====================================================================================================
_M_LOG = 0x8016F800          # what modelled stubs saw (compared RAM)


def _M_rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _M_wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _M_rand(rng, n):
    return rng.getrandbits(8 * n)


# ---- ModeOverlay_Load 8002A6C0 (readable/overlay_loader.c, Mode_LoadOverlay) ----------------------------------------
# The staging buffers are separate locals. Where a compiler puts them in the frame is its own choice (the retail compiler's
# build of this C is byte-exact, which proves retail's addresses), so the modelled stubs log which buffer each call gets:
# 1, 2, 3 in order of first use, and +0x100 when it starts inside one of the two large ones. LOG is compared RAM.
# Archive_LoadEntry writes the next scripted header word (garbage, then the magic the mode wants)
# and 12 header bytes; IsDbiMagic / IsBpeMagic run natively; Bpe_Decompress writes a header derived from its source;
# Overlay_Install (it ends in the BIOS cache flush) records the 16 header bytes and the destination.
_M_BUFFERS = []                # the buffers seen in this run, in order of first use
_M_ML_SCRIPT = FREE + 0x100


def _M_ml_log(uc, ptrs):
    n = struct.unpack('<I', _M_rd(uc, _M_LOG, 4))[0]
    if n == 0:
        _M_BUFFERS.clear()
    for p in ptrs:
        if p not in _M_BUFFERS:
            _M_BUFFERS.append(p)
    for k, p in enumerate(ptrs):
        close = any(0 < p - q < 0xA820 for q in _M_BUFFERS[:2])      # the first two are the large ones
        _M_wr(uc, _M_LOG + 8 + 4 * ((n * 3 + k) % 60), struct.pack('<I', _M_BUFFERS.index(p) + 1 + 0x100 * close))
    _M_wr(uc, _M_LOG, struct.pack('<I', n + 1))


def _M_ml_load(uc, regs):
    k = struct.unpack('<I', _M_rd(uc, _M_LOG + 4, 4))[0]
    _M_wr(uc, _M_LOG + 4, struct.pack('<I', k + 1))
    _M_wr(uc, regs[1], _M_rd(uc, _M_ML_SCRIPT + 16 * (k % 8), 16))
    _M_ml_log(uc, [regs[1]])
    return 0x800 * (k + 1) + regs[0]


def _M_ml_bpe(uc, regs):
    src = _M_rd(uc, regs[0], 16)
    _M_wr(uc, regs[1], b'DBI_' + bytes((b * 5 + 1) & 0xFF for b in src[4:]))
    _M_ml_log(uc, regs[:3])
    return 0


def _M_ml_state(rng):
    mode = rng.choice([0, 1, 2, 3, 4, 5, 5, 6, 7, rng.randrange(1 << 32) if rng.random() < 0.05 else 5])
    want = b'DBI_' if mode < 5 else b'BPE_'
    tries = rng.choice([1, 1, 2, 3, 4])
    script = b''
    for t in range(8):
        head = want if t == tries - 1 else rng.choice([b'DBI_', b'BPE_', b'DF2_', rng.randbytes(4)])
        if t < tries - 1 and head == want:
            head = b'XXXX'
        script += head + rng.randbytes(12)
    mem = [(_M_LOG, 0, 0x100), (_M_ML_SCRIPT, int.from_bytes(script, 'little'), len(script)),
           (0x80010E50, rng.choice([0x8008F6C0, FREE + 0x1000, _M_rand(rng, 4)]), 4)]
    if mode > 7:                                   # an unchecked index: keep the read inside RAM
        mode = rng.randrange(8)
    return dict(mem=mem, args=[mode], rets={}, clobber=[_M_rand(rng, 4) for _ in range(12)])

def _M_change_state(rng):
    return dict(mem=[(0x80060CC4, rng.randrange(256), 1), (0x80060CC0, _M_rand(rng, 4), 4), (0x8005E7B4, _M_rand(rng, 4), 4)],
                clobber=[_M_rand(rng, 4) for _ in range(12)])


UNITS = [
    dict(name='ModeOverlay_Load', symbol='Mode_LoadOverlay', entry=0x8002A6C0, source=READABLE / 'overlay_loader.c',
         ret=0, state=_M_ml_state,
         stubs={'Archive_LoadEntry': (0x8001F6C0, (16, 32), _M_ml_load), 'Bpe_Decompress': (0x80035DC4, (('mem', 16), 32, 32), _M_ml_bpe), 'Overlay_Install': (0x8001F7E0, (('mem', 16), 32))}),
    dict(name='ModeChange_Run', entry=0x8002A798, source=READABLE / 'overlay_loader.c', ret=0, state=_M_change_state,
         stubs={'Xa_Stop': (0x800356F8, ()), 'Mode_LoadOverlay': (0x8002A6C0, (32,)), 'Sfx_StopAll': (0x8002CF88, ())},
         cflags=('-fno-inline',)),
]
