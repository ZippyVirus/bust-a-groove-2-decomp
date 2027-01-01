"""Chichi and Sally (id 14): every routine of their overlay, for both sides. See _characters.py; the attack's state is
capoeira.py's, because it is his saucer."""
import struct

from _characters import ACTORS, NODES, PRIMS, units
from capoeira import ufo_arguments, ufo_state

ROUTINES = {
    'ChichiSally_GetActors': 0x00A8, 'ChichiSally_SwapActors': 0x0124, 'ChichiSally_AttackReset': 0x0148,
    'ChichiSally_AttackStart': 0x0198, 'ChichiSally_AttackUpdate': 0x0328, 'ChichiSally_UfoUpdate': 0x037C,
    'ChichiSally_AttackJudge': 0x1000, 'ChichiSally_BeamReset': 0x1224, 'ChichiSally_BeamUpdate': 0x1294,
    'ChichiSally_ChainInit': 0x14B0, 'ChichiSally_ChainFollow': 0x1554, 'ChichiSally_BeamDraw': 0x15EC,
    'ChichiSally_LineDraw': 0x18C0, 'ChichiSally_UfoArrive': 0x1A34, 'ChichiSally_UfoCircleIn': 0x1C08,
    'ChichiSally_UfoCircleOut': 0x1E80, 'ChichiSally_UfoDraw': 0x20BC, 'ChichiSally_PlateDraw': 0x22C8,
    'ChichiSally_HeadReset': 0x2610, 'ChichiSally_HeadEvent': 0x26A0, 'ChichiSally_HeadsUpdate': 0x2744,
    'ChichiSally_LightIfShown': 0x27AC, 'ChichiSally_HeadUpdate': 0x27F0, 'ChichiSally_DrawLight': 0x2A58,
    'ChichiSally_NodeMap': 0x2E08, 'ChichiSally_Event': 0x2EA8, 'ChichiSally_AttackEvent': 0x2FCC,
    'ChichiSally_Blink': 0x2FF4, 'ChichiSally_PrePose': 0x3138, 'ChichiSally_PostPose': 0x3158,
    'ChichiSally_CompanionPost': 0x320C, 'ChichiSally_Setup': 0x322C, 'ChichiSally_TreeWalkA': 0x3280,
    'ChichiSally_DrawTreeA': 0x33A4, 'ChichiSally_TreeWalkB': 0x33EC, 'ChichiSally_DrawTreeB': 0x3510,
}
BSS, END = 0x42B0, 0x47A8
# where the variables of shared/ufo.c are in their overlay
UFO = dict(beam_frame=0x42B0, missed=0x42E4, on=0x42E6, attack=0x42F0, beam=0x4310, ufo=0x45E0, actors=0x4600,
           power=0x4610, plates=0x4620, hum=0x4780, judged=0x4782, told=0x4784, sound=0x1E09)
BLINKS, HEADS, LIGHTS = 0x42E0, 0x4790, 0x47A0
HEAD_EVENTS = (*range(2400, 2408), *range(2410, 2418))
TURNED = (*range(2504, 2507), *range(2514, 2517))           # codes HeadUpdate asks for and no event has
OUTER = {'ChichiSally_TreeWalkA': 'ChichiSally_DrawTreeA', 'ChichiSally_TreeWalkB': 'ChichiSally_DrawTreeB'}


def tree(st, nodes, count):
    """Makes the first `count` nodes one tree: each hangs below an earlier one, or beside that one's last child."""
    last = {}
    links = {k: [0, 0] for k in range(count)}               # sibling, child
    for k in range(1, count):
        above = st.rng.randrange(max(0, k - 3), k)
        if above in last:
            links[last[above]][0] = nodes + 0xB0 * k
        else:
            links[above][1] = nodes + 0xB0 * k
        last[above] = k
    for k, (sibling, child) in links.items():
        st.w(nodes + 0xB0 * k + 0x94, struct.pack('<2I', sibling, child))
        st.w32(nodes + 0xB0 * k + 0x8C, nodes + 0xB0 * st.rng.randrange(48))
        st.w32(nodes + 0xB0 * k + 0xA0, st.rng.choice((1, 1, 1, 0, 2)))
        st.w(nodes + 0xB0 * k + 0xA8, struct.pack('<2I', PRIMS + 0x40 * k, PRIMS + 0x2000 + 0x40 * k))


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    ufo_state(st, base, side, UFO)
    for nodes in NODES:
        tree(st, nodes, rng.choice((1, 4, 5, 9, 17)))
    st.w32(0x8006EE90, rng.randrange(2))
    st.w(base + BLINKS, [rng.choice((0, 1, 1, 2)), rng.choice((0, 5, 6, 11, 12, 17, 18, rng.randrange(256))),
                         rng.randrange(3)])
    for who in (0, 1):
        st.w(base + HEADS + 8 * who, struct.pack(
            '<hhHB', rng.choice((0, 992, 1008, 1024, 2016, 2032, 2047, rng.randrange(2048))), rng.choice((16, 32)),
            rng.choice((*HEAD_EVENTS, *HEAD_EVENTS, *TURNED, 2399, 2408, 2409, 2418, 2503, 2507, 2513, 2517, 0xFFFF)),
            rng.choice((0, 1, 1, 2, 99))))
        st.w(base + LIGHTS + 4 * who, struct.pack('<hBB', rng.choice((0, 8, 0x78, 0x80, rng.randrange(0x81))),
                                                  rng.choice((0, 1)), rng.choice((0, 1))))


def arguments(name, rng, base, side):
    who = rng.randrange(4)
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    events = (0, 901, 902, 903, *HEAD_EVENTS)
    return ufo_arguments(name, rng, base, UFO) or {
        'ChichiSally_HeadEvent': lambda: [a, rng.choice((*HEAD_EVENTS, *HEAD_EVENTS, 2407, 2417))],
        'ChichiSally_LightIfShown': lambda: [a, rng.randrange(2)],
        'ChichiSally_HeadUpdate': lambda: [a, rng.randrange(2)],
        'ChichiSally_DrawLight': lambda: [a, rng.choice((0, 1, 0x10000, 0x10001))],
        'ChichiSally_Event': lambda: [a, rng.choice((*events, *events, 900, 904, 2399, 2408, 2409, 2418,
                                                     rng.randrange(1 << 32)))],
        'ChichiSally_Blink': lambda: [a, rng.choice((-1, 0, 0, 0, 1, 1, 2)) & 0xFFFFFFFF],
        'ChichiSally_DrawTreeA': lambda: [rng.choice((NODES[who], NODES[who], NODES[who], 0))],
        'ChichiSally_DrawTreeB': lambda: [rng.choice((NODES[who], NODES[who], NODES[who], 0))],
    }.get(name, lambda: [a])()


UNITS = units('chichi_sally', 14, ROUTINES, 0x3558, 0x0004, state, arguments, nested=OUTER)
