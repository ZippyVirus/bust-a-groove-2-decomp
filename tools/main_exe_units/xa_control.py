"""main_exe_diff units: the XA stop, mixer volume and fade request (src/main_executable_retail/xa_control.c).

Hardware is never run: the library calls are stubs or models that record what they are given.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
RD = ROOT / 'src/main_executable_retail'
SOUND, XA, FRAME = RD / 'sound_core.c', RD / 'xa_control.c', RD / 'frame_core.c'


def _r(rng, n):
    return rng.getrandbits(8 * n)


def _clobber(rng):
    return [rng.getrandbits(32) for _ in range(12)]


MASTER, OPTION, SOUND_MODE = 0x8006EFA8, 0x80080BA0, 0x8005E6B8

# ==== XA (xa_control.c) ================================================================================================
XA_STUBS = {
    'Xa_StopNow': (0x800358C8, ()),
    'CdControl': (0x80043F5C, (32, 32, 32)),
    'CdMix': (0x8004431C, (('mem', 4),)),
}


def _xa_state(rng, args):
    mem = []
    mem.append((0x8008A328, _r(rng, 0x38), 0x38))          # the XA block 8008A328..8008A35F
    mem.append((0x8008A350, rng.choice([0xFFFF, 0, 5, rng.randrange(0x10000)]), 2))
    mem.append((0x8008A348, rng.choice([0, 1, 2, 3, rng.randrange(0x10000)]), 2))
    mem.append((SOUND_MODE, rng.choice([0, 0, 1, 1, 2, 0x80, rng.randrange(256)]), 1))
    return dict(mem=mem, args=args(rng), clobber=_clobber(rng),
                rets={n: [rng.getrandbits(32)] for n in XA_STUBS})


def _volume(rng):
    return rng.choice([0, 1, 2, 30, 0x3C, 0x43, 0x50, 127, 128, 170, 255, 256, 0x1FF, rng.randrange(256),
                       rng.getrandbits(32)])   # fade values callers use: 30 / 0x3C / 0x43 / 0x50


def _drive_state(rng):
    state = _xa_state(rng, lambda r: [])
    state['mem'].append((0x8008A329, rng.choice([0, 0x59, 0x80, 0xFF, rng.randrange(256)]), 1))       # the answer's seconds
    state['rets']['CdControlB'] = [0] * rng.randrange(4) + [1]          # the drive is busy for up to three tries
    return state


DRIVE_STUBS = {**XA_STUBS, 'CdControlB': (0x800441CC, (8, 32, 32))}
del DRIVE_STUBS['Xa_StopNow']           # here it is the routine under test


UNITS = [
    dict(name='Xa_Stop', entry=0x800356F8, source=XA, ret=32, stubs=XA_STUBS,
         state=lambda rng: _xa_state(rng, lambda r: [])),
    dict(name='Xa_ApplyCdMixVolume', entry=0x800359A0, source=XA, ret=32, stubs=XA_STUBS,
         state=lambda rng: _xa_state(rng, lambda r: [_volume(r)])),
    dict(name='Xa_RequestFade', entry=0x80035A80, source=XA, ret=0, stubs=XA_STUBS,
         state=lambda rng: _xa_state(rng, lambda r: [_volume(r)])),
]
UNITS += [
    dict(name='Xa_StopNow', entry=0x800358C8, source=XA, ret=0, stubs=DRIVE_STUBS, state=_drive_state),
    dict(name='Xa_PollPosition', entry=0x800359F8, source=XA, ret=0, stubs=DRIVE_STUBS, state=_drive_state),
]
