"""prove_exe units: character-overlay routines the FINAL LINK rewrites, group 1 (Tsutomu, Robo-Z Gold, Capoeira,
Columbo). NEW CE 2026-11-27; notes/ce_census_20261126/HANDOFF.md (Final link).

    python tools/prove_exe.py --units FL_Tsutomu_GetActors_C1_P1,... --states 1000 --modes retail,ce,final

decomp/character_overlays/final_link/<character>_<offset>.c: one C per routine, compiled at each copy's base (P1
801CC510, P2 801D3B64; costume 1 and 2 copies alike; Capoeira's costume 2 copies are replaced by the BAG1 port in CE,
so only costume 1 is proven). Tsutomu's P2 copy is a smaller build (code 0x408 lower, data 0x1CD8 lower relative to
the base): its routines have their own offsets and the C selects the P2 addresses by OVL_BASE.

What the final link changed (tools/relayout.py apply; the C states it as `#if BAG2CE_LINKED`):
  - native_tables index edit: CharTexSlots (800548CC, [2][19] pointers) moved to 8005E4C0 with 32 rows per side; the
    side * 76 multiply chains became side << 7 (CHAR_ROWS). The row index in these routines is the character's own
    constant id (Tsutomu 3, Capoeira 10, Robo-Z Gold 11, Columbo 12), so the side axis carries the difference: every
    state draws side 0 or 1 and writes the slot pointer of both sides (translated to the new home in final mode).
  - victim_framing.patch_readers (Tsutomu): Tsutomu_GetActors stores g_FramingH = Tsutomu_Framing[id < 18 ? id :
    BaseCharacter[id]] and the attack start / reframe read it. The final fixture binds g_FramingH from the selected
    overlay body, gives the victim CE ids 19..26 (half the states), and gives BaseCharacter rows 25/26 a template id
    0..17. For the reframe it seeds g_FramingH with the value GetActors would have stored for the state's victim.
Stubs: MoveImage 800482F4 (the RECT as 8 bytes), LoadImage 80048234 (RECT + the 32-byte CLUT), Sprite3D_DrawFT4
8002DDE4 (the position as 6 bytes), rand 8004B5DC, the Game Flow callees 800976AC / 800976D4 / 800976DC (the last
two are 8 bytes apart, so the 12-byte stub of 800976D4 runs into 800976DC's: a call of D4 also records DC, the same
on both sides), the stage overlay's 801E3C1C, Tsutomu_Ovl2A28 (overlay callee). Tsutomu_GetActors runs for real
inside the attack start (both sides call the copy's own routine; in final mode that is the compacted one).
Excluded (documented): the attack start with frames / 4 == 0 (retail executes `break 7`, a divide-by-zero trap; an
attack always lasts more than 4 frames).
"""
import struct
from pathlib import Path

framing_scratch = None

ROOT = Path(__file__).resolve().parents[2]
FL = ROOT / 'src/character_overlays_retail/routines'
P1, P2 = 0x801CC510, 0x801D3B64
TEXSLOTS = 0x800548CC                   # CharTexSlots[2][19]
DANCERS = 0x80060E30                    # g_DancerObjects[2][2]
MATCH_SIDE = 0x8005FC18                 # g_MatchSide[2][0x32]
STAGE_OBJ_PTR = 0x8008A2C8              # g_StageObject
STAGE11_SIDE = 0x801EA08C               # g_Stage11Side (stage overlay)
GAME_TYPE = 0x8005E6A4
FRAME_STEP, ORDER_TABLE, MATCH_TIMER = 0x8006EE8C, 0x8006EE88, 0x8006EE78
BASE_CHARACTER_FINAL = 0x8005F030       # relinked BaseCharacter (27 rows; tools/native_tables.py)
FRAMING = (380, 420, 380, 300, 380, 380, 400, 380, 400, 420, 380, 380, 300, 300, 300, 400, 460, 480)

CHR, OUT = 0x80150000, 0x80150800       # Tsutomu's actor, GetActors' out
ACTORS = [0x80151000 + 0x1000 * k for k in range(4)]   # g_DancerObjects[0][0], [0][1], [1][0], [1][1]
NODES = 0x80158000
SLOTS = (0x8015C000, 0x8015C200)        # texture slot records for side 0 / 1
STAGE = 0x8015C800
OT = 0x8015D000

MOVE_IMAGE = ('MoveImage', (0x800482F4, (('mem', 8), 32, 32)))
LOAD_IMAGE = ('LoadImage', (0x80048234, (('mem', 8), ('mem', 32))))
RAND = ('rand', (0x8004B5DC, ()))
GF = {'Dancer_StartVibration': (0x800976AC, (32,)), 'GameFlow_Empty76D4': (0x800976D4, (32,)),
      'GameFlow_Empty76DC': (0x800976DC, (32,))}
SPRITE = ('Sprite3D_DrawFT4', (0x8002DDE4, (32, 32, 32, ('mem', 6)) + (32,) * 9))


_BC = {}


def _final_exe_bc(image_dir):
    key = Path(image_dir)
    if key not in _BC:
        exe = (key / 'files/SLUS_011.59').read_bytes()[0x800:]
        o = BASE_CHARACTER_FINAL - 0x80010000
        _BC[key] = list(exe[o:o + 27])
    return _BC[key]


def rbytes(rng, n):
    return bytearray(rng.getrandbits(8 * n).to_bytes(n, 'little'))


def clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


def actor(rng, side, ident=None):
    a = rbytes(rng, 0x820)
    a[0] = rng.choice([1, 1, 1, 0, 2])
    a[4] = rng.choice(range(18)) if ident is None else ident
    a[5] = side
    a[6] = rng.choice([0, 0, 1, rng.randrange(256)])
    a[7] = rng.choice([0, 0, 0, 1, rng.randrange(256)])
    struct.pack_into('<i', a, 0x810, rng.randrange(-0x2000, 0x2000))
    struct.pack_into('<i', a, 0x818, rng.randrange(-0x2000, 0x2000))
    a[0x28:0x2C] = NODES.to_bytes(4, 'little')
    return a


def tex_slots(rng, mem, own):
    """Both sides' slot pointer for the character's own id (old address; final mode maps it to the new home) and a
    random record for each."""
    blobs = []
    for s in range(2):
        mem.append((TEXSLOTS + 4 * (19 * s + own), SLOTS[s], 4))
        blobs.append((SLOTS[s], bytes(rbytes(rng, 0x100))))
    return blobs


# ---- Tsutomu -------------------------------------------------------------------------------------------------------
# per side: routine offsets and the copy's data (P2 data = P1 + 0x597C absolute)
TS = {P1: dict(get=0x41C, start=0x564, reframe=0xA34, event=0x2B44, ovl2a28=0x2A28, data=0x801D2274,
               framing=0x801D14BC),
      P2: dict(get=0x14, start=0x15C, reframe=0x62C, event=0x273C, ovl2a28=0x2620, data=0x801D7BF0,
               framing=0x801D6E38)}
TS_DATA_LEN = 0x3EC                     # 801D2274..801D2660 (P1): face/hand bytes, camera flags, actors, records


def ts_victim_id(rng):
    return rng.choice([rng.randrange(18)] * 6 + [3, 12, 16, 17, rng.randrange(18, 27)])


def tsutomu_state(base, kind):
    t = TS[base]

    def state(rng):
        mem, blobs = [], []
        side = rng.choice([0, 1])
        chr_ = actor(rng, side, 3)
        blobs.append((CHR, bytes(chr_)))
        objs = [actor(rng, k >> 1, ts_victim_id(rng)) for k in range(4)]
        for k in range(4):
            blobs.append((ACTORS[k], bytes(objs[k])))
        ptrs = [ACTORS[0], rng.choice([0, ACTORS[1], ACTORS[1]]), ACTORS[2], rng.choice([0, ACTORS[3], ACTORS[3]])]
        for k in range(4):
            mem.append((DANCERS + 4 * k, ptrs[k], 4))
        data = rbytes(rng, TS_DATA_LEN)
        victim_k = 2 if side == 0 else 0           # the other side's dancer
        if kind == 'reframe':                      # g_TsutomuActors as the attack start left it
            struct.pack_into('<IIII', data, 0x10, CHR, 0, ptrs[victim_k], ptrs[victim_k + 1])
        blobs.append((t['data'], bytes(data)))
        framing_init = bytes(rbytes(rng, 2))
        stage = rbytes(rng, 0x10)
        stage[0] = rng.choice([11, 11, 0, 3, rng.randrange(256)])
        stage[3] = rng.choice([11, 11, 0, rng.randrange(256)])
        struct.pack_into('<h', stage, 4, rng.choice([0x100, rng.randrange(0x80, 0x200), rng.randrange(-0x8000, 0x8000)]))
        struct.pack_into('<h', stage, 6, rng.choice([0x100, 0, rng.randrange(-0x8000, 0x8000)]))
        blobs.append((STAGE, bytes(stage)))
        mem.append((STAGE_OBJ_PTR, STAGE, 4))
        mem.append((MATCH_SIDE, rng.getrandbits(8 * 0x64), 0x64))
        mem.append((STAGE11_SIDE, rng.choice([0, 1, 0xFF, rng.randrange(256)]), 1))
        st = dict(mem=mem, bytes=blobs, clobber=clobber(rng), rets={},
                  _victim=(ACTORS[victim_k], objs[victim_k][4]), _framing_init=framing_init)
        if kind == 'get':
            st['args'] = [CHR, OUT]
            blobs.append((OUT, bytes(rbytes(rng, 16))))
        elif kind == 'start':
            frames = rng.choice([rng.randrange(4, 0x200), rng.randrange(4, 0x40000)])
            if (frames >> 2) & 0xFFFF == 0:
                frames |= 4
            st['args'] = [CHR, frames]
        else:
            st['args'] = [CHR]
        return st
    return state


def tsutomu_final(framing_h, kind):
    """CE ids 19..26 for the victim; BaseCharacter rows 25/26 (written by roster records at run time); the framing
    scratch initializer and the reframe's g_FramingH as GetActors stores it."""
    def extra(rng, st, image_dir):
        bc = list(_final_exe_bc(image_dir))
        st = dict(st, mem=list(st['mem']), bytes=list(st['bytes']))
        for r in (25, 26):
            bc[r] = rng.randrange(18)
            st['bytes'].append((BASE_CHARACTER_FINAL + r, bytes([bc[r]])))
        victim, ident = st['_victim']
        if rng.random() < 0.5:
            ident = rng.choice(range(19, 27))
            st['bytes'].append((victim + 4, bytes([ident])))
        if kind == 'reframe':
            row = ident if ident < 18 else bc[ident]
            st['bytes'].append((framing_h, struct.pack('<h', FRAMING[row])))
        else:
            st['bytes'].append((framing_h, st['_framing_init']))
        return st
    return extra


def tsutomu_final_overlay(kind):
    """Resolve g_FramingH / g_FramingH_P2 from the selected overlay body for both linking and the final fixture."""
    def bind(ovl_base, body):
        h = framing_scratch(ovl_base, body)
        sym = 'g_FramingH' if ovl_base == P1 else 'g_FramingH_P2'
        return {sym: h}, tsutomu_final(h, kind)
    return bind


# ---- Tsutomu_Event / Columbo_Event ---------------------------------------------------------------------------------
TS_CODES = [0, 1, 2, 3, 4, 5, 6, 0x40, 0x80, 0x65, 0x66, 0x67, 0xC9, 0xCA, 0x385, 0x386, 0x387, 0x514, 0x515, 0x516, 0x517,
            0x51E, 0x51F]
CO_CODES = [0, 1, 0x64, 0x65, 0x66, 0x67, 0x68, 0x385, 0x386, 0x387]


def event_state(own, codes, face_addr, face_len, face_values, rets=None):
    def state(rng):
        mem, blobs = [], []
        side = rng.choice([0, 1])
        chr_ = actor(rng, side, own)
        blobs.append((CHR, bytes(chr_)))
        blobs.append((NODES, bytes(rbytes(rng, 28 * 0xB0))))
        blobs += tex_slots(rng, mem, own)
        mem.append((GAME_TYPE, rng.choice([0, 1, 2, 3, 4, 5, rng.randrange(0x10000)]), 2))
        blobs.append((face_addr, bytes(rng.choice(face_values) for _ in range(face_len))))
        code = rng.choice(codes * 3 + [rng.randrange(0x600), rng.randrange(1 << 32)])
        st = dict(mem=mem, bytes=blobs, args=[CHR, code], clobber=clobber(rng),
                  rets={'rand': [rng.choice([rng.randrange(1 << 31), rng.randrange(1 << 32), 0, 7, 8, 0x7FFF])]})
        return st
    return state


# ---- Robo-Z Gold ---------------------------------------------------------------------------------------------------
def sparks_state(base):
    def state(rng):
        mem, blobs = [], []
        side = rng.choice([0, 1])
        blobs.append((CHR, bytes(actor(rng, side, 11))))
        blobs += tex_slots(rng, mem, 11)
        sp = rbytes(rng, 32 * 0x18)
        for k in range(32):
            o = k * 0x18
            sp[o + 0x16] = rng.choice([1, 1, 1, 0, 2, rng.randrange(256)])
            sp[o + 0x17] = rng.choice([0, 0, 1, rng.randrange(256)])
            struct.pack_into('<h', sp, o + 0x10, rng.choice([rng.randrange(-8, 40), rng.randrange(0, 0x100),
                                                              rng.randrange(-0x8000, 0x8000)]))
            struct.pack_into('<h', sp, o + 0x12, rng.choice([0, 1, 2, 3, rng.randrange(-0x8000, 0x8000)]))
        blobs.append((base + 0x7350, bytes(sp)))
        mem.append((FRAME_STEP, rng.choice([0, 1, 2, 3, 4, rng.randrange(1 << 32)]), 4))
        mem.append((ORDER_TABLE, OT + 4 * rng.randrange(0x100), 4))
        return dict(mem=mem, bytes=blobs, args=[CHR], clobber=clobber(rng), rets={})
    return state


# ---- Capoeira ------------------------------------------------------------------------------------------------------
def capo_state(kind):
    def state(rng, base):
        mem, blobs = [], []
        side = rng.choice([0, 1])
        blobs.append((CHR, bytes(actor(rng, side, 10))))
        blobs += tex_slots(rng, mem, 10)
        data = rbytes(rng, 0x30)                   # ovl+0x3E78..0x3EA8
        data[1] = rng.choice([0, 1, 1, rng.randrange(256)])                        # g_CapoCycleOn (+0x3E79)
        data[0x2C] = rng.choice([0x10, 0x1F, rng.randrange(256)])                   # g_CapoColour[0] (+0x3EA4)
        blobs.append((base + 0x3E78, bytes(data)))
        mem.append((MATCH_TIMER, rng.randrange(1 << 32), 4))
        args = [CHR] if kind == 'cycle' else [CHR, rng.choice([2000, 2001, 2000, 2001, 2001 | 0x10000,
                                                                (2000 - 0x10000) & 0xFFFFFFFF, rng.randrange(1 << 32)])]
        return dict(mem=mem, bytes=blobs, args=args, clobber=clobber(rng), rets={})
    return state


UNITS = []


def add(name, symbol, source, char, copies, offsets, state, stubs=None, final_overlay=None):
    for copy in copies:
        for base in (P1, P2):
            off = offsets[base]
            u = dict(name=f'FL_{name}_{copy.replace("Costume ", "C")}_P{1 if base == P1 else 2}', symbol=symbol,
                     entry=base + off, source=FL / source, ret=0, state=state(base),
                     overlay=f'{char} - {copy} - P{1 if base == P1 else 2}', ovl_base=base,
                     stubs=stubs(base) if stubs else {})
            if final_overlay:
                u['final_overlay'] = final_overlay
            UNITS.append(u)


BOTH = ('Costume 1', 'Costume 2')
add('Tsutomu_GetActors', 'Tsutomu_GetActors', 'tsutomu_041C.c', 'Tsutomu', BOTH, {b: TS[b]['get'] for b in TS},
    lambda b: tsutomu_state(b, 'get'), final_overlay=tsutomu_final_overlay('get'))
add('Tsutomu_AttackStart', 'Tsutomu_AttackCamera_Start', 'tsutomu_0564.c', 'Tsutomu', BOTH,
    {b: TS[b]['start'] for b in TS}, lambda b: tsutomu_state(b, 'start'),
    stubs=lambda b: {'Stage_Event': (0x801E3C1C, (32,))},
    final_overlay=tsutomu_final_overlay('start'))
add('Tsutomu_AttackReframe', 'Tsutomu_AttackCamera_Reframe', 'tsutomu_0A34.c', 'Tsutomu', BOTH,
    {b: TS[b]['reframe'] for b in TS}, lambda b: tsutomu_state(b, 'reframe'),
    final_overlay=tsutomu_final_overlay('reframe'))
add('Tsutomu_Event', 'Tsutomu_Event', 'tsutomu_2B44.c', 'Tsutomu', BOTH, {b: TS[b]['event'] for b in TS},
    lambda b: event_state(3, TS_CODES, TS[b]['data'], 7, [0, 1, 2, 0xFF, 0xFF]),
    stubs=lambda b: {**dict([MOVE_IMAGE, RAND]), **GF,
                     ('Tsutomu_Ovl2A28' if b == P1 else 'Tsutomu_Ovl2A28_P2'): (b + TS[b]['ovl2a28'], (32,))})
add('RoboZGold_DrawSparks', 'RoboZGold_DrawSparks', 'robo_z_gold_3244.c', 'Robo-Z Gold', BOTH,
    {P1: 0x3244, P2: 0x3244}, sparks_state, stubs=lambda b: dict([SPRITE]))
add('Capoeira_PaletteEvent', 'Capoeira_PaletteEvent', 'capoeira_25D8.c', 'Capoeira', ('Costume 1',),
    {P1: 0x25D8, P2: 0x25D8}, lambda b: (lambda rng: capo_state('event')(rng, b)), stubs=lambda b: dict([LOAD_IMAGE]))
add('Capoeira_PaletteCycle', 'Capoeira_PaletteCycle', 'capoeira_2708.c', 'Capoeira', ('Costume 1',),
    {P1: 0x2708, P2: 0x2708}, lambda b: (lambda rng: capo_state('cycle')(rng, b)), stubs=lambda b: dict([LOAD_IMAGE]))
add('Columbo_Event', 'Columbo_Event', 'columbo_11F0.c', 'Columbo', BOTH, {P1: 0x11F0, P2: 0x11F0},
    lambda b: event_state(12, CO_CODES, b + 0x2448, 1, [0, 1, 2, 0xFF, 3]),
    stubs=lambda b: {**dict([MOVE_IMAGE]), **GF})
