"""Columbo (id 12): every routine of his overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, MATCH_SIDE, SCRATCH, units

ROUTINES = {
    'Columbo_GetActors': 0x0004, 'Columbo_SwapActors': 0x0080, 'Columbo_AttackReset': 0x00A4,
    'Columbo_AttackStart': 0x00C0, 'Columbo_PropRetarget': 0x036C, 'Columbo_AttackUpdate': 0x0600,
    'Columbo_SquashUpdate': 0x0694, 'Columbo_PropUpdate': 0x0C5C, 'Columbo_PropFlyBack': 0x0CF4,
    'Columbo_PropFall': 0x0DD8, 'Columbo_PropBounce': 0x0F34, 'Columbo_PropDraw': 0x1040, 'Columbo_NodeMap': 0x113C,
    'Columbo_Event': 0x11F0, 'Columbo_AttackEvent': 0x154C, 'Columbo_Blink': 0x1574, 'Columbo_PrePose': 0x1698,
    'Columbo_PostPose': 0x16A0, 'Columbo_Setup': 0x1748,
}
BSS, END, ACTOR_LIST = 0x2448, 0x24F5, 0x2458
EVENTS = (0, 1, 100, 101, 102, 103, 104, 900, 901, 902, 903, 904)


def squash_state(st, side, attack, squash, flags):
    """The variables of shared/columbo_attack.c: {on, phase} at `attack`, the spring at `squash`, {stage_hit, its answer} at
    `flags`; and what the two dancers and the match say about a squash."""
    rng = st.rng
    st.w(attack, [rng.choice((1, 1, 1, 0, 2)), rng.choice((0, 0, 1, 1, 1, 2, 2, 10, 10, 3))])
    st.w(squash, struct.pack('<5h', rng.choice((0, 0x3E8, 0x3FC, 0x3FF, 0x400, rng.randrange(0x400))),
                             *(rng.choice((0, rng.randrange(0x1000), rng.randrange(0x1000))) for _ in range(4))))
    st.w(flags, [rng.choice((0, 1, 1)), rng.choice((0, 0, 1))])
    st.w8(0x8005FBC8, rng.choice((1, 1, 1, 0)))
    for s in (0, 1):
        st.w16(MATCH_SIDE + 0x32 * s + 0x1E, rng.choice((0, 0, -1, -1, 1, 60)))
        st.w8(MATCH_SIDE + 0x32 * s + 0x2D, rng.choice((0, 1, 1, 2)))
    opponent = rng.choice((5, 12, 13, 14, 5, 12, 13, 14, rng.randrange(18)))
    for k, at in enumerate(ACTORS):
        if k >> 1 != side:
            st.w8(at + 4, opponent)
        st.w16(at + 0x1544, rng.choice((0, 0, 0x1000)))
        st.w8(at + 0x154A, rng.choice((0, 1, 1, 2, 3)))


def actor_list(st, at, side):
    """The attack's four: usually the target is the opponent, after a counter it is the attacker."""
    me, other = ACTORS[2 * side:2 * side + 2], ACTORS[2 * (side ^ 1):2 * (side ^ 1) + 2]
    for k, actor in enumerate(st.rng.choice((me + other, me + other, other + me))):
        st.w32(at + 4 * k, 0 if k & 1 and st.rng.randrange(3) == 0 else actor)


def prop_state(st, at):
    """A falling prop (the Prop of columbo.h)."""
    rng = st.rng
    step = rng.randrange(1, 0x80)
    st.w(at, struct.pack('<20i', *(rng.randrange(-0x2000, 0x2800) for _ in range(20))))
    st.w(at + 0x50, struct.pack('<6hi', rng.choice((0, 0x400, 0x400 - step, 0x600 - step, 0x800 - step,
                                                          rng.randrange(0x400), rng.randrange(0x800))),
                                rng.choice((0, 0x7C0, 0x7D0, 0x7FF, rng.randrange(0x800))), step,
                                rng.randrange(0x1400), rng.randrange(0x1400), rng.choice((0x1400, 0x2800)),
                                rng.randrange(4)))
    st.w(at + 0x60, [rng.choice((1, 1, 0, 2)), rng.choice((1, 1, 2, 2, 10, 10, 3, 0))])


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.w(base + BSS, [rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 1, 2)),
                      rng.choice((5, 6, 11, 12, 17, 18, rng.randrange(20))), rng.randrange(3)])
    actor_list(st, base + ACTOR_LIST, side)
    prop_state(st, base + 0x2478)
    squash_state(st, side, base + 0x2468, base + 0x24E8, base + 0x24F3)
    st.w8(base + 0x24F2, rng.choice((0, 0, 1)))


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    frames = rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))
    return {
        'Columbo_GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Columbo_SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Columbo_AttackReset': lambda: [],
        'Columbo_AttackStart': lambda: [a, frames, rng.randrange(1, 4)],
        'Columbo_PropFlyBack': lambda: [],
        'Columbo_PropFall': lambda: [],
        'Columbo_PropBounce': lambda: [],
        'Columbo_Event': lambda: [a, rng.choice((*EVENTS, rng.randrange(1 << 32)))],
        'Columbo_AttackEvent': lambda: [a, rng.randrange(1, 4), frames],
        'Columbo_Blink': lambda: [a, rng.choice((-1, 0, 1, 1, 2)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


UNITS = units('columbo', 12, ROUTINES, 0x1784, 0x0004, state, arguments)
