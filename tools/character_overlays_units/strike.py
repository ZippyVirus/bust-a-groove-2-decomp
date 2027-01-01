"""Strike (id 1): every routine of his overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, MATCH_SIDE, SCRATCH, units

ROUTINES = {
    'Strike_GetActors': 0x0010, 'Strike_SwapActors': 0x008C, 'Strike_AttackReset': 0x00B0,
    'Strike_AttackStart': 0x0128, 'Strike_AttackUpdate': 0x0210, 'Strike_AttackIdle': 0x02EC,
    'Strike_AttackCrack': 0x02F4, 'Strike_AttackJudge': 0x04F4, 'Strike_AttackShatter': 0x072C,
    'Strike_AttackWait': 0x08BC, 'Strike_AttackEnd': 0x0938, 'Strike_AttackCounter': 0x0954,
    'Strike_CrackDraw': 0x0B88, 'Strike_SparksDraw': 0x1030, 'Strike_SparkSpawn': 0x1158,
    'Strike_ShardsInit': 0x1208, 'Strike_ShardsDraw': 0x1724, 'Strike_ShardsScatter': 0x19EC,
    'Strike_NodeMap': 0x1A78, 'Strike_ArmSpinA': 0x1C78, 'Strike_ArmSpinB': 0x1CDC, 'Strike_PaletteRowA': 0x1D40,
    'Strike_PaletteRowB': 0x1DF0, 'Strike_Event': 0x1EA0, 'Strike_AttackEvent': 0x2840, 'Strike_PrePose': 0x2868,
    'Strike_PostPose': 0x2870, 'Strike_Setup': 0x2958,
}
STATES = ['Strike_AttackIdle', 'Strike_AttackCrack', 'Strike_AttackJudge', 'Strike_AttackShatter',
          'Strike_AttackWait', 'Strike_AttackEnd', 'Strike_AttackCounter']
STATE_TABLE, CENTRE, BSS, ACTOR_LIST = 0x30DC, 0x30CC, 0x3E18, 0x4458

# node numbers as Strike_Setup sets them for the first and the second costume
NODE_BYTES = ((17, 21, 15, 16, 22, 24, 19, 20, 23, 25, 26, 27, 28, 29, 41, 43),
              (16, 20, 14, 15, 21, 23, 18, 19, 22, 24, 25, 26, 27, 28, 39, 41))
EVENTS = (0, 1, 2, 3, 4, 5, 6, 201, 202, 901, 902, 903, 1100, 1101, 1102, 1103, 1104, 1110, 1111, 1112, 1113, 1114, 1115,
          1116, 1117)


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, 0x4A6B - BSS)
    st.w(base + 0x3E18, [rng.choice((0, 1, 0xFF)), rng.choice((0, 1, 0xFF)), rng.choice((0, 1, 0xFF)), rng.choice((0, 1)),
                         rng.choice((0, 1))])
    st.w(base + 0x3E22, rng.choice((*NODE_BYTES, [rng.randrange(48) for _ in range(16)])))
    full = rng.randrange(8) == 0                            # no free spark
    for k in range(128):
        st.w(base + 0x3E38 + 12 * k + 8, struct.pack('<2h', rng.randrange(4), 1 if full else rng.choice((0, 0, 1))))
    for i in (0, 1):
        frames = rng.choice((1, 30, 60, rng.randrange(1, 400)))
        st.w16(base + 0x4438 + 2 * i, rng.randrange(7))
        st.w32(base + 0x4440 + 4 * i, rng.choice((0, 11, 12, 63, 64, 65, frames - 1, frames, frames + 1, 2 * frames - 1,
                                                  2 * frames, 2 * frames + 1, rng.randrange(128))))
        st.w32(base + 0x4448 + 4 * i, frames)
    me, other = ACTORS[2 * side:2 * side + 2], ACTORS[2 * (side ^ 1):2 * (side ^ 1) + 2]
    for k, at in enumerate(rng.choice((me + other, me + other, other + me))):
        st.w32(base + ACTOR_LIST + 4 * k, at)
    for k in range(128):
        st.w(base + 0x4468 + 12 * k, struct.pack('<2h', rng.choice((rng.randrange(512), rng.randrange(-64, 608))),
                                                 rng.choice((rng.randrange(240), rng.randrange(-64, 288)))))
    st.w8(base + 0x4A68, rng.choice((0, 1, 1)))
    st.w8(ACTORS[2 * (side ^ 1)] + 4, rng.choice((1, 1, rng.randrange(18))))        # Strike against Strike
    for s in (0, 1):
        st.w8(MATCH_SIDE + 0x32 * s + 0x2D, rng.choice((0, 1)))
    st.w(SCRATCH + 0x300, struct.pack('<2h', rng.randrange(512), rng.randrange(240)))


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    slot, frames = rng.randrange(2), rng.choice((1, 30, 60, rng.randrange(1, 400)))
    if name in STATES:
        return [a, slot]
    return {
        'Strike_GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Strike_SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + ACTOR_LIST))],
        'Strike_AttackStart': lambda: [a, frames, rng.randrange(1, 4)],
        'Strike_CrackDraw': lambda: [a, rng.choice((0, 1, 2, 3, 15, 16, rng.randrange(0x400)))],
        'Strike_SparksDraw': lambda: [],
        'Strike_SparkSpawn': lambda: [SCRATCH + 0x200],
        'Strike_ShardsInit': lambda: [rng.choice((base + CENTRE, SCRATCH + 0x300)), slot],
        'Strike_ShardsDraw': lambda: [slot],
        'Strike_ShardsScatter': lambda: [rng.randrange(7), slot],
        'Strike_ArmSpinA': lambda: [a, rng.randrange(-0x2000, 0x2000)],
        'Strike_ArmSpinB': lambda: [a, rng.randrange(-0x2000, 0x2000)],
        'Strike_PaletteRowA': lambda: [a, rng.randrange(2)],
        'Strike_PaletteRowB': lambda: [a, rng.randrange(2)],
        'Strike_Event': lambda: [a, rng.choice((rng.choice(EVENTS), rng.choice(EVENTS), rng.choice(EVENTS) + 1,
                                                rng.randrange(0x600), rng.randrange(1 << 32)))],
        'Strike_AttackEvent': lambda: [a, rng.randrange(1, 4), frames],
    }.get(name, lambda: [a])()


# The fourth halfword of a new spark's place is what lay on the caller's stack. Nothing reads it.
SPARK_PADS = [(0x3E38 + 12 * k + 6, 2) for k in range(128)]
# The last shard's fourth corner is read from behind the points (see Strike_ShardsInit), and that shard is never drawn.
LAST_CORNER = [(0x4468 + 12 * (64 * slot + 55) + at, 1) for slot in (0, 1) for at in (7, 11)]

UNITS = units('strike', 1, ROUTINES, 0x30CC, 0x0004, state, arguments, tables=[(STATE_TABLE, 7, 'Strike_State')],
              returns={*STATES, 'Strike_CrackDraw', 'Strike_SparksDraw', 'Strike_SparkSpawn', 'Strike_ShardsInit',
                       'Strike_ShardsDraw', 'Strike_ShardsScatter'},
              undefined={**dict.fromkeys(('Strike_AttackCrack', 'Strike_AttackCounter'), SPARK_PADS),
                         **dict.fromkeys(('Strike_ShardsInit', 'Strike_AttackReset', 'Strike_AttackStart',
                                          'Strike_AttackEvent', 'Strike_Setup'), LAST_CORNER)})
