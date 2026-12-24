"""prove_exe units: Setup of the Heat, Strike, Tsutomu, Shorty and Pander overlays (NEW CE 2026-11-26).

decomp/character_overlays/setup/<name>_setup.c, one C per character compiled at each copy's base (P1 801CC510, P2
801D3B64; costume 1 and 2 copies alike), the pattern of character_setups.py. Overlay callees are stubs at base +
offset; Tsutomu's P1 and P2 copies have different layouts (Setup and callees 0x408 apart), so each side has its own
offsets. Executable callees that reach the GTE (Tsutomu: RotMatrix 8001EEF8, RotMatrixY 80046C8C) are stubs too.

State: the actor (costume flag +6 of any value, the node list pointer +0x28), a node list of 44 random 0xB0-byte
nodes (highest node number used: 0x2B), random bytes over the overlay BSS that Setup writes before it reads, the
effect-module pool words (CE), and for Tsutomu random words at 80052020 (zeros in retail data).
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SETUP = ROOT / 'src/character_overlays_retail/setup'
BASES = (0x801CC510, 0x801D3B64)
COPIES = ('Costume 1', 'Costume 2')
EXE_GTE = {'RotMatrix': (0x8001EEF8, (('mem', 0x2C), 32)),   # the node (transform + matrix word) as it is at the call
           'RotMatrixY': (0x80046C8C, (32, 32))}

# character: (source, symbol, per-side (Setup offset, {callee: (offset, arg widths)}), overlay BSS (offset, length),
#             executable stubs, extra state)
CHARACTERS = {
    'Heat': ('heat_setup.c', 'Heat_Setup',
             [(0x3C80, {'Heat_Event': (0x2FDC, (32, 32)), 'Heat_Ovl38FC': (0x38FC, (32, 32)),
                        'Heat_Ovl00A4': (0xA4, ()), 'Heat_Ovl2778': (0x2778, (32,))})] * 2,
             (0x4E40, 0x14), {}, None),
    'Strike': ('strike_setup.c', 'Strike_Setup',
               [(0x2958, {'Strike_Event': (0x1EA0, (32, 32)), 'Strike_Ovl00B0': (0xB0, (32,))})] * 2,
               (0x3E18, 0x1A), {}, None),
    'Tsutomu': ('tsutomu_setup.c', 'Tsutomu_Setup',
                [(0x32BC, {'Tsutomu_Event': (0x2B44, (32, 32)), 'Tsutomu_Ovl30B4': (0x30B4, (32, 32)),
                           'Tsutomu_Ovl2A28': (0x2A28, (32,)), 'Tsutomu_Ovl04BC': (0x4BC, ())}),
                 (0x2EB4, {'Tsutomu_Event_P2': (0x273C, (32, 32)), 'Tsutomu_Ovl30B4_P2': (0x2CAC, (32, 32)),
                           'Tsutomu_Ovl2A28_P2': (0x2620, (32,)), 'Tsutomu_Ovl04BC_P2': (0xB4, ())})],
                None, EXE_GTE, 'vec'),
    'Shorty': ('shorty_setup.c', 'Shorty_Setup',
               [(0x4584, {'Shorty_Event': (0x28E0, (32, 32)), 'Shorty_Ovl31C0': (0x31C0, (32, 32)),
                          'Shorty_Ovl3444': (0x3444, (32, 32)), 'Shorty_Ovl0224': (0x224, ()),
                          'Shorty_Ovl2168': (0x2168, (32,))})] * 2,
               (0x5388, 0x18), {}, None),
    'Pander': ('pander_setup.c', 'Pander_Setup',
               [(0x3604, {'Pander_Event': (0x3244, (32, 32)), 'Pander_Ovl33F0': (0x33F0, (32, 32)),
                          'Pander_Ovl00A4': (0xA4, (32,)), 'Pander_Ovl2F90': (0x2F90, ()),
                          'Pander_Ovl1E90': (0x1E90, (32,))})] * 2,
               None, {}, None),
}

ACTORS, NODES, NODE_COUNT = 0x80150000, 0x80158000, 44
# Until 2026-11-27 prove_exe masked its stack range 801D0000..801F0400 out of the RAM compare, which covered the
# overlay BSS of the P1 copies and the whole P2 window: a Setup that wrote a wrong node number into ovl BSS still
# passed (found by this file's mutation check). prove_exe now keeps the stack below the windows; the witness stays so
# these units do not depend on where the stack is: every stub also copies the copy's window (base .. base + 0x7654)
# into compared free RAM. Each Setup here makes all its overlay writes before its first call and ends in a call, so
# the copy taken at the last call is the window's final state.
WITNESS, WINDOW = 0x80160000, 0x7654


def witness(base):
    def model(uc, regs):
        uc.mem_write(WITNESS & 0x1FFFFFFF, bytes(uc.mem_read(base & 0x1FFFFFFF, WINDOW)))
        return 0                                  # no Setup here reads a callee's v0
    return model


def make_state(base, bss, extra):
    def state(rng, pool):
        fx_tag = rng.choice([0x47584D46, 0x47584D46, 0, rng.randrange(1 << 32)])
        fx_mod0 = rng.randrange(1 << 32)
        fx_mod1 = rng.randrange(1 << 32)
        mem = []
        if 'CE_FxModTag' in pool:
            mem.append((pool['CE_FxModTag'], fx_tag, 4))
        if 'CE_FxMod' in pool:
            mem.extend([(pool['CE_FxMod'], fx_mod0, 4), (pool['CE_FxMod'] + 4, fx_mod1, 4)])
        actor = ACTORS + 4 * rng.randrange(0x400)
        nodes = NODES + 4 * rng.randrange(0x400)
        head = bytearray(rng.randrange(256) for _ in range(0x40))
        head[6] = rng.choice([0, 0, 1, 2, 0x80, 0xFF, rng.randrange(256)])
        head[0x28:0x2C] = nodes.to_bytes(4, 'little')
        blobs = [(actor, bytes(head)), (nodes, bytes(rng.randrange(256) for _ in range(NODE_COUNT * 0xB0)))]
        if bss:
            blobs.append((base + bss[0], bytes(rng.randrange(256) for _ in range(bss[1]))))
        if extra == 'vec':                       # 80052020: retail zeros, or anything
            blobs.append((0x80052020, bytes(16) if rng.random() < 0.3 else bytes(rng.randrange(256) for _ in range(16))))
        return dict(mem=mem, bytes=blobs, args=[actor], rets={},
                    clobber=[rng.randrange(1 << 32) for _ in range(12)])
    return state


UNITS = []
for char, (src, sym, sides, bss, exe_stubs, extra) in CHARACTERS.items():
    for copy in COPIES:
        for side, base in enumerate(BASES):
            off, calls = sides[side]
            stubs = {n: (base + o, w) for n, (o, w) in calls.items()}
            stubs.update(exe_stubs)
            stubs = {n: (a, w, witness(base)) for n, (a, w) in stubs.items()}
            UNITS.append(dict(name=f'{sym}_{copy.replace("Costume ", "C")}_P{side + 1}', symbol=sym,
                              entry=base + off, source=SETUP / src, ret=0, state_with_pool=make_state(base, bss, extra),
                              overlay=f'{char} - {copy} - P{side + 1}', ovl_base=base, stubs=stubs))
