"""prove_exe units: character overlay Setup routines, batch b (Comet, Kitty-N, Hiro, Chichi and Sally, McLoad).
NEW CE 2026-11-27; same pattern as character_setups.py (decomp/character_overlays/setup/*.c).

One C per character, compiled at each copy's base (P1 801CC510, P2 801D3B64; costume 1 and 2 copies alike). The
overlay's own callees are stubs at base + offset; CE copies run the effect-module stub first, which the C states as
FX_REGISTER() (fx_register.h; the runner passes FX_SIDE / FX_HEADER of the copy it runs). Kitty-N's P2 overlay is a
different build (Setup at ovl+0x314C, other callee offsets), so it has its own entry; the C selects its callees by
OVL_BASE.

State: the actor (word-aligned in 80150000..80150400) with its node list pointer (+0x28) into 80158000.. and 32
random 0xB0-byte nodes (node indices used reach 0x1E); actor byte +6 (Comet's layout selector) zero or not; the
effect-module tag and slots; Comet's node map (its copy's BSS) random before the call.

Harness pitfall (found by the mutation check): prove_exe.compare masks the stack window 801D0000..801F0400, which
holds all of the P2 overlay window and P1 above 801D0000, so writes into a copy's own data there are not compared.
Comet's 13-byte node map (P1 801D25CD, P2 801D9C21) is in it, and Setup writes five entries it never reads. So the
last stub (Comet_InitA4, called after every map write) is a model that returns the map's CRC-32, and the Comet
units compare v0 (ret=32): Setup returns with the last callee's v0 in both the retail code and the compiled C.
"""
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SETUP = ROOT / 'src/character_overlays_retail/setup'
BASES = (0x801CC510, 0x801D3B64)
ACTORS, NODES = 0x80150000, 0x80158000
POSE = (32, 32)                       # (actor, flag) / (actor, which)

# entry: (source, symbol, Setup offset, {callee: (offset, arg widths)}, copies, sides)
CHARACTERS = {
    'Comet': ('comet_setup.c', 'Comet_Setup', 0x4B68,
              {'Comet_Event': (0x3D50, POSE), 'Comet_InitProps': (0x47EC, POSE), 'Comet_InitA4': (0xA4, (32,))},
              ('Comet - Costume 1', 'Comet - Costume 2'), (0, 1)),
    'Kitty-N P1': ('kitty_n_setup.c', 'KittyN_Setup', 0x3984,
                   {'KittyN_Event': (0x2ED4, POSE), 'KittyN_InitProps': (0x3608, POSE),
                    'KittyN_Init1518': (0x1518, ())},
                   ('Kitty-N - Costume 1', 'Kitty-N - Costume 2'), (0,)),
    'Kitty-N P2': ('kitty_n_setup.c', 'KittyN_Setup', 0x314C,
                   {'KittyN_P2_Event': (0x269C, POSE), 'KittyN_P2_InitProps': (0x2DD0, POSE),
                    'KittyN_P2_Init1518': (0xCE0, ())},
                   ('Kitty-N - Costume 1', 'Kitty-N - Costume 2'), (1,)),
    'Hiro': ('hiro_setup.c', 'Hiro_Setup', 0x40C0,
             {'Hiro_Event': (0x3654, POSE), 'Hiro_InitProps': (0x3D50, POSE), 'Hiro_Init10B4': (0x10B4, (32,)),
              'Hiro_Init58': (0x58, (32,))},
             ('Hiro - Costume 1', 'Hiro - Costume 2'), (0, 1)),
    'Chichi and Sally': ('chichi_sally_setup.c', 'ChichiSally_Setup', 0x322C,
                         {'ChichiSally_Event': (0x2EA8, POSE), 'ChichiSally_InitProps': (0x2FF4, POSE),
                          'ChichiSally_Init2610': (0x2610, (32,)), 'ChichiSally_Init148': (0x148, ())},
                         ('Chichi and Sally - Costume 1', 'Chichi and Sally - Costume 2'), (0, 1)),
    'McLoad': ('mcload_setup.c', 'McLoad_Setup', 0x2DC8,
               {'McLoad_Event': (0x28FC, POSE), 'McLoad_InitProps': (0x2BDC, POSE), 'McLoad_Init104': (0x104, ()),
                'McLoad_Init2658': (0x2658, (32,))},
               ('McLoad - Costume 1', 'McLoad - Costume 2'), (0, 1)),
}
COMET_MAP = 0x60BD                    # Comet's 13-byte node map, ovl offset (BSS)


def map_crc(base):
    """Stub model: the CRC-32 of Comet's node map at this copy (see the pitfall above)."""
    return lambda uc, regs: zlib.crc32(bytes(uc.mem_read((base + COMET_MAP) & 0x1FFFFFFF, 13)))


MODELS = {'Comet_InitA4': map_crc}    # callee: model factory (base -> model)


def make_state(base, comet):
    def state(rng, pool):
        fx_tag = rng.choice([0x47584D46, 0x47584D46, 0, rng.randrange(1 << 32)])
        fx_mod0 = rng.randrange(1 << 32)
        fx_mod1 = rng.randrange(1 << 32)
        mem = []
        if 'CE_FxModTag' in pool:
            mem.append((pool['CE_FxModTag'], fx_tag, 4))
        if 'CE_FxMod' in pool:
            mem.extend([(pool['CE_FxMod'], fx_mod0, 4), (pool['CE_FxMod'] + 4, fx_mod1, 4)])
        actor = ACTORS + 4 * rng.randrange(0x100)
        nodes = NODES + 4 * rng.randrange(0x400)
        for k in range(0, 0x30, 4):
            mem.append((actor + k, rng.randrange(1 << 32), 4))
        mem.append((actor + 6, rng.choice([0, 0, 1, rng.randrange(256)]), 1))
        mem.append((actor + 0x28, nodes, 4))
        blobs = [(nodes, bytes(rng.randrange(256) for _ in range(32 * 0xB0)))]
        if comet:                     # the copy's own BSS; Setup rewrites all 13 bytes
            blobs.append((base + COMET_MAP, bytes(rng.randrange(256) for _ in range(13))))
        return dict(mem=mem, bytes=blobs, args=[actor], rets={},
                    clobber=[rng.randrange(1 << 32) for _ in range(12)])
    return state


UNITS = []
for char, (src, sym, off, calls, copies, sides) in CHARACTERS.items():
    for copy in copies:
        for side in sides:
            base = BASES[side]
            UNITS.append(dict(name=f'{sym}_{copy.split(" - ")[-1].replace("Costume ", "C")}_P{side + 1}',
                              symbol=sym, entry=base + off, source=SETUP / src, ret=32 if char == 'Comet' else 0,
                              state_with_pool=make_state(base, char == 'Comet'),
                              overlay=f'{copy} - P{side + 1}', ovl_base=base,
                              stubs={n: (base + o, w, *([MODELS[n](base)] if n in MODELS else []))
                                     for n, (o, w) in calls.items()}))
