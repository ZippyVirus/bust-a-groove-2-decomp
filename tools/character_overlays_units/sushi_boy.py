"""Sushi Boy (id 13): every routine of the overlay, for both sides. See _characters.py."""

from _characters import ACTORS, units
import comet

CAGE_LATER = 0x458                      # his attack is Comet's (shared/cage.c), this much later in the overlay
ROUTINES = {
    'SushiBoy_TrailInit': 0x0004, 'SushiBoy_TrailUpdate': 0x0108, 'SushiBoy_TrailDraw': 0x0144,
    **{name.replace('Comet_', 'SushiBoy_'): at + CAGE_LATER for name, at in comet.ROUTINES.items()
       if at < comet.ROUTINES['Comet_NodeMap']},
    'SushiBoy_NodeMap': 0x3CD0, 'SushiBoy_PaletteSet': 0x3DB8, 'SushiBoy_Event': 0x3E64, 'SushiBoy_AttackEvent': 0x42EC,
    'SushiBoy_Blink': 0x4314, 'SushiBoy_PrePose': 0x4438, 'SushiBoy_PostPose': 0x4440, 'SushiBoy_Setup': 0x452C,
}
DATA, BSS, END = 0x4630, 0x53A0, 0x5D91
CAGE = dict(fn=0x4640, frame_until=0x4678, particle=0x5480, state=0x5840, frames=0x5848, timer=0x5850, bouncer=0x5860,
            ring=0x5890, actor=0x5C80, spark=0x5C90, event=0x5D90)
TRAIL, LINKS = 0x53B0, 6
EVENTS = (0, 1, 4, 101, 102, 103, 201, 202, 901, 902, 903, 2300, 2301)
NEIGHBOURS = (2, 3, 5, 100, 104, 200, 203, 900, 904, 2299, 2302)


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.w(base + BSS, [rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 0xFF)), rng.choice((0, 1, 1, 2)),
                      rng.choice((5, 6, 11, 12, 17, 18, rng.randrange(20))), rng.randrange(3)])
    st.w16(base + 0x53A6, rng.choice((0, 0x7FF, 0x800 - 24, 0x800 - 25, 0x800 - 48, rng.randrange(0x800))))
    used = rng.choice((LINKS, LINKS, 1, 3))                 # the trail: how many follow each other
    for k in range(LINKS):
        leader = rng.choice((k - 1, k - 1, k - 1, rng.randrange(LINKS))) if k else 0
        st.w32(base + TRAIL + 32 * k + 0x18, base + TRAIL + 32 * leader)
        st.w32(base + TRAIL + 32 * k + 0x1C, base + TRAIL + 32 * (k + 1) if k + 1 < used else 0)
    st.w(base + 0x5470, [rng.choice((14, 20)), rng.choice((17, 18)), rng.choice((*range(8), 0xFF))])
    st.random(0x8005408C, 6 * 0x30)                         # g_SushiBoyTexP1, g_SushiBoyTexP2
    comet.cage_state(st, base, side, CAGE)
    for actor in ACTORS:
        st.w(actor, [rng.choice((1, 1, 1, 1, 0, 2)) for _ in range(3)])


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    version = rng.randrange(8)
    return comet.cage_arguments(name, rng, base, side, CAGE) or {
        'SushiBoy_PaletteSet': lambda: [a, rng.choice((version, version, version, 0xFF, version | 0x100))],
        'SushiBoy_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, rng.randrange(1 << 32)))],
        'SushiBoy_AttackEvent': lambda: [a, rng.randrange(1, 4), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'SushiBoy_Blink': lambda: [a, rng.choice((-1, 0, 1, 1, 2)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


UNITS = units('sushi_boy', 13, ROUTINES, DATA, DATA, state, arguments, **comet.cage_units('SushiBoy', CAGE))
