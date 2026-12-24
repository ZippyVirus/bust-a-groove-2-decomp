"""prove_exe units: the overlay Setup routines of Kelly (4), Bi-O (9), Capoeira (10), Sushi Boy (13) and Michael Doi
(15), decomp/character_overlays/setup/*.c, NEW CE 2026-11-27 (same pattern as character_setups.py, Columbo).

One C per character, compiled at each copy's base (P1 801CC510, P2 801D3B64). The overlay's own callees are stubs at
base + offset; CE copies run the effect-module stub first (FX_REGISTER(), fx_register.h). Setup offsets come from
CharOverlay_Setup (executable 800549FC, word side * 19 + id). Bi-O's P2 overlay is a smaller build: its Setup and
callees sit at other offsets than P1 (one C, callees selected by OVL_BASE), so each side has its own entry.

Copies: every costume 1 / 2 copy of the retail inventory that the CE image also holds. Capoeira's costume-2 copies
(retail archive rows 161/162) are byte-identical aliases of costume 1 in retail (inventory module dbi_89_1 / dbi_90_0),
so the costume-1 retail proof covers them; the CE image has no vanilla Capoeira costume-2 copy (those rows hold
another module there), so no unit names them (a unit runs in every mode and would find no CE copy).

State: an actor record in free RAM (random bytes; +6 costume; +0x28 = the node list), a node list of 50 random
0xB0-byte nodes, random bytes over the overlay data Setup writes (Kelly's map, Sushi Boy's state byte), the Game Flow
effect-module pool words, random caller-saved registers at every stub return. The Setups return nothing (ret 0) and
read no stub result. Every stub stores a digest of the copy's window at its call (window_digest), so the order of
Setup's overlay-data writes relative to the calls is compared too. All of it lies in 80150000..80158040.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SETUP = ROOT / 'src/character_overlays_retail/setup'
BASES = (0x801CC510, 0x801D3B64)
ACTOR, NODES, NODE_COUNT = 0x80150000, 0x80154000, 50
P = 32                                      # pointer / int argument width

# character: (source, symbol, {side: (Setup offset, {callee: (offset, arg widths)})}, copies, overlay data [(off, n)])
_COMMON = lambda off, calls: {0: (off, calls), 1: (off, calls)}
CHARACTERS = {
    'Kelly': ('kelly_setup.c', 'Kelly_Setup', _COMMON(0x4E1C, {
        'Kelly_Event': (0x3FE4, (P, P)), 'Kelly_PropState': (0x4A98, (P, P)),
        'Kelly_ResetVectors': (0x284, ()), 'Kelly_ResetFlag': (0x27F8, (P,))}),
        ('Kelly - Costume 1', 'Kelly - Costume 2'), [(0x6276, 20)]),
    'Bi-O': ('bio_setup.c', 'BiO_Setup', {
        0: (0x30B4, {'BiO_Event_P1': (0x2DE0, (P, P)), 'BiO_ResetVectors_P1': (0xF9C, ()),
                     'BiO_ResetFlags_P1': (0xBEC, (P,))}),
        1: (0x252C, {'BiO_Event_P2': (0x2258, (P, P)), 'BiO_ResetVectors_P2': (0x414, ()),
                     'BiO_ResetFlags_P2': (0x64, (P,))})},
        ('Bi-O - Costume 1', 'Bi-O - Costume 2'), []),
    'Capoeira': ('capoeira_setup.c', 'Capoeira_Setup', _COMMON(0x2BBC, {
        'Capoeira_Event': (0x294C, (P, P)), 'Capoeira_ResetVectors': (0x104, ()),
        'Capoeira_ResetFlag': (0x25CC, (P,))}),
        ('Capoeira - Costume 1',), []),
    'Sushi Boy': ('sushi_boy_setup.c', 'SushiBoy_Setup', _COMMON(0x452C, {
        'Sushi_Event': (0x3E64, (P, P)), 'Sushi_PropState': (0x4314, (P, P)),
        'Sushi_InitEffects': (0x4FC, (P,)), 'Sushi_PlaceProps': (0x4, (P,))}),
        ('Sushi Boy - Costume 1', 'Sushi Boy - Costume 2'), [(0x5472, 1)]),
    'Michael Doi': ('michael_doi_setup.c', 'MichaelDoi_Setup', _COMMON(0x2154, {
        'Doi_Event': (0x1A8C, (P, P)), 'Doi_PropState': (0x1F34, (P, P)), 'Doi_ResetVectors': (0xE8, ())}),
        ('Michael Doi - Costume 1', 'Michael Doi - Costume 2'), []),
}

def make_state(base, data):
    def state(rng, pool):
        fx_tag = rng.choice([0x47584D46, 0x47584D46, 0, rng.randrange(1 << 32)])
        fx_mod0 = rng.randrange(1 << 32)
        fx_mod1 = rng.randrange(1 << 32)
        mem = []
        if 'CE_FxModTag' in pool:
            mem.append((pool['CE_FxModTag'], fx_tag, 4))
        if 'CE_FxMod' in pool:
            mem.extend([(pool['CE_FxMod'], fx_mod0, 4), (pool['CE_FxMod'] + 4, fx_mod1, 4)])
        actor = ACTOR + 4 * rng.randrange(0x400)
        nodes = NODES + 4 * rng.randrange(0x400)
        rec = bytearray(rng.randbytes(0x40))
        rec[6] = rng.choice([0, 0, 1, 4, 5, rng.randrange(256)])        # costume (Kelly's map choice)
        rec[0x28:0x2C] = nodes.to_bytes(4, 'little')
        blobs = [(actor, bytes(rec)), (nodes, rng.randbytes(0xB0 * NODE_COUNT))]
        blobs += [(base + off, rng.randbytes(n)) for off, n in data]
        return dict(mem=mem, bytes=blobs, args=[actor], rets={},
                    clobber=[rng.randrange(1 << 32) for _ in range(12)])
    return state


WINDOW = 0x7654                             # an overlay copy's window (prove_exe.compile_unit)
DIGESTS = 0x80158000                        # one 16-byte digest per stub, in compared free RAM


def window_digest(base, slot):
    """Stub model: a digest of the copy's whole window at the time of the call, stored at DIGESTS + 16 * slot.
    The final RAM compare sees the window's end state (since the 2026-11-27 harness fix; before it the stack mask
    801D0000..801F0400 hid most of it); each Setup calls each stub once, so the digests also make the ORDER of the
    window writes relative to the calls (Kelly's node map, Sushi Boy's state byte) part of the compared RAM."""
    import hashlib

    def model(uc, regs):
        data = bytes(uc.mem_read(base & 0x1FFFFFFF, WINDOW))
        uc.mem_write((DIGESTS + 16 * slot) & 0x1FFFFFFF, hashlib.blake2b(data, digest_size=16).digest())
        return 0
    return model


UNITS = []
for char, (src, sym, sides, copies, data) in CHARACTERS.items():
    for copy in copies:
        for side, base in enumerate(BASES):
            off, calls = sides[side]
            UNITS.append(dict(name=f'{sym}_{copy.split(" - ")[-1].replace("Costume ", "C")}_P{side + 1}',
                              symbol=sym, entry=base + off, source=SETUP / src, ret=0, state_with_pool=make_state(base, data),
                              overlay=f'{copy} - P{side + 1}', ovl_base=base,
                              stubs={n: (base + o, w, window_digest(base, j))
                                     for j, (n, (o, w)) in enumerate(calls.items())}))
