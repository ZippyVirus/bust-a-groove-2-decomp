"""Shorty (id 5): every routine of her overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, NODES, OT, SCRATCH, STAGE, units
from columbo import actor_list, squash_state

ROUTINES = {
    'Shorty_GetActors': 0x0184, 'Shorty_SwapActors': 0x0200, 'Shorty_AttackReset': 0x0224, 'Shorty_AttackStart': 0x0240,
    'Shorty_PropRetarget': 0x0644, 'Shorty_AttackUpdate': 0x0ABC, 'Shorty_SquashUpdate': 0x0B50,
    'Shorty_PropUpdate': 0x1118, 'Shorty_PropFlyBack': 0x11C0, 'Shorty_PropFall': 0x12A4, 'Shorty_PropBounce': 0x13FC,
    'Shorty_DrawDrops': 0x1740, 'Shorty_PropDraw': 0x1B94, 'Shorty_SpriteTurned': 0x1DC8, 'Shorty_ColumboInit': 0x2168,
    'Shorty_ColumboJump': 0x21C0, 'Shorty_ColumboRelease': 0x23C4, 'Shorty_NodeMap': 0x2624,
    'Shorty_ColumboNodeMap': 0x282C, 'Shorty_Event': 0x28E0, 'Shorty_AttackEvent': 0x3198, 'Shorty_Blink': 0x31C0,
    'Shorty_ColumboBlink': 0x3444, 'Shorty_MatrixNormal': 0x3568, 'Shorty_VecNormalize': 0x3678,
    'Shorty_HairTipA': 0x374C, 'Shorty_HairTipB': 0x385C, 'Shorty_HairSpring': 0x396C, 'Shorty_PrePose': 0x4408,
    'Shorty_ColumboPrePose': 0x4410, 'Shorty_PostPose': 0x4430, 'Shorty_Setup': 0x4584,
}
BSS, END, ACTOR_LIST = 0x52DC, 0x556C, 0x539C
EVENTS = (0, *range(101, 110), 201, 202, *range(301, 305), 901, 902, 903, 1500, 1501, 1502)
NEIGHBOURS = (1, 100, 110, 200, 203, 300, 305, 900, 904, 1499, 1503)
WORLD = 0x2C                                                # a node's matrix
PROP_NODES = [at + 20 * 0xB0 for at in NODES[::2]]          # seven nodes in each dancer's list stand for the prop's model
GTE = ROUTINES['Shorty_MatrixNormal'], ROUTINES['Shorty_HairTipA']      # the two routines with GTE instructions


def prop_state(st, base):
    """What falls on the target, its seven parts and the eight drops."""
    rng = st.rng
    step = rng.randrange(1, 0x80)
    st.w(base + 0x53BC, struct.pack('<16i', *(rng.randrange(-0x2000, 0x2800) for _ in range(16))))
    st.w(base + 0x53FC, struct.pack(
        '<5h', rng.randrange(1, 0x80),
        rng.choice((0, 0x400, 0x400 - step, 0x600 - step, 0x800 - step, 0x7C0, rng.randrange(0x400), rng.randrange(0x800))),
        step, rng.randrange(0x1400), rng.choice((0x1400, 0x2800))))
    st.w(base + 0x5406, [rng.choice((1, 1, 0, 2)), rng.choice((1, 1, 2, 2, 10, 10, 3, 0, 99))])
    st.w32(base + 0x52DC, rng.choice((1, 2)))
    for k in range(7):
        st.w(base + 0x540C + 0x14 * k, struct.pack('<4ih2B', *(rng.randrange(0x2000) for _ in range(4)),
                                                   rng.choice((0, 0x7C0, 0x7D0, 0x800, rng.randrange(0x800))),
                                                   rng.choice((0, 1, 2, 2, 3)), rng.randrange(256)))
    for k in range(8):
        st.w8(base + 0x549C + 0x14 * k + 0x12, rng.choice((0, 0, 1)))
    st.w16(base + 0x554C, rng.choice((0, 0x400, 0x7D6, 0x7F0, 0x800, rng.randrange(0x800))))
    st.w(base + 0x554E, [rng.choice((0, 1, 2, 2, 2, 3)), rng.choice((0, 0, 1))])


def hair_state(st, base):
    """Small speeds and tips near their nodes, as in a dance, and answers of the main program near the limits."""
    rng = st.rng
    for at in (0x534C, 0x535C):
        st.w(base + at, struct.pack('<4i', *(rng.choice((0, rng.randrange(-40, 40), rng.randrange(-4000, 4000)))
                                             for _ in range(4))))
    for at in (0x536C, 0x537C):
        st.w(base + at, struct.pack('<4i', *(rng.randrange(-0x1000, 0x1000) for _ in range(4))))
    st.w32(base + 0x538C, rng.choice((0, 1, 3, 4, 5, 6, 9, 10)))
    for actor, nodes in zip(ACTORS, NODES):
        st.w8(actor + 3, rng.choice((0, 1, 1, 1)))
        for n in range(12, 17):
            st.w(nodes + 0xB0 * n + WORLD, struct.pack('<9hH3i', *(rng.randrange(-4096, 4097) for _ in range(9)), 0,
                                                       *(rng.randrange(-0x1000, 0x1000) for _ in range(3))))
    if rng.randrange(3) == 0:
        st.w(STAGE + 0x54, bytes(8))
    turn, more = rng.randrange(-2048, 2048), rng.choice((0, 99, 100, 101, -99, -100, -101, 2000, rng.randrange(4096)))
    st.rets['ratan2'] = [turn, turn + more]
    limit = 3500 * 3500
    st.rets['Gte_Dot'] = [rng.choice((0, limit, limit + 1, -limit, -limit - 1, 4096 * 4096, rng.randrange(-limit, limit)))
                          for _ in range(2)]


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.w(base + 0x52E0, [rng.choice((0, 1, 2, 0xFF)) for _ in range(4)])
    for at in (0x52E4, 0x52E7):
        st.w(base + at, [rng.choice((0, 1, 1, 2, 3)), rng.choice((5, 6, 11, 12, 17, 18, 29, 30, 35, 36, rng.randrange(40))),
                         rng.randrange(3)])
    costume = rng.choice((0, 1))
    for actor in ACTORS[2 * side:2 * side + 2]:
        st.w8(actor + 6, costume)
    st.w(base + 0x5390, [rng.choice((0, 0, 1)), *((18, 21, 14, 13, 12), (19, 22, 15, 16, 14))[costume]])
    actor_list(st, base + ACTOR_LIST, side)
    squash_state(st, side, base + 0x53AC, base + 0x553C, base + 0x5546)
    prop_state(st, base)
    hair_state(st, base)
    st.w(base + 0x555C, struct.pack('<5hb', rng.choice((0, 0x3E0, 0x400, 0x420, 0x7E0, 0x800, rng.randrange(0x800))),
                                    *(rng.randrange(-0x800, 0x800) for _ in range(4)), rng.choice((-1, -1, 0, 1, 1))))
    st.w32(base + 0x5568, rng.choice(ACTORS[1::2]))
    for at, nodes in zip((0x80060E20, 0x80060E28), PROP_NODES):
        st.w32(at, nodes)


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    frames = rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))
    node = NODES[2 * side] + 0xB0 * rng.randrange(48)
    matrix = NODES[2 * side] + 0xB0 * rng.randrange(12, 17) + WORLD
    return {
        'Shorty_GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Shorty_SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Shorty_AttackStart': lambda: [a, frames, rng.randrange(1, 4)],
        'Shorty_DrawDrops': lambda: [a, node],
        'Shorty_SpriteTurned': lambda: [
            *rng.randbytes(3), SCRATCH, rng.randrange(256), rng.randrange(256), rng.randrange(0x10000), rng.randrange(0x80),
            rng.randrange(0x80), rng.randrange(0x10000), rng.choice((40, 93, 375, rng.randrange(0x1000))),
            rng.randrange(0x10000), rng.randrange(5), OT],
        'Shorty_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'Shorty_AttackEvent': lambda: [a, rng.randrange(1, 4), frames],
        'Shorty_Blink': lambda: [a, rng.choice((-1, 0, 0, 0, 1, 1, 2, 3, 4)) & 0xFFFFFFFF],
        'Shorty_ColumboBlink': lambda: [a, rng.choice((-1, 0, 0, 1, 2)) & 0xFFFFFFFF],
        'Shorty_MatrixNormal': lambda: [matrix, rng.choice((SCRATCH, matrix))],
        'Shorty_HairTipA': lambda: [matrix, SCRATCH],
        'Shorty_HairTipB': lambda: [matrix, SCRATCH],
    }.get(name, lambda: [a])()


def vector(rng):
    """What VecNormalize takes: a vector in t0..t2, which is where its result is too."""
    size = rng.choice((8, 100, 4096, 30000))
    return dict(zip(('t0', 't1', 't2'), (rng.randrange(-size, size + 1) for _ in range(3))))


UNITS = units('shorty', 5, ROUTINES, 0x4658, 0x0184, state, arguments,
              gte={n: GTE for n in ('Shorty_MatrixNormal', 'Shorty_VecNormalize', 'Shorty_HairSpring')},
              registers={'Shorty_VecNormalize': vector})
