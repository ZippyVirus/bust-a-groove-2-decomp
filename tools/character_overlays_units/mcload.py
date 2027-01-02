"""McLoad (id 16): every routine of the overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, SCRATCH, STUBS, arg, digest, read, units, write
from columbo import actor_list

ROUTINES = {
    'McLoad_GetActors': 0x0064, 'McLoad_SwapActors': 0x00E0, 'McLoad_AttackReset': 0x0104, 'McLoad_AttackStart': 0x0180,
    'McLoad_Retarget': 0x04D8, 'McLoad_AttackUpdate': 0x07D4, 'McLoad_PropsUpdate': 0x0828, 'McLoad_AttackJudge': 0x0E20,
    'McLoad_PropDraw': 0x0F70, 'McLoad_LineStep': 0x1148, 'McLoad_RingsInit': 0x129C, 'McLoad_RingsUpdate': 0x12F8,
    'McLoad_RingDraw': 0x1490, 'McLoad_SparklesInit': 0x181C, 'McLoad_SparklesUpdate': 0x1920, 'McLoad_SparkleScatter': 0x1CF4,
    'McLoad_SparkleFall': 0x1F98, 'McLoad_ChainInit': 0x222C, 'McLoad_ChainFollow': 0x22B4, 'McLoad_SparksClear': 0x234C,
    'McLoad_SparkAt': 0x238C, 'McLoad_SparksDraw': 0x23D8, 'McLoad_SoundsInit': 0x2530, 'McLoad_SoundsUpdate': 0x2598,
    'McLoad_ShakeOff': 0x2658, 'McLoad_ShakeEvent': 0x2664, 'McLoad_ShakeIfOn': 0x26CC, 'McLoad_Shake': 0x26F8,
    'McLoad_NodeMap': 0x27DC, 'McLoad_Event': 0x28FC, 'McLoad_AttackEvent': 0x2BB4, 'McLoad_Blink': 0x2BDC,
    'McLoad_PrePose': 0x2D00, 'McLoad_PostPose': 0x2D20, 'McLoad_Setup': 0x2DC8,
}
DATA, BSS, END = 0x2E0C, 0x3B94, 0x40A9
# where the variables of shared/props.c are in this overlay, and how long a Sparkle is
PROPS_AT = dict(target=0x3B94, actor=0x3BD4, prop=0x3BE4, on=0x3CC4, frames=0x3CC8, missed=0x3CCC, power=0x3CCE, ring=0x3CD4,
                sparkle=0x3D24, sparkle_size=0x1C, link=0x3E14, spark=0x4014, phase_step=0x408C, phase=0x408E, show=0x4090,
                told=0x4091)
PROPS, RINGS, SPARKLES, TRAIL, SPARKS = 7, 4, 7, 3, 10
PROP, RING, LINK, SPARK = 0x20, 0x14, 0x18, 0xC
TEXTURES = 0x800543EC                                       # g_McLoadTex
SOUNDS, SHAKE = 0x4094, 0x40A4
EVENTS = (0, 101, 102, 103, 901, 902, 903, 2600, 2601)
NEIGHBOURS = (1, 100, 104, 900, 904, 2599, 2602)


def near_point(uc, _regs):
    """Effect_DancerPoint with places near each other: a prop then gets to its target in some of the states."""
    h = digest(read(uc, arg(uc, 0), 6), arg(uc, 2))
    write(uc, arg(uc, 1), struct.pack('<3h', *(int.from_bytes(h[2 * k:2 * k + 2], 'little') % 1200 - 600 for k in range(3))))
    return 0


# retail sets a few vectors on its stack to 0 with memset, which GCC 12 does in place: `_` = done, but not compared
PROPS_STUBS = {'Effect_DancerPoint': (*STUBS['Effect_DancerPoint'][:2], near_point), '_memset': (STUBS['memset'][0], (), STUBS['memset'][2])}


def props_state(st, base, side, at):
    """The attack's variables (shared/props.c): `at` says where each one is."""
    rng = st.rng
    step = rng.choice((1, 1, 1, 2, 3, 0))
    st.w32(0x8006EE8C, step)                                # g_FrameStep
    soon = lambda: step + rng.choice((-1, 0, 0, 1, rng.randrange(-40, 120)))
    place = lambda limit=600: [rng.randrange(-limit, limit) for _ in range(3)]
    actor_list(st, base + at['actor'], side)
    st.w16(base + at['on'], rng.choice((1, 1, 0)))
    st.w32(base + at['frames'], rng.choice((30, 60, 120, 0, rng.randrange(1, 0x400))))
    st.w8(base + at['missed'], rng.choice((0, 0, 1, 2)))
    st.w16(base + at['power'], rng.choice((0, 0, rng.randrange(0x10000))))
    st.w8(base + at['show'], rng.choice((0, 0, 1, 2, 2, 3)))
    st.w8(base + at['told'], rng.choice((0, 0, 1)))
    st.w16(base + at['phase_step'], rng.choice((17, 34, 70, -31, rng.randrange(0x800))))
    st.w16(base + at['phase'], rng.choice((0, 0x7E0, 0x7FF, 0x800, rng.randrange(0x800))))
    together = rng.choice((None, None, rng.randrange(6)))   # often all props do the same
    for k in range(PROPS):
        does = rng.randrange(7) if together is None else together
        x, y, z = place()
        st.w(base + at['prop'] + PROP * k, struct.pack(
            '<16h', x, rng.choice((y, y, 50, 51)), z, 0, rng.choice((0, 0x3CE, 0x3CF, rng.randrange(0x400))), *place(0x1000)[:2], 0,
            rng.choice((rng.randrange(-64, 64), rng.randrange(1300), 0)), rng.choice((-200, 0, 25, rng.randrange(-300, 300))),
            rng.randrange(40), rng.choice((50, 51, 200, 201, 0x600, 0x1200, 0x3800, rng.randrange(0x4000))), rng.choice((0, 1, 1, 2)),
            soon(), soon(), does))
    for k in range(RINGS):
        st.w(base + at['ring'] + RING * k, struct.pack('<10h', *place(), 0, *(rng.randrange(0x1001) for _ in range(3)), 0,
                                                       rng.randrange(4), rng.randrange(0x1000)))
    for k in range(SPARKLES * TRAIL):
        i, here = k % TRAIL, base + at['link'] + LINK * k
        st.w(here, struct.pack('<8h2I', *place(), 0, *place(), 0, here - LINK if i else 0, here + LINK if i < TRAIL - 1 else 0))
    for k in range(SPARKS):
        st.w(base + at['spark'] + SPARK * k, struct.pack('<6h', *place(), 0, rng.choice((0, 1, 1, 2)), rng.randrange(4)))


def props_arguments(name, rng, base, side, at):
    """The arguments of shared/props.c's routines and of AttackStart; None for one that takes the dancer only."""
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    limit = rng.choice((30, 300, 300, 0x8000))
    link = base + at['link'] + LINK * rng.randrange(SPARKLES * TRAIL)
    return {
        'GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'AttackStart': lambda: [a, rng.choice((1, 4, 30, 60, 120, rng.randrange(1, 0x500))), rng.choice((0, 0, 0, 0, 1, 2))],
        'PropDraw': lambda: [a, rng.randrange(PROPS)],
        'LineStep': lambda: [*(rng.randrange(-limit, limit) & 0xFFFFFFFF for _ in range(4)), SCRATCH, rng.randrange(700)],
        'RingDraw': lambda: [base + at['ring'] + RING * rng.randrange(RINGS)],
        'ChainInit': lambda: [rng.choice((SCRATCH, base + at['link'])), SCRATCH + 0x200, rng.choice((3, 3, 1, 2, 5, 0))],
        'ChainFollow': lambda: [SCRATCH, link],
        'SparkAt': lambda: [rng.randrange(SPARKS), SCRATCH],
    }.get(name.split('_')[1], lambda: None)()


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.w(base + 0x3BC6, [rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 1, 2)), rng.choice((5, 6, 11, 12, 17, 18, rng.randrange(20))),
                         rng.randrange(3)])
    st.random(TEXTURES, 8 * 0x30)
    props_state(st, base, side, PROPS_AT)
    for k in range(SPARKLES):
        st.w(base + PROPS_AT['sparkle'] + 0x1C * k, struct.pack(
            '<14h', *(rng.randrange(-600, 600) for _ in range(3)), 0, rng.randrange(0x1000), rng.randrange(0x1000),
            rng.choice((32, 73, 74, 80)), rng.randrange(-128, 129), rng.randrange(-128, 129), rng.randrange(0x7FFF), rng.randrange(0x7FFF),
            rng.choice((0, 1, 2, 3, rng.randrange(-20, 20))), rng.randrange(4), rng.randrange(0x7FFF)))
    for k in range(3):
        st.w(base + SOUNDS + 4 * k, struct.pack('<2h', rng.choice((0, 1, 2, 3, rng.randrange(-20, 56))), rng.choice((0, 0, 1))))
    st.w(base + SHAKE, struct.pack('<2hB', rng.choice((0, 0x7E0, 0x7C0, rng.randrange(0x840))), rng.choice((32, 32, rng.randrange(64))),
                                   rng.randrange(3)))


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    return props_arguments(name, rng, base, side, PROPS_AT) or {
        'McLoad_ShakeEvent': lambda: [a, rng.choice((2600, 2601, 2601, 2599, 2602, rng.randrange(0x8000)))],
        'McLoad_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'McLoad_AttackEvent': lambda: [a, rng.choice((0, 0, 0, 1)), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'McLoad_Blink': lambda: [a, rng.choice((-1, 0, 1, 1, 2)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


UNITS = units('mcload', 16, ROUTINES, DATA, 4, state, arguments, returns={'McLoad_LineStep'}, stubs=PROPS_STUBS)
