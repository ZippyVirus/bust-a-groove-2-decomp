"""Hiro (id 8): every routine of the overlay, for both sides. See _characters.py."""
import struct

from _characters import ACTORS, units
from hustle_kong import card_arguments, card_state, card_units
from hustle_kong import ROUTINES as HUSTLE_KONG

ROUTINES = {
    'Hiro_PropReset': 0x0058, 'Hiro_PropEvent': 0x0124, 'Hiro_PropUpdate': 0x04CC, 'Hiro_SmokeMaybe': 0x052C,
    'Hiro_PropDraw': 0x0574, 'Hiro_FlightDraw': 0x070C, 'Hiro_SmokeStart': 0x0860, 'Hiro_SmokeAnimate': 0x0920,
    'Hiro_SmokeFrame': 0x0F30,
    # the attack lies as in Hustle Kong's overlay; CardDraw is 12 bytes longer here
    **{name.replace('HustleKong', 'Hiro'): at + (0x1010 if at <= 0x148C else 0x101C)
       for name, at in HUSTLE_KONG.items() if at < HUSTLE_KONG['HustleKong_NodeMap']},
    'Hiro_NodeMap': 0x3544, 'Hiro_Event': 0x3654, 'Hiro_AttackEvent': 0x3D28, 'Hiro_Blink': 0x3D50, 'Hiro_PrePose': 0x3FD4,
    'Hiro_PostPose': 0x3FF4, 'Hiro_Setup': 0x40C0,
}
DATA, BSS, END = 0x4378, 0x50B8, 0x5239
# where the variables of shared/card.c are in this overlay; fn is in the data block
CARD = dict(fn=0x5094, state=0x5140, frames=0x5148, timer=0x5150, actor=0x5158, start=0x5168, card=0x5178, ribbon=0x51A8,
            event=0x5238)
HAND, HEAD, SMOKE, SMOKE_ROW = 0x50C8, 0x50F8, 0x5128, 0x5138
TEXTURES = 0x80053A2C                                       # g_HiroTex
PROPS, PROP_LOCALS = 0x80162800, 0x80162E00                 # the prop's two nodes for each side, and their rotations
EVENTS = (0, *range(1, 7), *range(101, 107), *range(301, 305), 901, 902, 903, *range(1800, 1804), 1810, 1811, 1820, 1821)
NEIGHBOURS = (7, 100, 107, 300, 305, 900, 904, 1799, 1804, 1809, 1812, 1819, 1822, 1830)
PROP_EVENTS = (1810, 1811, 1812, 1820, 1821, 1823, 1830)
PROP_NEIGHBOURS = (1809, 1813, 1819, 1822, 1824, 1829, 1831)


def near(rng, limit, step):
    """An angle that this call brings to `limit`, one further or one less, or any other."""
    return rng.choice((limit - step, limit - step + 1, limit - step - 1, limit, rng.randrange(0x900)))


def props(st, base):
    """The prop's model and what is in the air."""
    rng = st.rng
    step = rng.choice((1, 1, 1, 2, 3, 0))
    st.w32(0x8006EE8C, step)                                # g_FrameStep
    for side in (0, 1):
        at = PROPS + 0x200 * side
        st.w32(0x80060E20 + 8 * side, at)
        st.random(at, 2 * 0xB0)
        for n in (0, 1):
            st.w32(at + 0xB0 * n + 0x28, PROP_LOCALS + 0x40 * side + 0x20 * n)
    st.random(PROP_LOCALS, 0x80)
    for k in (0, 1):
        st.w16(base + (HAND + 0x22, HEAD + 0x2A)[k], near(rng, rng.choice((0x400, 0x800)), step * (24, 32)[k]))
        st.w16(base + (HAND + 0x20, HEAD + 0x28)[k], rng.randrange(-0x2000, 0x2000))
        st.w(base + (HAND, HEAD)[k] + 0x14, struct.pack('<3i', *(rng.randrange(-0x4000, 0x4000) for _ in range(3))))
    st.w8(base + HAND + 0x24, rng.choice((0, 1, 1)))
    # 1600 and 1601 are tested for, but 1820 and 1821 are the events that throw it
    st.w16(base + HEAD + 0x2C, rng.choice((1600, 1601, 1820, 1821)))
    st.w(base + HEAD + 0x2E, [rng.choice((0, 1, 1)), rng.choice((0, 1))])


def smoke(st, base):
    """The smoke, and what its size depends on."""
    rng = st.rng
    st.w16(base + SMOKE + 8, rng.choice((0, 2, 3, 4, 5, -1)))
    st.w(base + SMOKE + 12, [rng.choice((0, 0, 1, 2)), rng.choice((1, 9, 10, 11, 12, 20, 20, 21, rng.randrange(1, 22))),
                             rng.choice((0, 1, 1, 1))])
    st.w8(base + SMOKE_ROW, rng.choice((0, 1, 2, 0xFF)))
    for at in ACTORS:
        for scale in (0x14E4, 0x14F4, 0x1504, 0x1514):
            st.w(at + scale, struct.pack('<3i', *(rng.choice((0x1000, 0x1000, rng.randrange(0x800, 0x2000)))
                                                  for _ in range(3))))


def state(st, base, side):
    """Every variable, more often with the values the routines test for."""
    rng = st.rng
    st.random(base + BSS, END - BSS)
    st.random(TEXTURES, 8 * 0x30)
    card_state(st, base, side, CARD)
    st.w(base + BSS, [rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 2, 0xFF)), rng.choice((0, 1, 1, 2, 3, 4)),
                      rng.choice((5, 6, 11, 12, 17, 18, 29, 30, 35, 36, rng.randrange(40))), rng.randrange(3),
                      rng.choice((0, 0, 1)), rng.choice((15, 19, 21, 23)), rng.choice((18, 20, 22, 24))])
    props(st, base)
    smoke(st, base)
    for at in ACTORS:
        st.w8(at + 0x80A, rng.choice((12, 25)))             # his head
    # the smoke and the blink start when the low byte is 0
    st.rets['rand'] = [rng.choice((rng.randrange(0x8000), rng.randrange(0x8000), 0, 0x100, 0x80, 0x7F80))
                       for _ in range(211)]
    st.w16(0x8005E6A4, rng.choice((1, 2, 3, 4, 5, 0)))      # g_GameType


def arguments(name, rng, base, side):
    a = ACTORS[2 * rng.choice((side, side, side, side ^ 1))]
    return card_arguments(name, rng, base, side, CARD) or {
        'Hiro_PropEvent': lambda: [a, rng.choice((*PROP_EVENTS, *PROP_EVENTS, *PROP_NEIGHBOURS,
                                                  rng.randrange(-0x8000, 0x8000))) & 0xFFFFFFFF],
        'Hiro_FlightDraw': lambda: [],
        'Hiro_SmokeFrame': lambda: [a, rng.choice((0, 1, 2, 0xFF, rng.randrange(1 << 32)))],
        'Hiro_Event': lambda: [a, rng.choice((*EVENTS, *EVENTS, *NEIGHBOURS, 1803, 1803, 1803, rng.randrange(1 << 32)))],
        'Hiro_AttackEvent': lambda: [a, rng.choice((0, 0, 0, 1)), rng.choice((1, 30, 60, 120, rng.randrange(1, 0x500)))],
        'Hiro_Blink': lambda: [a, rng.choice((-1, 0, 0, 0, 1, 1, 2, 3, 4)) & 0xFFFFFFFF],
    }.get(name, lambda: [a])()


UNITS = units('hiro', 8, ROUTINES, DATA, 4, state, arguments, **card_units('Hiro', CARD))
