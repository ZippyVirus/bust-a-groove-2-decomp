"""main_exe_diff units: the routines of src/main_executable_retail/actor_dispatch.c.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
FREE = 0x80150000            # free RAM for fabricated records: 0x80150000..0x8016FFFF


def _M_rand(rng, n):
    return rng.getrandbits(8 * n)


# ---- Actor_SendEvent 80030600 / Actor_SendClipEvent 800306B4 (readable/actor_dispatch.c) ----------------------------
# The two tables are filled with distinct fake handlers (one stub per [side][id] slot, numbered in 32s per side
# so a wrong row or stride calls the wrong stub.
_M_EV_H, _M_CLIP_H = FREE + 0x7000, FREE + 0x7400        # 64 stubs each, 16 bytes apart
_M_EV_TAB, _M_CLIP_TAB = 0x800565DC, 0x80056674
_M_DISPATCH_STUBS = {f'EventHandler_{k:02d}': (_M_EV_H + 16 * k, (32, 32)) for k in range(64)}


def _M_dispatch_tables(mem):
    for s in range(2):
        for i in range(19):
            mem.append((_M_EV_TAB + 4 * (19 * s + i), _M_EV_H + 16 * (32 * s + i), 4))
        for i in range(18):
            mem.append((_M_CLIP_TAB + 4 * (18 * s + i), _M_CLIP_H + 16 * (32 * s + i), 4))


def _M_event_state(rng):
    a = FREE + 0x6000
    mem = [(a, _M_rand(rng, 16), 16)]
    _M_dispatch_tables(mem)
    mem.append((a + 4, rng.choice([12, 12, 5, rng.randrange(19)]), 1))
    mem.append((a + 5, rng.choice([0, 1, 2, 3, 2, 3, rng.randrange(256)]), 1))
    return dict(mem=mem, args=[a, _M_rand(rng, 4)], clobber=[_M_rand(rng, 4) for _ in range(12)])


def _M_clip_state(rng):
    a = FREE + 0x6000
    mem = [(a, _M_rand(rng, 16), 16)]
    _M_dispatch_tables(mem)
    mem.append((a + 4, rng.randrange(18), 1))
    mem.append((a + 5, rng.randrange(2), 1))
    return dict(mem=mem, args=[a, _M_rand(rng, 4), _M_rand(rng, 4)], clobber=[_M_rand(rng, 4) for _ in range(12)])


_M_DISPATCH_STUBS.update({f'ClipEventHandler_{k:02d}': (_M_CLIP_H + 16 * k, (32, 32, 32)) for k in range(64)})

UNITS = [
    dict(name='Actor_SendEvent', entry=0x80030600, source=READABLE / 'actor_dispatch.c', ret=0, state=_M_event_state,
         stubs=_M_DISPATCH_STUBS),
    dict(name='Actor_SendClipEvent', entry=0x800306B4, source=READABLE / 'actor_dispatch.c', ret=0,
         state=_M_clip_state, stubs=_M_DISPATCH_STUBS),
]
