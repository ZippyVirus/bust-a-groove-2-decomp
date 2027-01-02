"""Hustle Kong (id 17): every routine of the overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, MATCH_SIDE, OT, SCRATCH, units
from columbo import actor_list

ROUTINES = {
    'HustleKong_GetActors': 0x0004, 'HustleKong_SwapActors': 0x0080, 'HustleKong_AttackReset': 0x00A4,
    'HustleKong_AttackStart': 0x0154, 'HustleKong_AttackUpdate': 0x0234, 'HustleKong_StateIdle': 0x0308,
    'HustleKong_StateHold': 0x0310, 'HustleKong_StateThrow': 0x0538, 'HustleKong_StateJudge': 0x06E0,
    'HustleKong_StateHit': 0x09D8, 'HustleKong_StateFall': 0x0B68, 'HustleKong_StateDone': 0x0CAC,
    'HustleKong_StateCounter': 0x0CC8, 'HustleKong_StateMiss': 0x0EC0, 'HustleKong_CardToScreen': 0x1054,
    'HustleKong_CardReset': 0x1104, 'HustleKong_CardMove': 0x11F4, 'HustleKong_CardFlat': 0x1368,
    'HustleKong_CardDraw': 0x148C, 'HustleKong_ViewToWorld': 0x1834, 'HustleKong_RibbonAdd': 0x1990,
    'HustleKong_RibbonAddXY': 0x1A04, 'HustleKong_RibbonsSpread': 0x1A74, 'HustleKong_RibbonClear': 0x1B10,
    'HustleKong_RibbonDraw': 0x1B38, 'HustleKong_RibbonDrawLate': 0x1DE8, 'HustleKong_QuadGT4': 0x2074,
    'HustleKong_QuadG4': 0x22E0, 'HustleKong_NodeMap': 0x2528, 'HustleKong_Event': 0x2638,
    'HustleKong_AttackEvent': 0x2988, 'HustleKong_Blink': 0x29B0, 'HustleKong_PrePose': 0x2AD4,
    'HustleKong_PostPose': 0x2ADC, 'HustleKong_Setup': 0x2B84,
}
DATA, BSS, END = 0x2D20, 0x39EC, 0x3AED
# where the variables of shared/card.c are in this overlay; tex and fn are in the data block
CARD = dict(fn=0x2D24, state=0x39F4, frames=0x39FC, timer=0x3A04, actor=0x3A0C, start=0x3A1C, card=0x3A2C, ribbon=0x3A5C,
            event=0x3AEC)
RIBBONS, RIBBON, POINTS = 4, 36, 8
TEXTURES = 0x8005456C                                       # g_HustleKongTex
EVENTS = (0, *range(1, 7), 101, 102, 103, 901, 902, 903)
NEIGHBOURS = (7, 100, 104, 900, 904)
CARD_RETURNS = (
    'StateIdle StateHold StateThrow StateJudge StateHit StateFall StateDone StateCounter StateMiss CardToScreen CardReset '
    'CardMove CardFlat CardDraw ViewToWorld RibbonAdd RibbonAddXY RibbonsSpread RibbonClear RibbonDraw RibbonDrawLate '
    'QuadGT4 QuadG4').split()


def card_units(character, at):
    """What `units` has to know about shared/card.c: the routines with a result and the table of the states."""
    return dict(returns={f'{character}_{n}' for n in CARD_RETURNS}, tables=[(at['fn'], 9, f'{character}_State')])


def card_timing(rng, step):
    """(frames, timer) of one slot: often so that a state ends in this call, one frame later or one earlier. `step` is what
    the call adds to the timer; two of the states add it twice."""
    frames = rng.choice((30, 60, 61, 120, 21, rng.randrange(1, 0x400)))
    ends = (frames, frames - 20, 2 * frames - 20, frames >> 1, rng.randrange(2 * frames))
    return frames, max(0, rng.choice(ends) - step * rng.choice((0, 1, 1, 1, 2, 2)) + rng.choice((-1, 0, 0, 1)))


def card_state(st, base, side, at):
    """The attack's variables (shared/card.c): `at` says where each one is."""
    rng = st.rng
    step = rng.choice((1, 1, 1, 2, 3, 0))
    st.w32(0x8006EE8C, step)                                # g_FrameStep
    actor_list(st, base + at['actor'], side)
    for slot in (0, 1):
        frames, timer = card_timing(rng, step)
        st.w32(base + at['state'] + 4 * slot, rng.choice((0, 0, rng.randrange(9))))
        st.w32(base + at['frames'] + 4 * slot, frames)
        st.w32(base + at['timer'] + 4 * slot, timer)
        st.w(base + at['start'] + 8 * slot, struct.pack('<4h', *(rng.randrange(-0x2000, 0x2000) for _ in range(4))))
    st.w8(base + at['event'], rng.choice((0, 1, 1)))
    st.w(base + at['card'], struct.pack(
        '<10h3iIhHi', *(rng.randrange(-0x1000, 0x1001) for _ in range(10)), *(rng.randrange(-0x2000, 0x2000) for _ in range(3)),
        rng.choice((0, rng.randrange(0x100000), rng.randrange(0x100000), rng.randrange(1 << 32))), rng.randrange(2),
        rng.randrange(0x10000), rng.randrange(0x40000)))
    points = rng.choice((0, 1, 2, 6, 7, 7))                 # the four grow together; RibbonsSpread relies on it
    for k in range(RIBBONS):
        st.w(base + at['ribbon'] + RIBBON * k,
             struct.pack('<i16h', points, *(rng.randrange(-0x800, 0x800) for _ in range(2 * POINTS))))
    st.w(0x8005E538, struct.pack('<3i', *(rng.randrange(-0x4000, 0x4000) for _ in range(3))))       # g_CameraPos
    for s in (0, 1):
        st.w(MATCH_SIDE + 0x32 * s + 0x2C, [rng.choice((0, 1, 2, 2, 2)), rng.choice((0, 0, 1))])


def card_arguments(name, rng, base, side, at):
    """The arguments of shared/card.c's routines; None for any other."""
    routine = name.split('_')[1]
    a, slot = ACTORS[2 * rng.choice((side, side, side, side ^ 1))], rng.randrange(2)
    small = lambda limit=0x400: rng.randrange(-limit, limit) & 0xFFFFFFFF
    bands = [base + at['ribbon'] + RIBBON * k for k in rng.sample(range(RIBBONS), 2)]
    quad = [*rng.randbytes(12), *(small() for _ in range(8))]
    semi = [rng.choice((0, 0, 1, 2, 3, 4)), OT + 4 * rng.randrange(0x1000)]
    if routine.startswith('State'):
        return [a, slot]
    return {
        'GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'AttackStart': lambda: [a, rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500))), rng.choice((0, 0, 0, 0, 1, 2))],
        'CardMove': lambda: [base + at['start'] + 8 * slot, SCRATCH, base + at['card']],
        'CardFlat': lambda: [small(), small(), small(0x100), small(0x100), small(), small()],
        'CardDraw': lambda: [rng.choice((5, 5, 6, 6, rng.randrange(8)))],
        'ViewToWorld': lambda: [SCRATCH, rng.choice((SCRATCH, SCRATCH + 8))],
        'RibbonAdd': lambda: [bands[0], SCRATCH], 'RibbonAddXY': lambda: [bands[0], small(), small()],
        'RibbonClear': lambda: [bands[0]], 'RibbonDraw': lambda: bands, 'RibbonDrawLate': lambda: bands,
        'QuadGT4': lambda: [*quad, *rng.randbytes(2), rng.randrange(0x10000), small(0x100), small(0x100),
                            rng.randrange(0x10000), *semi],
        'QuadG4': lambda: [*quad, *semi],
    }.get(routine, lambda: None)()


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.w(base + BSS, [rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 1, 2)),
                      rng.choice((5, 6, 11, 12, 17, 18, rng.randrange(20))), rng.randrange(3),
                      rng.choice((15, 19, 21)), rng.choice((18, 20, 22))])
    st.random(TEXTURES, 8 * 0x30)
    card_state(st, base, side, CARD)


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    return card_arguments(name, rng, base, side, CARD) or {
        'HustleKong_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'HustleKong_AttackEvent': lambda: [a, rng.choice((0, 0, 0, 1)), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'HustleKong_Blink': lambda: [a, rng.choice((-1, 0, 1, 1, 2)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


UNITS = units('hustle_kong', 17, ROUTINES, DATA, DATA, state, arguments, **card_units('HustleKong', CARD))
