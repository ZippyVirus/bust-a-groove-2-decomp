"""Comet (id 2): every routine of the overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, MATCH_SIDE, NODES, OT, SCRATCH, STAGE, units
from chichi_sally import tree
from columbo import actor_list

ROUTINES = {
    'Comet_GetActors': 0x0004, 'Comet_SwapActors': 0x0080, 'Comet_AttackReset': 0x00A4, 'Comet_AttackStart': 0x0194,
    'Comet_AttackUpdate': 0x0240, 'Comet_StateIdle': 0x0390, 'Comet_StateRise': 0x0398, 'Comet_StateFly': 0x04DC,
    'Comet_StateDrop': 0x08C0, 'Comet_StateJudge': 0x093C, 'Comet_StateShrink': 0x0AFC, 'Comet_StateHop': 0x0D78,
    'Comet_StateHopGlow': 0x0EE4, 'Comet_StateGrow': 0x11F0, 'Comet_StateRest': 0x13BC, 'Comet_StateMiss': 0x144C,
    'Comet_StateCounter': 0x14B8, 'Comet_BouncersOn': 0x16D0, 'Comet_Burst': 0x173C, 'Comet_BouncersInit': 0x18A4,
    'Comet_BouncersDraw': 0x199C, 'Comet_GlowDraw': 0x1C34, 'Comet_ParticlesOff': 0x1E68, 'Comet_ParticleAdd': 0x1E8C,
    'Comet_ParticlesMove': 0x1F38, 'Comet_ParticlesDraw': 0x1FAC, 'Comet_RingsUpdate': 0x2138, 'Comet_RingsLand': 0x22BC,
    'Comet_FlashAdd': 0x246C, 'Comet_FlashesDraw': 0x24FC, 'Comet_RingSpawn': 0x26D4, 'Comet_RingDraw': 0x28C4,
    'Comet_SparksOff': 0x2E2C, 'Comet_SparkAdd': 0x2E54, 'Comet_SparksMove': 0x2FBC, 'Comet_SparksDraw': 0x3118,
    'Comet_SpriteTurned': 0x3284, 'Comet_SpriteStanding': 0x3624, 'Comet_NodeMap': 0x3878, 'Comet_TreeWalkA': 0x3A38,
    'Comet_DrawTreeA': 0x3B5C, 'Comet_TreeWalkB': 0x3BA4, 'Comet_DrawTreeB': 0x3D08, 'Comet_Event': 0x3D50,
    'Comet_AttackEvent': 0x47C4, 'Comet_Blink': 0x47EC, 'Comet_PrePose': 0x4A70, 'Comet_PostPose': 0x4A78,
    'Comet_Setup': 0x4B68,
}
DATA, BSS, END = 0x5314, 0x60B4, 0x69E5
# where the variables of shared/cage.c are in this overlay; frame_until and cell are in the data block
CAGE = dict(fn=0x5314, frame_until=0x534C, particle=0x60D4, state=0x6494, frames=0x649C, timer=0x64A4, bouncer=0x64B4,
            ring=0x64E4, actor=0x68D4, spark=0x68E4, event=0x69E4)
PARTICLES, RINGS, SPARKS, RING = 48, 6, 16, 0xA8
EVENTS = (0, *range(1, 7), *range(101, 107), 201, 202, *range(301, 305), 901, 902, 903, 1200, 1201)
NEIGHBOURS = (7, 100, 107, 200, 203, 300, 305, 900, 904, 1199, 1202)
MAPS = ((16, 17, 21, 22, 19, 20, 23, 24, 26, 25, 27, 38, 40), (16, 18, 25, 26, 21, 23, 27, 28, 30, 29, 31, 42, 44))
OUTER = {'Comet_TreeWalkA': 'Comet_DrawTreeA', 'Comet_TreeWalkB': 'Comet_DrawTreeB'}
CAGE_RETURNS = (
    'StateIdle StateRise StateFly StateDrop StateJudge StateShrink StateHop StateHopGlow StateGrow StateRest StateMiss '
    'StateCounter BouncersOn Burst BouncersInit BouncersDraw GlowDraw ParticlesOff ParticleAdd ParticlesMove '
    'ParticlesDraw RingsUpdate RingsLand FlashAdd FlashesDraw RingSpawn RingDraw SparksOff SparkAdd SparksMove '
    'SparksDraw').split()


def cage_units(character, at):
    """What `units` has to know about shared/cage.c: the routines with a result, the table of the states, and the bytes that
    C does not define. A new ring's points are copies of a vector whose fourth number nobody sets."""
    pads = [(at['ring'] + RING * k + 8 * n + 6, 2) for k in range(RINGS) for n in range(8)]
    return dict(returns={f'{character}_{n}' for n in CAGE_RETURNS}, tables=[(at['fn'], 12, f'{character}_State')],
                undefined={f'{character}_{n}': pads for n in ('RingSpawn', 'StateFly', 'StateCounter')})


def cage_timing(rng):
    """(frames, timer) of one slot: often at one of the times when a state ends, one before or one after. At least 4
    frames, because the routines divide by a quarter of them."""
    frames = rng.choice((4, 30, 60, 120, rng.randrange(4, 0x400)))
    half, quarter = frames >> 1, frames >> 2
    ends = (half, quarter + half, 2 * quarter + half, quarter, 2 * frames + quarter, 2 * (quarter + frames), frames,
            half + quarter + 2 * (quarter + frames), 2 * (quarter + frames) - 5, 2 * (quarter + frames) - 16,
            2 * frames + quarter + quarter // 2, rng.randrange(4 * frames))
    return frames, max(0, rng.choice(ends) + rng.choice((-1, 0, 0, 1)))


def near(rng, limit, step=0):
    """A number at a limit, just beside it, or anywhere."""
    return limit - step + rng.choice((-1, 0, 1, rng.randrange(-0x800, 0x800)))


def cage_state(st, base, side, at):
    """The attack's variables (shared/cage.c): `at` says where each one is."""
    rng = st.rng
    actor_list(st, base + at['actor'], side)
    if rng.randrange(8):                                    # most routines need a target
        st.w32(base + at['actor'] + 12, rng.choice(ACTORS[1::2]))
    for slot in (0, 1):
        frames, timer = cage_timing(rng)
        st.w32(base + at['state'] + 4 * slot, rng.choice((0, 9, 9, rng.randrange(12))))
        st.w32(base + at['frames'] + 4 * slot, frames)
        st.w32(base + at['timer'] + 4 * slot, timer)
    st.w8(base + at['event'], rng.choice((0, 1, 1)))
    floor = rng.randrange(-0x1000, 0x1000)
    st.w32(STAGE + 0x34 + 0x18, floor)                      # the stage's height
    for actor in ACTORS:
        st.w8(actor + 2, rng.choice((0, 1, 1)))
        st.w8(actor + 4, rng.choice((6, 2, rng.randrange(18))))
        st.w(actor + 0x810, struct.pack('<3i', *(rng.randrange(-0x2000, 0x2000) for _ in range(3))))
        st.w32(actor + 0x14BC, rng.choice((0, -5, 1, rng.randrange(0x1000))))           # root and draw: the heights
        st.w32(actor + 0x14DC, floor + rng.randrange(-0x400, 0x400))
        st.w32(actor + 0x14E8, rng.choice((85, 85, 86, 84, rng.randrange(1, 400))))     # scale_a, _b, _c, _base
        st.w32(actor + 0x14F8, rng.choice((0x1000, 0x10, rng.randrange(0x1800))))
        sizes = rng.choice(((0xEFF, 0xF00, 0xF00, 0x1000, 0x1000), (0x10, 0x10F, 0x110, 0xFFF, rng.randrange(0x1400))))
        st.w(actor + 0x1504, struct.pack('<3i', *(rng.choice(sizes) for _ in range(3))))
        st.w32(actor + 0x1518, rng.choice((85, 85, 86, 120, rng.randrange(1, 400))))
        st.w(actor + 0x1524, struct.pack('<3i', *(rng.randrange(-0x2000, 0x2000) for _ in range(3))))
        st.w32(actor + 0x154C, rng.choice((93, 92, 94, 5, 7, 0)))
    full = rng.randrange(6)
    for k in range(PARTICLES):
        st.w(base + at['particle'] + 20 * k, struct.pack(
            '<9h2B', *(rng.randrange(-0x1000, 0x1000) for _ in range(6)), *(rng.randrange(-0x100, 0x100) for _ in range(3)),
            rng.choice((120, 0, 112, 8 * rng.randrange(16))), 1 if full == 0 else rng.choice((0, 1, 1))))
    for k in (0, 1):
        kind = rng.randrange(4)
        st.w(base + at['bouncer'] + 24 * k, struct.pack(
            '<8hi2B', *(rng.choice((0, 1, rng.randrange(-0x800, 0x800))) for _ in range(8)), kind,
            rng.choice((0, 1, 1, 1)), rng.randrange(3)))
    for k in range(RINGS):
        step = rng.randrange(-0x100, 0x100)
        st.random(base + at['ring'] + RING * k, 0x94)
        st.w(base + at['ring'] + RING * k + 0x94, struct.pack('<3i', *(rng.randrange(-0x1000, 0x1000) for _ in range(3))))
        st.w16(base + at['ring'] + RING * k + 0xA0, step)
        st.w32(base + at['ring'] + RING * k + 0xA4, rng.choice((0, 1, 1, 29, 30, 31, 32, rng.randrange(40))))
    busy = rng.randrange(5)
    for k in range(SPARKS):
        life = rng.choice((1, 16, 17, 99)) if busy == 0 else rng.choice((0, 99, 99, 1, 2, 16, 17, 98, 100, rng.randrange(17)))
        st.w(base + at['spark'] + 16 * k, struct.pack(
            '<3h3hHB', rng.randrange(-0x800, 0x800), rng.choice((0, 1, 5, near(rng, floor), rng.randrange(0x800))),
            rng.randrange(-0x800, 0x800), rng.randrange(-0x40, 0x40),
            rng.choice((0, 1, 8, 9, 10, -7, -8, rng.randrange(-0x80, 0x80))), rng.randrange(-0x40, 0x40),
            rng.randrange(0x10000), life))
    st.random(0x80055FCC, 4 * 0x30)                         # g_EffectSheets


def cage_arguments(name, rng, base, side, at):
    """The arguments of shared/cage.c's routines; None for any other."""
    routine = name.split('_')[1]
    a, slot = ACTORS[2 * rng.choice((side, side, side, side ^ 1))], rng.randrange(2)
    small = lambda: rng.randrange(-0x80, 0x80) & 0xFFFFFFFF
    sprite = [*rng.randbytes(3), SCRATCH, rng.randrange(256), rng.randrange(256), rng.randrange(0x10000), rng.randrange(0x80),
              rng.randrange(0x80), rng.randrange(0x10000), rng.choice((40, 93, 375, rng.randrange(0x1000)))]
    if routine.startswith('State'):
        return [a, slot]
    return {
        'GetActors': lambda: [a, rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'SwapActors': lambda: [rng.choice((SCRATCH + 0x100, base + at['actor']))],
        'AttackStart': lambda: [a, rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500))), rng.randrange(1, 4)],
        'BouncersInit': lambda: [slot], 'BouncersDraw': lambda: [slot],
        'GlowDraw': lambda: [SCRATCH, rng.choice(ACTORS), slot],
        'ParticleAdd': lambda: [SCRATCH, SCRATCH + 8, small()],
        'FlashAdd': lambda: [SCRATCH, small(), small(), small()],
        'RingSpawn': lambda: [base + at['ring'] + RING * rng.randrange(RINGS), SCRATCH, SCRATCH + 8, rng.randrange(0x400)],
        'RingDraw': lambda: [base + at['ring'] + RING * rng.randrange(RINGS)],
        'SparkAdd': lambda: [SCRATCH],
        'SpriteTurned': lambda: [*sprite, rng.randrange(0x10000), rng.randrange(5), OT],
        'SpriteStanding': lambda: [*sprite, rng.randrange(5), OT],
    }.get(routine, lambda: None)()


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    costume = rng.choice((0, 1))
    for actor in ACTORS[2 * side:2 * side + 2]:
        st.w8(actor + 6, costume)
    st.w(base + 0x60B4, [rng.choice((0, 1, 2, 0xFF)) for _ in range(3)])
    blink = rng.choice((0, 1, 1, 2, 3))
    times = (5, 6, 11, 12, 17, 18) if blink == 1 else (5, 6, 29, 29, 30, 35, 36)
    st.w(base + 0x60B7, [blink, rng.choice((*times, rng.randrange(40))), rng.randrange(3), rng.choice((0, 0, 1)),
                         rng.choice(MAPS[costume][:10]), rng.choice(MAPS[costume][:10]), *MAPS[costume]])
    st.random(0x8005324C, 8 * 0x30)                         # g_CometTexP1, g_CometTexP2
    cage_state(st, base, side, CAGE)
    for nodes in NODES:
        tree(st, nodes, rng.choice((1, 4, 5, 9, 26, 30)))
    st.w32(0x8006EE90, rng.randrange(2))                    # g_DisplayBuffer
    for s in (0, 1):
        st.w(MATCH_SIDE + 0x32 * s + 0x2C, [rng.choice((0, 1, 2, 2, 2)), rng.choice((0, 0, 1))])


def arguments(name, rng, base, side):
    who = rng.randrange(4)
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    return cage_arguments(name, rng, base, side, CAGE) or {
        'Comet_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'Comet_AttackEvent': lambda: [a, rng.randrange(1, 4), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'Comet_Blink': lambda: [a, rng.choice((-1, 0, 0, 0, 1, 1, 2, 3, 4)) & 0xFFFFFFFF],
        'Comet_DrawTreeA': lambda: [rng.choice((NODES[who], NODES[who], NODES[who], 0))],
        'Comet_DrawTreeB': lambda: [rng.choice((NODES[who], NODES[who], NODES[who], 0))],
    }.get(name, lambda: [a])()


UNITS = units('comet', 2, ROUTINES, DATA, DATA, state, arguments, nested=OUTER, **cage_units('Comet', CAGE))
