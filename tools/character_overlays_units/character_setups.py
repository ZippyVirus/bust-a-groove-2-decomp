"""prove_exe units: the character overlays' Setup routines (decomp/character_overlays/setup/*.c), NEW CE 2026-11-27.

One C per character, compiled at each copy's base (P1 801CC510, P2 801D3B64; costume 1 and 2 copies alike). The
overlay's own callees are stubs at base + offset; CE copies run the effect-module stub first, which the C states as
FX_REGISTER() (fx_register.h; the runner passes FX_SIDE / FX_HEADER of the copy it runs).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SETUP = ROOT / 'src/character_overlays_retail/setup'
BASES = (0x801CC510, 0x801D3B64)
FXTAG, FXMOD = 0x80090EA4, 0x80098EE4      # placeholders overwritten from the image's pool symbols at run time

# character: (source, symbol, Setup offset, {callee: (offset, arg widths)}, copies)
CHARACTERS = {
    'Columbo': ('columbo_setup.c', 'Columbo_Setup', 0x1748,
                {'Columbo_Event': (0x11F0, (32, 32)), 'Columbo_InitProps': (0x1574, (32, 32)),
                 'Columbo_InitStage': (0xA4, ())}, ('Columbo - Costume 1',)),
}


def state(rng, pool):
    fx_tag = rng.choice([0x47584D46, 0x47584D46, 0, rng.randrange(1 << 32)])
    fx_mod0 = rng.randrange(1 << 32)
    fx_mod1 = rng.randrange(1 << 32)
    mem = []
    if 'CE_FxModTag' in pool:
        mem.append((pool['CE_FxModTag'], fx_tag, 4))
    if 'CE_FxMod' in pool:
        mem.extend([(pool['CE_FxMod'], fx_mod0, 4), (pool['CE_FxMod'] + 4, fx_mod1, 4)])
    mem += [(0x80150000 + 4 * k, rng.randrange(1 << 32), 4) for k in range(0, 0x800, 7)]
    return dict(mem=mem, args=[0x80150000 + 4 * rng.randrange(0x200)], rets={})


UNITS = []
for char, (src, sym, off, calls, copies) in CHARACTERS.items():
    for copy in copies:
        for side, base in enumerate(BASES):
            UNITS.append(dict(name=f'{sym}_{copy.split(" - ")[-1].replace("Costume ", "C")}_P{side + 1}',
                              symbol=sym, entry=base + off, source=SETUP / src, ret=0, state_with_pool=state,
                              overlay=f'{copy} - P{side + 1}', ovl_base=base,
                              stubs={n: (base + o, w) for n, (o, w) in calls.items()}))
