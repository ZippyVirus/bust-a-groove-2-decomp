"""Capoeira (id 10): every routine of his overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, MATCH_SIDE, NODES, SCRATCH, units
from columbo import actor_list

ROUTINES = {
    'Capoeira_GetActors': 0x0064, 'Capoeira_SwapActors': 0x00E0, 'Capoeira_AttackReset': 0x0104,
    'Capoeira_AttackStart': 0x0154, 'Capoeira_AttackUpdate': 0x02E4, 'Capoeira_UfoUpdate': 0x0338,
    'Capoeira_AttackJudge': 0x0FBC, 'Capoeira_BeamReset': 0x11E0, 'Capoeira_BeamUpdate': 0x1250,
    'Capoeira_ChainInit': 0x146C, 'Capoeira_ChainFollow': 0x1510, 'Capoeira_BeamDraw': 0x15A8,
    'Capoeira_LineDraw': 0x187C, 'Capoeira_UfoArrive': 0x19F0, 'Capoeira_UfoCircleIn': 0x1BC4,
    'Capoeira_UfoCircleOut': 0x1E3C, 'Capoeira_UfoDraw': 0x2078, 'Capoeira_PlateDraw': 0x2284,
    'Capoeira_FlashOff': 0x25CC, 'Capoeira_PaletteEvent': 0x25D8, 'Capoeira_PaletteCycle': 0x2708,
    'Capoeira_NodeMap': 0x283C, 'Capoeira_Event': 0x294C, 'Capoeira_AttackEvent': 0x2B54, 'Capoeira_PrePose': 0x2B7C,
    'Capoeira_PostPose': 0x2B9C, 'Capoeira_Setup': 0x2BBC,
}
BSS, END = 0x39A4, 0x3EA9
EVENTS = (0, 1, 2, 3, 4, 5, 6, 901, 902, 903, 2000, 2001)
NEIGHBOURS = (7, 900, 904, 1999, 2002)
LINK = 0x20
# where the variables of shared/ufo.c are in his overlay
UFO = dict(beam_frame=0x39A4, missed=0x39D4, on=0x39D6, attack=0x39E4, beam=0x3A04, ufo=0x3CD4, actors=0x3CF4,
           power=0x3D04, plates=0x3D14, hum=0x3E74, judged=0x3E76, told=0x3E78, sound=0x1A09)
SFX_SLOTS = 0x8006EEE8


def chain(st, at, count):
    for k in range(count):
        st.w(at + LINK * k + 0x18, struct.pack('<2I', at + LINK * (k - 1) if k else 0,
                                               at + LINK * (k + 1) if k < count - 1 else 0))


def ufo_state(st, base, side, v):
    """The variables of shared/ufo.c, `v` says where they are; and the dancers, small, whole or on the way."""
    rng = st.rng
    at = {k: base + offset for k, offset in v.items()}
    actor_list(st, at['actors'], side)
    st.w16(at['beam_frame'], rng.choice((0, 12, 13, rng.randrange(14))))
    st.w16(at['missed'], rng.choice((0, 0, 0, 1)))
    st.w16(at['on'], rng.choice((0, 1, 1, 1)))
    left = rng.choice((1, 2, 3, 30, 60))
    st.w(at['attack'], struct.pack('<3i6h', rng.choice((0, 1, 2, 5)), rng.choice((0, 0, 7)), rng.choice((0, 1, 2, 5)),
                                   rng.choice((1, 2, 14, 30, 60, 901)), left, rng.choice((0, 1)), rng.randrange(0x2000),
                                   rng.randrange(0x1001), rng.choice((-1, 0, 1, 2, 3, 3, 3, 4, 5, 6, 6, 6, 6, 7, -2))))
    chain(st, at['beam'], 18)
    chain(st, at['plates'], 10)
    st.w(at['ufo'] + 0x10, struct.pack('<3h', rng.choice((0, 1, -5, 870, 880, 900, rng.randrange(1000))),
                                       rng.randrange(0x1000), rng.choice((1, 15, 30, 64))))
    power = rng.choice((0, 1, 2, 3))
    st.w16(at['power'], power)
    slot = rng.randrange(24)
    st.w16(at['hum'], slot)
    st.w(SFX_SLOTS + 8 * slot, struct.pack('<4H', rng.choice((0xFFFF, 0x8001, 0x8001)), rng.randrange(0x10000),
                                           rng.randrange(0x10000), rng.choice((v['sound'], v['sound'], 0x1A0A, 0x1E0A))))
    st.w16(at['judged'], rng.choice((0, 0, 1)))
    st.w8(at['told'], rng.choice((0, 0, 1)))
    st.w8(0x8005FBC8, rng.choice((1, 1, 0, 2)))
    for s in (0, 1):
        st.w16(MATCH_SIDE + 0x32 * s + 0x24, rng.choice((0, 2, 3, 4, 7, 60, 0x7FFF, -40)))
        st.w16(MATCH_SIDE + 0x32 * s + 0x26, power + rng.choice((-1, 0, 1, 1)))
        st.w8(MATCH_SIDE + 0x32 * s + 0x2D, rng.choice((0, 1, 1, 2)))
    opponent = rng.choice((6, 11, 13, 14, 16, 17, 6, 11, 13, 14, 16, 17, rng.randrange(19)))
    for k, actor in enumerate(ACTORS):
        if k >> 1 != side:
            st.w8(actor + 4, opponent)
        st.w8(actor + 0x80A, rng.randrange(48))
        st.w8(actor + 0x154B, rng.choice((0, 1, 1, 2, 3)))
        st.w(actor + 0x14F4, struct.pack('<3i', *(rng.choice((0x1000, 0x800, 0xF00, 0xFFF, 0x1001, 0x1280, 0x2000))
                                                  for _ in range(3))))
        st.w32(actor + 0x14BC, rng.randrange(-0x2000, 0x2000))
        small = rng.choice((0x1000, 0x1001, 0x1100, 0x3800, 0xFFF))
        for node in range(48):
            st.w(NODES[k] + 0xB0 * node + 8, struct.pack('<3i', small, rng.randrange(0x4000), rng.randrange(0x4000)))
            st.w(NODES[k] + 0xB0 * node + 0x40, struct.pack('<3i', *(rng.randrange(-0x2000, 0x2000) for _ in range(3))))


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    ufo_state(st, base, side, UFO)
    st.w8(base + 0x3E79, rng.choice((0, 1, 1)))
    st.w8(base + 0x3EA4, rng.choice((16, 31, rng.randrange(256))))


def ufo_arguments(name, rng, base, v):
    """The arguments of the routines of shared/ufo.c that take more than the dancer; None for the others."""
    frames = rng.choice((4, 7, 30, 60, 120, rng.randrange(4, 0x500)))
    count, number = rng.randrange(1, 19), rng.randrange(10)
    a = rng.choice(ACTORS[::2])
    call = {
        'GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + v['actors']))],
        'SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + v['actors']))],
        'AttackStart': lambda: [a, frames, rng.randrange(1, 4)],
        'AttackEvent': lambda: [a, rng.randrange(1, 4), frames],
        'ChainInit': lambda: [base + v['beam'], SCRATCH, count],
        'ChainFollow': lambda: [SCRATCH, base + rng.choice((v['beam'], v['plates']))],
        'LineDraw': lambda: [SCRATCH, SCRATCH + 8, *(rng.randrange(256) for _ in range(6))],
        'PlateDraw': lambda: [a, base + v['plates'] + LINK * number, number],
    }.get(name.split('_')[1])
    return call and call()


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    codes = (2000, 2000, 2001, 2001, 1999, 2002, 0, 2001 | 0x10000, (2000 - 0x10000) & 0xFFFFFFFF)
    return ufo_arguments(name, rng, base, UFO) or {
        'Capoeira_PaletteEvent': lambda: [a, rng.choice(codes)],
        'Capoeira_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
    }.get(name, lambda: [a])()


UNITS = units('capoeira', 10, ROUTINES, 0x2D60, 0x0004, state, arguments)
