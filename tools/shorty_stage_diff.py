"""Differential tests: BAG2 Shorty's stage overlay (stage kind 5, BUST2.BIN entry 242 item 0) -- the untouched USA
retail bytes against the readable C in src/stage_overlays_retail/shorty/ (NEW 2026-12-09,
notes/shorty_stage_decomp_20261209/HANDOFF.md).

The scene is the retail stage installed and initialised by the retail executable (tools/stage_decomp_harness.py),
run for a few frames; each unit then varies the routine's control state (script step, effect state machines,
timers, Fever cues, game type, frame step, camera) and runs the retail routine and its compiled C from the same RAM
and GTE state. Every RAM byte outside the stack and the code, the scratchpad, the GTE registers, v0, the callee-saved
registers and the ordered hardware calls (Sfx_Play, MoveImage with its RECT, rand) must agree. Each source file is
compiled on its own, so a routine's calls into routines of another file reach the retail bytes: every routine is
compared with retail around it.

    python tools/shorty_stage_diff.py            (BAG2_STAGE_STATES=n states per unit, default 60;
                                                  BAG2_STAGE_SLICE=k/n runs every n-th state from k, for n processes)
"""
import atexit
import os
import random
import shutil
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stage_decomp_harness as H  # noqa: E402

SRC = H.ROOT / 'src/stage_overlays_retail/shorty'
STATES = int(os.environ.get('BAG2_STAGE_STATES', '60'))
SLICE, SLICES = map(int, os.environ.get('BAG2_STAGE_SLICE', '0/1').split('/'))
WORK = Path(tempfile.mkdtemp(prefix='shorty_stage_'))
atexit.register(shutil.rmtree, WORK, True)

# overlay state (src/stage_overlays_retail/shorty/shorty_stage_core.c)
FLAGS = range(0x801E663C, 0x801E6646)
ANIM_DELAY, SKY_ON, TUNNEL = 0x801E6646, 0x801E6648, 0x801E67D8
PLATFORM, LIFT = 0x801E4A94, 0x801E4AB4
STEP, BELL, TLIGHT_TICK, TLIGHT_ALT = 0x801E4365, 0x801E4364, 0x801E4366, 0x801E4368

_SCENE = None
_SNAPS = []


def scene():
    """The retail Shorty scene and snapshots after 1, 3 and 6 frames (two cameras)."""
    global _SCENE
    if _SCENE is None:
        s = H.Scene()
        s.camera()
        for n in range(6):
            s.frame()
            if n in (0, 2, 5):
                _SNAPS.append((bytes(s.ram), {k: (list(v) if isinstance(v, list) else v) for k, v in s.gte.items()}))
        s.camera(pos=(300, -1400, 2500), angles=(0x100, 0x380, 0), dist=0x2000)
        s.frame()
        _SNAPS.append((bytes(s.ram), dict(s.gte)))
        _SCENE = s
    return _SCENE


def w8(ram, a, v):
    ram[a & 0x1FFFFF] = v & 0xFF


def w16(ram, a, v):
    struct.pack_into('<H', ram, a & 0x1FFFFF, v & 0xFFFF)


def w32(ram, a, v):
    struct.pack_into('<I', ram, a & 0x1FFFFF, v & 0xFFFFFFFF)


def pos_at(a):
    """target(): the s16 x, y, z at address a"""
    return lambda rng, ram: (s16(ram, a), s16(ram, a + 2), s16(ram, a + 4))


def common(rng, ram):
    """Variation every unit gets: frame step, game type, the effect flags, the platform's waypoint."""
    w32(ram, H.G_FRAME_STEP, rng.choice([1, 2, 2, 3]))
    struct.pack_into('<h', ram, H.G_GAME_TYPE & 0x1FFFFF, rng.choice([0, 0, 0, 1, 2, 4]))
    for a in FLAGS:
        if a != 0x801E663E:
            w8(ram, a, rng.choice([0, 0, 1, 1, 2]))
    w8(ram, 0x801E663E, rng.choice([0, 1, 1, 2, 3]))
    w8(ram, SKY_ON, rng.choice([0, 1, 1]))
    w8(ram, TUNNEL, rng.choice([0, 0, 1, 2]))
    w16(ram, PLATFORM + 0x10, rng.randrange(18))      # 0..17: ShortyMover_Step wraps at 18 (beyond: stale stack)
    # the TIM upload is a stub, which leaves the sheet rows zero: give u, v, w, h, CLUT, page and rectangles values
    for table, rows in ((0x80055244, 9), (0x80055FCC, 4)):
        for a in range(table, table + rows * 0x30, 0x30):
            for o in (0x0E, 0x0F):
                w8(ram, a + o, rng.randrange(256))
            for o in (*range(0x10, 0x18, 2), *range(0x20, 0x30, 2)):
                w16(ram, a + o, rng.randrange(0x400))


def s16(ram, a):
    return struct.unpack_from('<h', ram, a & 0x1FFFFF)[0]


def look_at(rng, ram, gte, target):
    """Point the camera (g_CameraView and the GTE rotation/translation) at a world point from a random direction and
    distance, the way Camera_BuildView builds it (X row x 1.6), so the effect under test is on screen or near it."""
    import math
    yaw, pitch = rng.uniform(-math.pi, math.pi), rng.uniform(-0.6, 0.6)
    dist = rng.choice([600, 1500, 3000, 6000, 12000])
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    rot = [[cy, 0, -sy], [sp * sy, cp, sp * cy], [cp * sy, -sp, cp * cy]]
    m = [[int(round(rot[i][j] * 4096 * (1.6 if i == 0 else 1))) for j in range(3)] for i in range(3)]
    tx = [int(-sum(m[i][j] * target[j] for j in range(3)) / 4096) + (dist if i == 2 else 0) for i in range(3)]
    struct.pack_into('<9hh3i', ram, H.G_CAMERA_VIEW & 0x1FFFFF, *(m[i][j] for i in range(3) for j in range(3)), 0, *tx)
    g = H.GTEStage()
    H.set_gte(g, gte)
    flat = [m[i][j] & 0xFFFF for i in range(3) for j in range(3)]
    for r in range(4):
        g.ctc2(r, flat[2 * r] | flat[2 * r + 1] << 16)
    g.ctc2(4, flat[8])
    for r in range(3):
        g.ctc2(5 + r, tx[r])
    return H.get_gte(g)


class Unit:
    def __init__(self, name, entry, src, mutate=None, args=None, states=None, ret=0, stubs=None, target=None,
                 draws=False, rets=None, clear_stack=False, s8_arg0=False):
        self.rets = rets or {}
        self.clear_stack = clear_stack      # zero the stack first: the routine reads stack it never wrote
        # first parameter is an s8: retail narrows it itself, the modern compiler expects its caller to have done so
        self.s8_arg0 = s8_arg0
        self.name, self.entry, self.src, self.ret = name, entry, src, ret
        self.stubs = {**H.FRAME_STUBS, **(stubs or {})}
        self.target, self.draws = target, draws    # target(ram) -> a world point to aim the camera at
        self.mutate = mutate or (lambda rng, ram: None)
        self.args = args or (lambda rng, ram: ())
        self.states = states or STATES


_BUILT = {}


def build(src, stubs=None):
    stubs = stubs or H.FRAME_STUBS
    key = (src, tuple(sorted(stubs)))
    if key not in _BUILT:
        blob, syms = H.compile_c(SRC / src, WORK / Path(src).stem)
        s = scene()
        img = bytearray(s.ram)
        img[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
        ref = H.Machine(s.ram, s.code_ranges, stubs)
        cm = H.Machine(img, s.code_ranges + [(H.BLOB, H.BLOB + len(blob))], stubs)
        _BUILT[key] = (blob, syms, ref, cm, H.mask_for(len(blob)))
    return _BUILT[key]


def run_unit(u, seed=20261209):
    blob, syms, ref, cm, mask = build(u.src, u.stubs)
    assert u.name in syms, f'{u.name} not defined in {u.src}'
    rng = random.Random(seed ^ u.entry)
    drew = 0
    for i in range(u.states):
        snap, gte = _SNAPS[i % len(_SNAPS)]
        ram = bytearray(snap)
        common(rng, ram)
        u.mutate(rng, ram)
        if u.target and rng.random() < 0.8:
            p = u.target(rng, ram)
            gte = look_at(rng, ram, gte, [c + rng.randrange(-300, 300) for c in p])
        args = u.args(rng, ram)
        rseed = rng.randrange(1 << 30)
        if i % SLICES != SLICE:             # another process runs it; every random draw is made above
            continue
        if u.clear_stack:
            lo = H.STACK[0] & 0x1FFFFF
            ram[lo:lo + (H.STACK[1] - H.STACK[0])] = bytes(H.STACK[1] - H.STACK[0])
        x = ref.run(bytes(ram), u.entry, args, gte=gte, rets={'rand': H.RandSeq(rseed), **u.rets})
        cram = bytearray(ram)
        cram[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
        cargs = ((args[0] + 0x80 & 0xFF) - 0x80, *args[1:]) if u.s8_arg0 else args
        y = cm.run(bytes(cram), syms[u.name], cargs, gte=gte, rets={'rand': H.RandSeq(rseed), **u.rets})
        problem = H.compare(x, y, mask, u.ret)
        if problem:
            return f'{u.name} {u.entry:08X} state {i}: {problem}'
        drew += H.u32(x['ram'], H.G_PRIM_NEXT) != H.u32(ram, H.G_PRIM_NEXT)
    COVERAGE[u.name] = (drew, u.states)
    if u.draws and not drew:
        return f'{u.name} {u.entry:08X}: no state drew a primitive (coverage hole)'
    return None


COVERAGE = {}


# ---- core: callbacks, set-up, script, camera (shorty_stage_core.c) ---------------------------------------------
def m_dispatch(rng, ram):
    w16(ram, ANIM_DELAY, rng.choice([0, 1, 2, 3, 100, 0x28A]))
    w8(ram, BELL, rng.choice([0, 1]))
    w16(ram, TLIGHT_TICK, rng.choice([0, 4, 5, 6, 0x7F, 0x80, 0xFF, 0x7FFF, 0xFFFF]))
    w8(ram, TLIGHT_ALT, rng.choice([0, 1]))
    w8(ram, 0x8005FC82, rng.choice([0, 1, 1, 2]))
    w8(ram, 0x8005FC03, rng.choice([0, 1, 2, 0xFF]))
    cam(rng, ram)
    vis = H.u32(ram, H.u32(ram, H.G_STAGE_OBJECT) + 0x0C)
    w8(ram, vis + 2, rng.choice([0, 1]))


def cam(rng, ram):
    w8(ram, 0x8005FC90, rng.choice([0, 1]))
    w8(ram, 0x8005FB70, rng.choice([0, 1, 2, 0x82]))
    w8(ram, 0x8005FBBF, rng.choice([0, 1, 2, 0x80]))
    w8(ram, 0x8005FC91, rng.choice([0, 0, 1]))
    w8(ram, 0x8005FB64, rng.choice([0, 1, 1, 2]))
    w8(ram, 0x8005FB46, rng.choice([0, 1, 2, 3, 0xFF]))
    w16(ram, 0x8005FBE6, rng.choice([0, 1, 2]))
    for a in (0x8005FBA8, 0x8005FBA1, 0x8005FB6E, 0x8005FC14, 0x8005FC93, 0x8005FCA0, 0x8005FBC4):
        w8(ram, a, rng.randrange(1, 256))       # targets of the cue's writes: a store to a wrong address must show
    for k in range(3):
        w16(ram, LIFT + 2 * k, rng.randrange(-3000, 3000))


CORE = 'shorty_stage_core.c'
UNITS = [
    Unit('ShortyStage_UpdateCallback', 0x801E2DAC, CORE, args=lambda rng, ram: (H.u32(ram, H.G_STAGE_OBJECT),)),
    # Light_Update reads stack words it has not written on some paths (its own unit: test_stage_handler_decomp.py),
    # so here it is a recorded call: the wrapper's job is the order dispatcher, then lights
    Unit('ShortyStage_PreDrawCallback', 0x801E2DCC, CORE, m_dispatch, states=max(10, STATES // 3),
         stubs={0x80022D48: 'Light_Update'}),
    Unit('ShortyStage_PostDrawCallback', 0x801E2DF4, CORE),
    Unit('ShortyStage_InitCallback', 0x801E2E14, CORE, args=lambda rng, ram: (H.u32(ram, H.G_ARENA_END),),
         states=max(5, STATES // 6), ret=32),
    Unit('ShortyStage_PostDrawBody', 0x801DB8EC, CORE),
    Unit('ShortyStage_Setup', 0x801DB234, CORE, args=lambda rng, ram: (H.u32(ram, H.G_STAGE_OBJECT),),
         states=max(5, STATES // 6)),
    Unit('ShortyStage_Update', 0x801DB388, CORE, args=lambda rng, ram: (H.u32(ram, H.G_STAGE_OBJECT),)),
    Unit('ShortyStage_StepDispatcher', 0x801DB430, CORE, m_dispatch, states=max(10, STATES // 2),
         target=pos_at(PLATFORM), draws=True),
    Unit('ShortyStage_SetupNodes', 0x801DB8F4, CORE),
    Unit('ShortyStage_SetNodeFlags', 0x801E0A7C, CORE, args=lambda rng, ram: (rng.choice([0, 1, 2, 0x100, 0x101]),),
         s8_arg0=True),
    Unit('ShortyStage_SetLightPreset', 0x801E0F74, CORE,
         args=lambda rng, ram: (rng.choice([0, 1, 2, 3, 0x102]), rng.choice([1, 5, 6, 30])), s8_arg0=True),
    Unit('ShortyStage_ScrollTextures', 0x801E0D70, CORE,
         lambda rng, ram: (w16(ram, 0x801E4380, rng.randrange(8)), w16(ram, 0x801E437E, rng.randrange(-2, 16)),
                           w8(ram, 0x801E4382, rng.choice([0, 1]))),
         args=lambda rng, ram: (rng.choice([0, 1, 0x100]),), s8_arg0=True),
    Unit('Shorty_StageEventCamera', 0x801E24C4, CORE, cam),
    Unit('Shorty_RigInverse', 0x801E26F4, CORE, args=lambda rng, ram: (0x801D0000,)),
    Unit('Shorty_ToRigSpace', 0x801E2770, CORE,
         lambda rng, ram: [w32(ram, 0x801D0020 + 4 * k, rng.randrange(-40000, 40000)) for k in range(3)],
         args=lambda rng, ram: (H.u32(ram, H.G_STAGE_OBJECT) + 0x34, 0x801D0020, 0x801D0040)),
]


# ---- effects (shorty_stage_fx.c) -------------------------------------------------------------------------------
CURTAIN, RIBBON, CHAIN, BALLOON = 0x801E54D4, 0x801E55A4, 0x801E5814, 0x801E59C4
FLOCK, GATE, DOOR = 0x801E4394, 0x801E5BD4, 0x801E5BF4
FREE = 0x801D0000                       # scratch arguments (between the compiled code and the overlay)


def m_strip(rng, ram, base):
    """A strip's control fields and points varied."""
    w16(ram, base + 0xC6, rng.choice([0, 1, 1, 2, 3]))
    w16(ram, base + 0xC8, rng.choice([0, 1, 2, 3, 50, 0xFFFF]))
    w16(ram, base + 0xB8, rng.randrange(0x10000))
    w16(ram, base + 0xCA, rng.choice([0, 1, 2, 0x3F, 0x40, 0x41, rng.randrange(0x10000)]))
    if rng.random() < 0.5:
        w16(ram, base + 0xA, rng.choice([0x940, 0x945, 0x956, 0x957, 0x960, rng.randrange(-3000, 3000)]))
    if rng.random() < 0.4:
        for k in range(18 * 4):
            if k % 4 != 3:
                w16(ram, base + 0x10 + 2 * k, rng.randrange(-2000, 2000))


def m_curtain(rng, ram):
    m_strip(rng, ram, CURTAIN)


def m_ribbons(rng, ram):
    for i in range(3):
        m_strip(rng, ram, RIBBON + 0xCC * i)
        w16(ram, 0x801E4194 + 2 * i, rng.randrange(0x10000))
        if rng.random() < 0.5:
            for k in range(4):                          # chain positions
                for j in range(6):
                    w16(ram, CHAIN + 0x90 * i + 0x24 * k + 2 * j + (2 if j > 2 else 0), rng.randrange(-4000, 4000))
    w16(ram, PLATFORM, rng.randrange(-3000, 3000))


def m_balloon(rng, ram):
    for k in range(3):
        w16(ram, BALLOON + 8 + 2 * k, rng.randrange(-3000, 3000))
    w16(ram, BALLOON + 0xB8, rng.randrange(0x10000))


def m_flock(rng, ram):
    w8(ram, 0x801E663E, rng.choice([0, 1, 1, 1, 2, 3, 0x80]))
    for i in range(32):
        f = FLOCK + 0x38 * i
        w16(ram, f + 0x36, rng.choice([0, 1, 1, 2]))
        w16(ram, f + 0x34, rng.choice([0, 1, 2, 3, 8, 0xFFFF]))
        w16(ram, f + 0x0E, rng.choice([1, 2, 5, 100, rng.randrange(-200, 3000)]))
        w16(ram, f + 0x16, rng.randrange(-300, 300))
    w16(ram, 0x801E41B4, rng.randrange(0x10000))
    w16(ram, 0x801E41BC, rng.randrange(0x10000))


def m_gate(rng, ram):
    w16(ram, GATE + 6, rng.choice([0, 1, 1, 2]))
    w16(ram, GATE + 8, rng.choice([0, 1, 2, 3, 0x60]))
    w16(ram, GATE + 0xA, rng.choice([0, 1]))
    w16(ram, GATE + 4, rng.choice([0xC00, 0x1BF0, 0x1BFF, 0x1C00, 0x1C10, 0xBF0, rng.randrange(0x10000)]))


def m_doors(rng, ram):
    w16(ram, DOOR + 6, rng.choice([0, 1, 2, 3, 4]))
    w16(ram, DOOR + 2, rng.choice([0, 0x3F0, 0x3FF, 0x400, 0x7F0, 0x7FF, 0x800, rng.randrange(0x10000)]))
    w16(ram, DOOR + 4, rng.choice([0, 1, 2, 3, 500]))


def m_beacons(rng, ram):
    w16(ram, 0x801E436A, rng.randrange(0x10000))
    w16(ram, 0x801E436C, rng.randrange(0x10000))


def a_chain_link(rng, ram):
    for k in range(4):
        w16(ram, FREE + 0x400 + 2 * k, rng.randrange(0x10000))
    return (FREE, FREE + 0x400, rng.choice([1, 2, 4, 8]))


def a_chain_follow(rng, ram):
    m_ribbons(rng, ram)
    for k in range(3):
        w16(ram, FREE + 2 * k, rng.randrange(-4000, 4000))
    return (FREE, CHAIN + 0x90 * rng.randrange(3))


def a_flock_move(rng, ram):
    m_flock(rng, ram)
    for k in range(3):
        w16(ram, 0x801E4374 + 2 * k, rng.randrange(-8000, 8000))
    return (rng.choice([0, 5, 30, 31, 31]), 0x801E4374)


FX = 'shorty_stage_fx.c'
UNITS += [
    Unit('ShortyFx_InitCurtain', 0x801DBB84, FX),
    Unit('ShortyFx_Curtain', 0x801DBCC8, FX, m_curtain, target=pos_at(CURTAIN + 8), draws=True),
    Unit('ShortyFx_InitRibbons', 0x801DBE84, FX),
    Unit('ShortyFx_Ribbons', 0x801DC034, FX, m_ribbons, ret=32, target=pos_at(PLATFORM), draws=True),
    Unit('ShortyFx_InitBalloon', 0x801DC31C, FX),
    Unit('ShortyFx_Balloon', 0x801DC3AC, FX, m_balloon, target=pos_at(BALLOON + 8), draws=True),
    Unit('ShortyFx_InitBeacons', 0x801DC638, FX),
    Unit('ShortyFx_Beacons', 0x801DC704, FX, m_beacons, ret=32, target=pos_at(0x801E5A94), draws=True),
    Unit('ShortyFx_Flock', 0x801DC90C, FX, m_flock,
         target=lambda rng, ram: pos_at(FLOCK + 0x38 * rng.randrange(32) + 0x0C)(rng, ram), draws=True),
    Unit('ShortyFx_Fans', 0x801DCB28, FX, lambda rng, ram: w16(ram, 0x801E41BC, rng.randrange(0x10000))),
    Unit('ShortyFx_ResetFlock', 0x801DCC10, FX, args=lambda rng, ram: (rng.randrange(32),)),
    Unit('ShortyFx_FlockMove', 0x801DCD40, FX, args=a_flock_move),
    Unit('ShortyFx_InitGateSwing', 0x801DCE78, FX),
    Unit('ShortyFx_GateSwing', 0x801DCEA8, FX, m_gate),
    Unit('ShortyFx_InitDoors', 0x801DD400, FX),
    Unit('ShortyFx_Doors', 0x801DD41C, FX, m_doors),
    Unit('ShortyStrip_DrawRigged', 0x801E02E8, FX,
         lambda rng, ram: (m_curtain(rng, ram), w16(ram, CURTAIN + 0xC0, rng.choice([1, 2, 8, 8, 9])),
                           w16(ram, CURTAIN + 0xBE, rng.choice([0x12, 0x20, 0xFF]))),
         args=lambda rng, ram: (CURTAIN,), target=pos_at(CURTAIN + 8), draws=True),
    Unit('ShortyStrip_DrawWorld', 0x801E0718, FX,
         lambda rng, ram: (m_ribbons(rng, ram), w16(ram, RIBBON + 0xC0, rng.choice([1, 3, 3, 8]))),
         args=lambda rng, ram: (RIBBON + 0xCC * rng.randrange(3),), target=pos_at(RIBBON + 0x18), draws=True),
    Unit('ShortyChain_Link', 0x801E0C50, FX, args=a_chain_link),
    Unit('ShortyChain_Follow', 0x801E0CD8, FX, args=a_chain_follow),
]


# ---- platform, lift, fireflies, signs, VRAM scrolls (shorty_stage_movers.c) --------------------------------------
FIREFLY, SIGNS = 0x801E6204, 0x801E4DA4
TIMROW = 0x80055274


def loc20(ram, i):
    """locator node 20's vertex i (model units)"""
    so = H.u32(ram, H.G_STAGE_OBJECT)
    mesh = H.u32(ram, H.u32(ram, so + 0x20) + 20 * 0xB0 + 0x8C)
    v = H.u32(ram, mesh + 4) + 8 * i
    return s16(ram, v), s16(ram, v + 2), s16(ram, v + 4)


def m_mover(rng, ram, m):
    wp = rng.randrange(18)
    w16(ram, m + 0x10, wp)
    t = loc20(ram, 12 + wp)
    for k in range(3):
        w16(ram, m + 2 * k, (t[k] >> 2) + rng.choice([0, 1, -1, 5, rng.randrange(-900, 900)]))
    w16(ram, m + 0xA, rng.randrange(-0x2000, 0x2000))
    w16(ram, m + 8, rng.choice([7, 12, rng.randrange(-20, 40)]))


def m_fireflies(rng, ram):
    for i in range(30):
        f = FIREFLY + 0x24 * i
        w16(ram, f + 0x1C, rng.choice([0, 1, 1, 2]))
        w16(ram, f + 0x1E, rng.choice([0, 1, 6, 7, 0x80, rng.randrange(0x10000)]))
        w16(ram, f + 0x18, rng.randrange(0x200))
        if rng.random() < 0.5:
            for k in range(3):
                w16(ram, f + 2 * k, rng.randrange(-3000, 3000))


def m_lift(rng, ram):
    m_mover(rng, ram, LIFT)
    m_fireflies(rng, ram)
    w16(ram, 0x801E5BEE, rng.choice([0, 1, 2, 3, 0xFFFF]))
    w16(ram, 0x801E5BEC, rng.choice([0, 1, 2, 3, 0x6E]))
    w16(ram, 0x801E5BEA, rng.choice([0, 0xFF0, 0x1000, 0x1001, rng.randrange(0x10000)]))
    w16(ram, 0x801E437C, rng.randrange(4))
    w16(ram, LIFT + 2, rng.choice([0x1A, 0x1B, 0x1C, 0x1E, 0x1F, -300]))
    w16(ram, 0x801E41C6, rng.randrange(-200, 200))
    w8(ram, 0x801E6644, rng.choice([0, 1, 1]))


def a_heading(rng, ram):
    for k in range(6):
        w16(ram, FREE + 2 * k + (2 if k > 2 else 0), rng.randrange(-0x8000, 0x8000) if rng.random() < 0.2
            else rng.randrange(-5000, 5000))
    return (FREE, FREE + 8)


def a_scroll(rng, ram, n):
    w = rng.choice([0x40, 0x3E, 0x10, 0x11, 0x1F, 0, -5, -0x40, rng.randrange(-0x100, 0x100)])
    args = [TIMROW, rng.choice([0x78, 0xB8, 0, rng.randrange(-0x100, 0x400)]), rng.choice([0, rng.randrange(-20, 300)]),
            w, rng.choice([0x3E, 0x40, rng.randrange(0, 0x100)])]
    if n == 2:
        return tuple(args + [rng.choice([2, -2, 0, rng.randrange(-40, 40)]), rng.choice([0, 0, 1, 1, 2, 0x100])])
    return tuple(args + [rng.randrange(-8, 8) for _ in range(4)])


def lantern_target(rng, ram):
    a, b = loc20(ram, 9), loc20(ram, 10)
    return ((a[0] + b[0]) >> 1, a[1] + 300, a[2])


MOV = 'shorty_stage_movers.c'
UNITS += [
    Unit('ShortyFx_Signs', 0x801DD094, MOV, target=lantern_target, draws=True),
    Unit('ShortyFx_Lanterns', 0x801DD110, MOV,
         lambda rng, ram: [w16(ram, 0x801E41C0 + 2 * k, rng.randrange(0x10000)) for k in range(3)],
         target=lantern_target, draws=True),
    Unit('ShortyMover_Heading', 0x801DD5F0, MOV, args=a_heading, ret=16),
    Unit('ShortyTex_Scroll2', 0x801DD65C, MOV, args=lambda rng, ram: a_scroll(rng, ram, 2)),
    Unit('ShortyTex_Scroll4', 0x801DD7AC, MOV, args=lambda rng, ram: a_scroll(rng, ram, 4)),
    Unit('ShortyFx_InitSigns', 0x801DD9EC, MOV),
    Unit('ShortyFx_SignQuads', 0x801DDB44, MOV, target=lambda rng, ram: loc20(ram, 5 + 2 * rng.randrange(2)),
         draws=True),
    Unit('ShortyMover_StepPlatform', 0x801DDD4C, MOV, lambda rng, ram: m_mover(rng, ram, PLATFORM)),
    Unit('ShortyMover_InitPlatform', 0x801DDDE4, MOV, args=lambda rng, ram: (PLATFORM,)),
    Unit('ShortyFx_InitFireflies', 0x801DDF24, MOV),
    Unit('ShortyLift_Update', 0x801DDF5C, MOV, m_lift,
         target=lambda rng, ram: pos_at(FIREFLY + 0x24 * rng.randrange(30))(rng, ram), draws=True),
    Unit('ShortyFx_ResetFireflies', 0x801DE3D0, MOV),
    Unit('ShortyFx_SpawnFirefly', 0x801DE41C, MOV, m_fireflies),
    Unit('ShortyFx_DrawFireflies', 0x801DE514, MOV, m_fireflies,
         target=lambda rng, ram: pos_at(FIREFLY + 0x24 * rng.randrange(30))(rng, ram), draws=True),
    Unit('ShortyFx_LiftBob', 0x801DE65C, MOV, m_lift, args=lambda rng, ram: (H.u32(ram, H.G_STAGE_OBJECT),)),
    Unit('ShortyMover_InitLift', 0x801DE71C, MOV, args=lambda rng, ram: (LIFT,)),
    Unit('ShortyMover_Step', 0x801DE8A8, MOV, args=lambda rng, ram: (rng.choice([PLATFORM, LIFT]),),
         mutate=lambda rng, ram: (m_mover(rng, ram, PLATFORM), m_mover(rng, ram, LIFT))),
]


# ---- billboards, panels, trail, Fever particles (shorty_stage_panels.c) ----------------------------------------
POSTS, PANELS, BIRDS, TRAIL, CONFETTI, SPARKS = 0x801E4E04, 0x801E4F34, 0x801E5474, 0x801E4AD4, 0x801E5C24, 0x801E5FE4


def m_particles(rng, ram, base, n, stride):
    for i in range(n):
        r = base + stride * i
        w16(ram, r + 0x1C, rng.choice([0, 1, 1, 2]))
        w16(ram, r + 0x1E, rng.choice([0, 1, 3, 4, 0x80]))
        w16(ram, r + 0x18, rng.randrange(0x200))
        for k in range(3):
            if rng.random() < 0.5:
                w16(ram, r + 2 * k, rng.choice([0, 1, 20, rng.randrange(-3000, 3000)]))
            w16(ram, r + 0x10 + 2 * k, rng.choice([0, 1, 7, 8, rng.randrange(-300, 300)]))


def m_fever(rng, ram):
    w16(ram, 0x801E5C1A, rng.choice([0, 1, 2, 3, 4]))
    w16(ram, 0x801E5C14, rng.choice([0, 0x3C0, 0x400, 0x401, 0xFF0, 0x1000, rng.randrange(0x10000)]))
    w16(ram, 0x801E5C16, rng.choice([0, 1, 2, 3, 100]))
    w16(ram, 0x801E5C18, rng.choice([0, 1, 2, 3, 0x180]))
    w16(ram, 0x801E4354, rng.choice([0, 64, -64, rng.randrange(-500, 500)]))
    w16(ram, 0x801E438C, rng.randrange(4))
    w16(ram, 0x801E438E, rng.randrange(8))
    m_particles(rng, ram, CONFETTI, 30, 0x20)
    m_particles(rng, ram, SPARKS, 15, 0x24)


def a_billboard(rng, ram, kind):
    p = [rng.randrange(-3000, 3000) for _ in range(3)]
    for k in range(3):
        w16(ram, FREE + 2 * k, p[k])
        w16(ram, FREE + 8 + 2 * k, p[k] + (500 if k == 1 else 0))
    w32(ram, 0x8005E560, rng.choice([0, 0x80, -0x100, rng.randrange(0x10000)]))
    common = [0x80, rng.randrange(256), rng.randrange(256)]
    tex = [rng.randrange(256), rng.randrange(256), rng.randrange(0x10000), rng.randrange(1, 64), rng.randrange(1, 64),
           rng.randrange(0x10000)]
    ot = H.OT + 4 * rng.choice([0, 0x140, 0x180, 0x200])
    if kind == 'base':
        return tuple(common + [FREE] + tex + [rng.choice([0x50, 0x94, 0x200]), rng.choice([0, 1, 2, 3]), ot])
    if kind == 'xy':
        return tuple(common + [FREE] + tex + [rng.choice([0x50, 0x94]), rng.choice([0x50, 0x200]),
                                               rng.choice([0, 1, 2]), ot])
    return tuple(common + [FREE + 8, FREE] + tex + [rng.choice([0x50, 0x94, 0x200]), rng.choice([0, 1, 2]), ot,
                                                    rng.choice([0, 1, 1, 2])])


def free_target(rng, ram):
    return (s16(ram, FREE), s16(ram, FREE + 2), s16(ram, FREE + 4))


PAN = 'shorty_stage_panels.c'
UNITS += [
    Unit('ShortyFx_InitPanels', 0x801DEC68, PAN),
    Unit('ShortyFx_Panels', 0x801DF464, PAN,
         lambda rng, ram: ([w16(ram, PANELS + 0x60 * k + 0x58, rng.randrange(0x10000)) for k in range(14)],
                           [w16(ram, BIRDS + 0x18 * k + 0x12, rng.randrange(0x10000)) for k in range(4)],
                           w32(ram, 0x8005E560, rng.choice([0, rng.randrange(0x10000)]))),
         target=lambda rng, ram: pos_at(POSTS + 0x10 * rng.randrange(19))(rng, ram), draws=True, states=40),
    Unit('ShortyFx_InitTrails', 0x801DFC7C, PAN),
    Unit('ShortyFx_Trails', 0x801DFF4C, PAN,
         lambda rng, ram: [w16(ram, 0x801E4D54 + 2 * k, rng.randrange(0x10000)) for k in range(32)],
         target=lambda rng, ram: pos_at(TRAIL + 8 * rng.randrange(64))(rng, ram), draws=True),
    Unit('ShortyBillboard_Base', 0x801E0094, PAN, args=lambda rng, ram: a_billboard(rng, ram, 'base'),
         target=free_target, draws=True),
    Unit('ShortyBillboard_BaseXY', 0x801E1134, PAN, args=lambda rng, ram: a_billboard(rng, ram, 'xy'),
         target=free_target, draws=True),
    Unit('ShortyBillboard_Rolled', 0x801E3AFC, PAN, args=lambda rng, ram: a_billboard(rng, ram, 'rolled'),
         target=free_target, draws=True),
    Unit('ShortyFx_InitFeverFx', 0x801E1964, PAN),
    Unit('ShortyFx_FeverFx', 0x801E1998, PAN, m_fever,
         target=lambda rng, ram: pos_at(SPARKS + 0x24 * rng.randrange(15))(rng, ram), draws=True),
    Unit('ShortyFx_InitConfetti', 0x801E1CF8, PAN),
    Unit('ShortyFx_SpawnConfetti', 0x801E1E40, PAN, m_fever),
    Unit('ShortyFx_DrawConfetti', 0x801E1EFC, PAN, m_fever,
         target=lambda rng, ram: pos_at(CONFETTI + 0x20 * rng.randrange(30))(rng, ram), draws=True),
    Unit('ShortyFx_InitSparks', 0x801E2050, PAN),
    Unit('ShortyFx_SpawnSpark', 0x801E21C8, PAN, m_fever),
    Unit('ShortyFx_DrawSparks', 0x801E2334, PAN, m_fever,
         target=lambda rng, ram: pos_at(SPARKS + 0x24 * rng.randrange(15))(rng, ram), draws=True),
]


# ---- the routines decompiled 2026-11-15/16 (stepper.c, shorty_panel.c, shorty_sky.c, shorty_sprite.c, shorty_strip.c)
def a_stepper(rng, ram):
    c = lambda: rng.choice([0, 1, -1, 5, 100, 0x3FFF, -0x4000, 0x7FFF, -0x8000, rng.randrange(-3000, 3000)])
    for k in range(4):
        w16(ram, FREE + 2 * k, rng.randrange(0x10000))
    return (c() & 0xFFFF, c() & 0xFFFF, c() & 0xFFFF, c() & 0xFFFF, FREE,
            rng.choice([0, 1, 10, 60, -1, 0x7FFF, rng.randrange(-20, 200)]) & 0xFFFF)


def m_sprites(rng, ram):
    m_flock(rng, ram)
    for i in range(32):
        f = FLOCK + 0x38 * i
        w16(ram, f + 0x32, rng.choice([0, 0, 1]))
        w16(ram, f + 0x2C, rng.randrange(0x10000))


def m_sky(rng, ram):
    w16(ram, 0x8005E532, rng.randrange(0x10000))
    w32(ram, 0x8005E4CC, rng.choice([0, 0, 1, 2, 3]))
    w16(ram, PLATFORM + 0xA, rng.randrange(0x10000))


def sky_camera(rng, ram, gte):
    """a camera at platform height looking out at a random yaw and pitch (the sky's horizon on or off screen)"""
    return look_at(rng, ram, gte, [rng.randrange(-20000, 20000), rng.randrange(-3000, 1000),
                                   rng.randrange(-20000, 20000)])


OLD = [
    Unit('Stepper', 0x801DEB10, 'stepper.c', args=a_stepper, ret=32, states=400),
    Unit('ShortyPanel_Draw', 0x801DF8D4, 'shorty_panel.c',
         lambda rng, ram: [w16(ram, PANELS + 0x60 * k + 0x40, rng.randrange(0x10000)) for k in range(14)],
         args=lambda rng, ram: (rng.randrange(14),),
         target=lambda rng, ram: pos_at(PANELS + 0x60 * rng.randrange(14))(rng, ram), draws=True),
    Unit('ShortySky_AddSprite', 0x801E17D8, 'shorty_sky.c',
         args=lambda rng, ram: tuple([rng.randrange(256) for _ in range(3)] +
                                     [rng.randrange(-600, 600) & 0xFFFF for _ in range(4)] +
                                     [rng.randrange(256), rng.randrange(256), rng.randrange(0x10000),
                                      rng.randrange(256), rng.randrange(256), rng.randrange(0x10000),
                                      rng.choice([0, 1, 2, 3, 4]), H.OT + 4 * rng.choice([0xFFB, 0xFFC])])),
    Unit('ShortySky_Draw', 0x801E1394, 'shorty_sky.c', m_sky, draws=True,
         target=lambda rng, ram: (rng.randrange(-20000, 20000), rng.randrange(-3000, 1000), rng.randrange(-20000, 20000))),
    Unit('ShortySprite_Draw', 0x801E2E64, 'shorty_sprite.c', m_sprites, args=lambda rng, ram: (rng.randrange(32),),
         target=lambda rng, ram: pos_at(FLOCK + 0x38 * rng.randrange(32) + 0x0C)(rng, ram), draws=True),
    Unit('ShortyStrip_Draw', 0x801E33F8, 'shorty_strip.c',
         lambda rng, ram: (w16(ram, 0x8005E532, rng.randrange(0x10000)),
                           [w16(ram, 0x801E4CD4 + 2 * k, rng.randrange(-0x100, 0x200)) for k in range(64)]),
         target=lambda rng, ram: pos_at(TRAIL + 8 * rng.randrange(64))(rng, ram), draws=True),
]
UNITS += OLD

# ---- dead code: Comet's floor grid copied into Shorty's overlay (shorty_stage_floor.c) ---------------------------
QUADS = FREE + 0x1000


def m_floor(rng, ram):
    w32(ram, 0x8005E53C, rng.choice([0, 0, 1, -1]))
    w32(ram, 0x801E67D4, QUADS)
    w32(ram, H.G_DISPLAY_BUFFER, rng.choice([0, 1]))
    blob = bytes(rng.randrange(256) for _ in range(64))
    for k in range(0, 32000, 64):
        ram[(QUADS + k) & 0x1FFFFF:(QUADS + k + 64) & 0x1FFFFF] = blob


def a_light_row(rng, ram):
    for k in range(24):
        w32(ram, FREE + 4 * k, rng.randrange(0x1001))
    return (FREE, FREE + 0x100)


def a_project_row(rng, ram):
    for k in range(24):
        w16(ram, FREE + 2 * k, rng.randrange(-0x2000, 0x2000))
    return (rng.randrange(-0x2000, 0x2000), FREE, FREE + 0x100, FREE + 0x200, FREE + 0x300)


FLOOR = 'shorty_stage_floor.c'
UNITS += [
    Unit('ShortyFloor_LightRow', 0x801E27D0, FLOOR, args=a_light_row),
    Unit('ShortyFloor_ProjectRow', 0x801E2838, FLOOR, args=a_project_row),
    Unit('ShortyFloor_Draw', 0x801E2930, FLOOR, m_floor, target=lambda rng, ram: (rng.randrange(-6000, 6000), 0,
                                                                                    rng.randrange(-6000, 6000)),
         draws=False, states=20),
    Unit('ShortyFloor_Init', 0x801E2C44, FLOOR, args=lambda rng, ram: (QUADS,), ret=32, states=4),
]


# Mutation checks: a one-token change to the C must make its unit fail (the comparison sees the routine's effect).
MUTANTS = [
    ('shorty_stage_core.c', 'g_ShortyAnimDelay = 0x28A;', 'g_ShortyAnimDelay = 0x28B;', 'ShortyStage_Setup'),
    ('shorty_stage_movers.c', 'm->turn = (d << 27) >> 27;', 'm->turn = (d << 26) >> 26;', 'ShortyMover_Step'),
    ('shorty_stage_panels.c', 'ax = ax * 32 / 5 / otz;', 'ax = ax * 32 / 4 / otz;',
     'ShortyBillboard_Rolled'),
    ('shorty_stage_fx.c', 'addPrim(&g_OrderingTable[otz], p);', 'addPrim(&g_OrderingTable[otz + 1], p);',
     'ShortyStrip_DrawWorld'),
]


def mutant_unit(src, old, new, name, src_dir=SRC, units=None):
    import shutil
    d = WORK / 'mutants' / f'{Path(src).stem}_{name}'      # one directory (and one build) per mutant
    d.mkdir(parents=True, exist_ok=True)
    for f in src_dir.glob('*.h'):
        shutil.copy(f, d / f.name)
    text = (src_dir / src).read_text(encoding='utf-8')
    assert old in text, (src, old)
    text = text.replace(old, new, 1).replace('#include "../', f'#include "{src_dir.as_posix()}/../')    # the copy lies elsewhere
    (d / src).write_text(text, encoding='utf-8')
    u = next(x for x in (units or UNITS) if x.name == name)
    m = Unit(u.name, u.entry, str(d / src), u.mutate, u.args, 20, u.ret, None, u.target, False, u.rets, u.clear_stack)
    m.stubs = u.stubs
    return m


class ShortyStageDecomp(unittest.TestCase):
    def test_units(self):
        failures = [p for p in (run_unit(u) for u in UNITS) if p]
        self.assertEqual(failures, [], '\n'.join(failures))

    def test_mutants_are_caught(self):
        for src, old, new, name in MUTANTS:
            self.assertIsNotNone(run_unit(mutant_unit(src, old, new, name)), f'{name}: mutant {new!r} not caught')


if __name__ == '__main__':
    only = set(sys.argv[1:])
    if only:
        for u in UNITS:
            if u.name in only or f'{u.entry:08X}' in only:
                print(u.name, run_unit(u) or 'pass', 'drew %d/%d' % COVERAGE.get(u.name, (0, 0)), flush=True)
    else:
        for u in UNITS:
            print(f'{u.name:34} {u.entry:08X}', run_unit(u) or 'pass', 'drew %d/%d' % COVERAGE.get(u.name, (0, 0)),
                  flush=True)
