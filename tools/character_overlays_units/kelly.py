"""Kelly (id 4): every routine of her overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, NODES, SCRATCH, STAGE, arg, digest, hashed, mem, read, units, write
from mcload import PROPS_STUBS, props_arguments, props_state

ROUTINES = {
    'Kelly_GetActors': 0x01E4, 'Kelly_SwapActors': 0x0260, 'Kelly_AttackReset': 0x0284, 'Kelly_AttackStart': 0x0300,
    'Kelly_Retarget': 0x0694, 'Kelly_AttackUpdate': 0x0990, 'Kelly_PropsUpdate': 0x09E4, 'Kelly_AttackJudge': 0x1014,
    'Kelly_PropDraw': 0x1164, 'Kelly_LineStep': 0x133C, 'Kelly_RingsInit': 0x1490, 'Kelly_RingsUpdate': 0x14EC,
    'Kelly_RingDraw': 0x1684, 'Kelly_SparklesInit': 0x1A10, 'Kelly_SparklesUpdate': 0x1B2C, 'Kelly_SparkleScatter': 0x1EA8,
    'Kelly_SparkleFall': 0x214C, 'Kelly_ChainInit': 0x23B8, 'Kelly_ChainFollow': 0x2440, 'Kelly_SparksClear': 0x24D8,
    'Kelly_SparkAt': 0x2518, 'Kelly_SparksDraw': 0x2564, 'Kelly_SoundsInit': 0x26BC, 'Kelly_SoundsUpdate': 0x2734,
    'Kelly_RibbonOff': 0x27F8, 'Kelly_RibbonStart': 0x2814, 'Kelly_RibbonUpdate': 0x292C, 'Kelly_RibbonInit': 0x2A74,
    'Kelly_RibbonDraw': 0x2B34, 'Kelly_MatrixNormal': 0x2E6C, 'Kelly_VecNormalize': 0x2F7C, 'Kelly_HairTip': 0x3050,
    'Kelly_HairUpdate': 0x3154, 'Kelly_PoseNodes': 0x38D4, 'Kelly_Pose': 0x3AEC, 'Kelly_NodeMap': 0x3DBC,
    'Kelly_Event': 0x3FE4, 'Kelly_AttackEvent': 0x4A70, 'Kelly_Blink': 0x4A98, 'Kelly_PrePose': 0x4D1C,
    'Kelly_PostPose': 0x4D24, 'Kelly_Setup': 0x4E1C,
}
DATA, BSS, END = 0x54F0, 0x61EC, 0x68AD
PROPS_AT = dict(target=0x61EC, actor=0x628C, prop=0x629C, on=0x637C, frames=0x6380, missed=0x6384, power=0x6386, ring=0x638C,
                sparkle=0x63DC, link=0x64AC, spark=0x66AC, phase_step=0x6724, phase=0x6726, show=0x6728, told=0x6729)
SPARKLES, SPARKLE, LINKS, RIBBON_LINK, HAIR = 7, 0x18, 8, 0x2C, 4
SPARKLE_AT, SOUNDS, RIBBON, TIPS, FACE, MAP = 0x63DC, 0x672C, 0x673C, 0x622C, 0x626C, 0x6276
TEXTURES, POSE_ACTOR = 0x800534EC, 0x80060E1C               # g_KellyTex, g_PoseActor_Kelly
# her twenty node numbers in each costume, as Setup writes them
NODE_MAPS = ((22, 23, 27, 29, 25, 26, 28, 30, 31, 32, 14, 8, 1, 0, 15, 16, 17, 33, 46, 48),
             (18, 19, 23, 25, 21, 22, 24, 26, 27, 28, 13, 8, 1, 0, 14, 15, 16, 29, 42, 44))
EVENTS = (*range(7), *range(101, 107), 201, 202, *range(301, 305), 901, 902, 903, 1400, 1401, 1410, 1411)
NEIGHBOURS = (7, 100, 107, 200, 203, 300, 305, 900, 904, 1399, 1402, 1409, 1412)
WORLD, SIBLING, CHILD = 0x2C, 0x94, 0x98                    # in a node
GTE = ROUTINES['Kelly_MatrixNormal'], ROUTINES['Kelly_HairTip']         # the two routines with GTE instructions


def hit_plane(uc, _regs):
    """Segment_HitPlane: whether the line meets the plane, and where. It fills the fourth word too, which the game's leaves."""
    h = digest(*(read(uc, arg(uc, k), 12) for k in range(5)))
    write(uc, arg(uc, 5), struct.pack('<4i', *(int.from_bytes(h[2 * k:2 * k + 2], 'little') - 0x8000 for k in range(3)), 0))
    return h[6] % 3 % 2


STUBS = {
    **PROPS_STUBS,
    'LoadAverage12': (0x800479DC, (mem(12), mem(12), 32, 32, 32), hashed([(0, 12), (1, 12)], [(4, 12)], [2, 3])),
    'Pose_BlendMatrix': (0x80012140, (mem(0x12), mem(0x12), 32, 32, 32), hashed([(0, 0x12), (1, 0x12)], [(2, 0x12)], [3, 4])),
    'Segment_HitPlane': (0x80018998, (*[mem(12)] * 5, 32), hit_plane),
}


def small_matrix(rng):
    """A matrix as a node has it: a turn of at most 1.0 and a place near the stage's middle."""
    return struct.pack('<9hH3i', *(rng.randrange(-4096, 4097) for _ in range(9)), 0, *(rng.randrange(-0x1000, 0x1000) for _ in range(3)))


def tree(st, nodes):
    """Links between the first nodes of a list: each is the child or the sibling of one before it."""
    rng = st.rng
    for n in range(48):
        st.w(nodes + 0xB0 * n + SIBLING, bytes(8))
    free = [nodes + SIBLING, nodes + CHILD]
    for n in range(1, rng.randrange(1, 24)):
        at = nodes + 0xB0 * n
        st.w32(free.pop(rng.randrange(len(free))), at)
        free += [at + SIBLING, at + CHILD]


def hair_state(st, base, side):
    """The pose: small turns and places, tips near their nodes, wind or none."""
    rng = st.rng
    st.w32(POSE_ACTOR, ACTORS[2 * side])
    for actor, nodes in zip(ACTORS, NODES):
        st.w8(actor + 3, rng.choice((0, 1, 1, 1)))
        st.w8(actor + 0x80A, rng.choice((12, 13)))
        size = rng.choice((0x1000, 0x2000))
        st.w32(actor + 0x14EC, size + rng.choice((0, 0, 1, -1, -0x800)))
        st.w32(actor + 0x151C, size)
        for n in range(18):
            st.w(nodes + 0xB0 * n + WORLD, small_matrix(rng))
    for k in range(HAIR):
        st.w(base + TIPS + 16 * k, struct.pack('<4i', *(rng.randrange(-0x1000, 0x1000) for _ in range(3)), rng.randrange(1 << 31)))
    wind = [rng.randrange(-200, 200) for _ in range(3)]
    st.w(STAGE + 0x54, struct.pack('<4h', *rng.choice(((0, 0, 0), (0, 0, 0), wind, (0, 0, wind[2]), (wind[0], 0, 0), (0, wind[1], 0))),
                                   rng.randrange(0x7FFF)))
    st.rets['Gte_Dot'] = [rng.choice((-1, 0, 1, -5000, 5000)) for _ in range(5)]


def ribbon_state(st, base):
    rng = st.rng
    for k in range(LINKS):
        here = base + RIBBON + RIBBON_LINK * k
        st.w(here, struct.pack('<18h2I', *(rng.randrange(-600, 600) for _ in range(16)), rng.randrange(0x101), rng.randrange(0x7FFF),
                               here - RIBBON_LINK if k else 0, here + RIBBON_LINK if k < LINKS - 1 else 0))
    st.w8(base + 0x68AC, rng.choice((1, 1, 1, 0, 2)))


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.random(TEXTURES, 8 * 0x30)
    props_state(st, base, side, PROPS_AT)
    nodes = rng.choice(NODE_MAPS)
    st.w(base + FACE, [*(rng.choice((0, 1, 2, 0xFF)) for _ in range(3)), rng.choice((0, 1, 1, 2, 3, 4)),
                       rng.choice((5, 6, 11, 12, 17, 18, 29, 30, 35, 36, rng.randrange(40))), rng.randrange(3),
                       rng.choice((*(n - 1 for n in nodes[14:17]), nodes[10] - 1, rng.randrange(20))), rng.choice((0, 0, 1)),
                       rng.choice(nodes[:4]), rng.choice(nodes[4:8]), *nodes])
    for k in range(SPARKLES):
        st.w(base + SPARKLE_AT + SPARKLE * k, struct.pack(
            '<12h', *(rng.randrange(-600, 600) for _ in range(3)), 0, rng.randrange(0x1000), rng.randrange(0x1000),
            rng.randrange(48, 96), rng.randrange(-128, 129), rng.randrange(-128, 129), rng.randrange(0x7FFF), rng.randrange(0x7FFF),
            rng.choice((0, 1, 2, 3, rng.randrange(-20, 20)))))
    for k in range(3):
        st.w(base + SOUNDS + 4 * k, struct.pack('<2h', rng.choice((0, 1, 2, 3, rng.randrange(-20, 41))), rng.choice((0, 0, 1))))
    st.w(base + SOUNDS + 12, [rng.choice((1, 1, 0, 2, 0xFF)), rng.choice((0, 1, 2, 3, 4, 0x80, rng.randrange(256)))])
    ribbon_state(st, base)
    hair_state(st, base, side)
    tree(st, NODES[2 * side])


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    nodes = NODES[2 * side]
    matrix = nodes + 0xB0 * rng.randrange(18) + WORLD
    return props_arguments(name, rng, base, side, PROPS_AT) or {
        'Kelly_MatrixNormal': lambda: [matrix, rng.choice((SCRATCH, matrix))],
        'Kelly_HairTip': lambda: [matrix, SCRATCH],
        'Kelly_HairUpdate': lambda: [a, rng.randrange(HAIR)],
        'Kelly_PoseNodes': lambda: [rng.choice((nodes, nodes, nodes, nodes, 0)), SCRATCH, SCRATCH + 0x20],
        'Kelly_Pose': lambda: [nodes, SCRATCH, SCRATCH + 0x20, SCRATCH + 0x40,
                               rng.choice((0, 0x800, 0xFFF, 0x1000, 0x1000, 0x1001)), SCRATCH + 0x60],
        'Kelly_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'Kelly_AttackEvent': lambda: [a, rng.choice((0, 0, 0, 1)), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'Kelly_Blink': lambda: [a, rng.choice((-1, 0, 0, 0, 1, 1, 2, 3, 4)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


def vector(rng):
    """What VecNormalize takes: a vector in t0..t2, which is where its result is too."""
    size = rng.choice((8, 100, 4096, 30000))
    return dict(zip(('t0', 't1', 't2'), (rng.randrange(-size, size + 1) for _ in range(3))))


UNITS = units('kelly', 4, ROUTINES, DATA, 4, state, arguments, returns={'Kelly_LineStep'}, stubs=STUBS,
              gte={n: GTE for n in ('Kelly_MatrixNormal', 'Kelly_VecNormalize', 'Kelly_HairUpdate', 'Kelly_PoseNodes', 'Kelly_Pose')},
              registers={'Kelly_VecNormalize': vector})