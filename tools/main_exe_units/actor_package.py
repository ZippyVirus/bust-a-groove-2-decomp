"""main_exe_diff units: the routines of src/main_executable_retail/actor_package.c, and Actor_PoseAndDraw 8002BEB4 with its
nested node walk 8002BDE0 (dancer_draw.c).
"""

import struct
from functools import lru_cache
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
_A_ACTOR, _A_OTHER, _A_PKG, _A_SLOTS, _A_CHILD = 0x80150000, 0x80164000, 0x80168000, 0x80166000, 0x80166010
_A_NODES, _A_STAGE, _A_LOG = 0x80160000, 0x80161000, 0x8016F000
_A_DANCERS = 0x80060E30


def _A_words(buf, a, n):
    return list(struct.unpack_from(f'<{n}I', buf, a - 0x80010000))


@lru_cache(maxsize=1)
def _A_table_targets():
    """Every code address the four character overlay tables hold."""
    from bag2_decomp import project_file
    exe = project_file('extracted/USA/SLUS_011.59').read_bytes()[0x800:]
    out = set()
    for table in (0x80054964, 0x800549FC, 0x80052CE0, 0x80052D78):
        out.update(_A_words(exe, table, 38))
    return sorted(a for a in out if 0x80100000 <= a < 0x80200000)


def _A_rd(uc, a, n):
    return bytes(uc.mem_read(a & 0x1FFFFFFF, n))


def _A_wr(uc, a, b):
    uc.mem_write(a & 0x1FFFFFFF, bytes(b))


def _A_build_nodes(uc, regs):
    count = min(struct.unpack('<I', _A_rd(uc, regs[0], 4))[0], 64)
    base = regs[1]
    for k in range(count):
        n = base + 0xB0 * k
        _A_wr(uc, n + 0x98, struct.pack('<II', base + 0xB0 * (k + 2) if k + 2 < count else 0,
                                        base + 0xB0 * (k + 1) if k + 1 < count else 0))
    return (base + 0x30 + count) & 0xFFFFFFFF


def _A_mix(uc, regs):                       # m2 = f(m0, m1), CompMatrix / MulMatrix0
    m0, m1 = _A_rd(uc, regs[0], 32), _A_rd(uc, regs[1], 32)
    _A_wr(uc, regs[2], bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(m0, m1))))
    return regs[2]


def _A_copy32(uc, regs):
    try:
        uc.mem_map(0x1F800000, 0x1000)       # the scratchpad (the stage-matrix path); mapped once per machine
    except Exception:
        pass
    _A_wr(uc, regs[0], _A_rd(uc, regs[1], 32))
    return regs[0]


def _A_rtp(uc, regs):
    vx, vy, vz = struct.unpack('<3h', _A_rd(uc, regs[0], 6))
    _A_wr(uc, regs[1], struct.pack('<hh', vx, vy))
    _A_wr(uc, regs[2], struct.pack('<i', vz * 3))
    _A_wr(uc, regs[3], struct.pack('<i', -1 if vz & 0x4000 else 0))
    return vz & 0x1FFF


def _A_transpose(uc, regs):                 # a stand-in that depends on every input byte
    _A_wr(uc, regs[1], bytes((x * 3 + i) & 0xFF for i, x in enumerate(_A_rd(uc, regs[0], 32))))
    return regs[1]


def _A_normal(uc, regs):
    _A_wr(uc, regs[1], bytes((x * 5 + 1) & 0xFF for x in _A_rd(uc, regs[0], 6)))
    return 0


_A_MEM12, _A_MEM32 = ('mem', 12), ('mem', 32)
_A_POSE = (32, 32, _A_MEM12, 32, 32, 32)
_A_LOAD_STUBS = {
    'Clip_IndexTable': (0x800123E8, (32, 32)),
    'Clip_InitState': (0x80012418, (32,)),
    'Clip_InitTables': (0x80012490, (32, 32, 32)),
    'Model_BuildNodes': (0x80022170, (32, 32), _A_build_nodes),
    'Model_BindNode': (0x80022290, (32, 32, 32), lambda uc, r: (r[1] + 0x24 + r[2]) & 0xFFFFFFFF),
    'Model_NodeMatrix': (0x80022578, (32, 32), lambda uc, r: (r[1] + 0x20) & 0xFFFFFFFF),
    'Model_BindTextures': (0x8002254C, (32, 32, 32, 32), lambda uc, r: (r[2] + 0x10 + 4 * r[3]) & 0xFFFFFFFF),
    'Actor_AllocList': (0x80022674, (32, 32), lambda uc, r: (r[0] + 0x40) & 0xFFFFFFFF),
    'Pander_CompanionInit_P1': (0x801CF6B0, (32,)), 'Pander_CompanionInit_P2': (0x801D6D04, (32,)),
    'Columbo_CompanionInit_P1': (0x801CED3C, (32,)), 'Columbo_CompanionInit_P2': (0x801D6390, (32,)),
}
_A_DRAW_STUBS = {
    'Copy32Bytes': (0x8001F0C8, (32, 32), _A_copy32),
    'CompMatrix': (0x8004572C, (32, 32, 32), _A_mix),
    'TransposeMatrix': (0x800462FC, (_A_MEM32, 32), _A_transpose),
    'VectorNormalSS': (0x8004543C, (('mem', 6), 32), _A_normal),
    'MulMatrix0': (0x8004561C, (32, 32, 32), _A_mix),
    'SetRotMatrix': (0x80045F4C, (_A_MEM32,)),
    'SetTransMatrix': (0x80045FDC, (_A_MEM32,)),
    'RotTransPers': (0x800460AC, (('mem', 6), 0, 0, 0), _A_rtp),
    'SetColorMatrix': (0x80045FAC, (32,)),
    'SetBackColor': (0x8004603C, (32, 32, 32)),
    'Actor_SamplePoseOnScratchpad': (0x8002BADC, (32,)),
    'Pose_RootTree': (0x80012AE0, _A_POSE), 'ModelTree_ComposeRoot': (0x80012F84, _A_POSE),
    'ModelTree_ScaleY': (0x8002BB14, (32, 32)),
    'ModelTree_FinishWorld': (0x80012E7C, (32, 32, _A_MEM12)),
    'Pose_CopyValidMatrices': (0x800135AC, (32, 32)),
    'Model_DrawTreeEntry': (0x80029D4C, (32,)),
    'Model_DrawReflection': (0x8002A46C, (32, 32, 32, 32)),
    'Actor_DrawShadow': (0x8002BBB8, (32, _A_MEM12, _A_MEM32)),
    'Actor_UpdateEffect': (0x80019BA4, (32,)),
    'Columbo_PrePose_P1': (0x801D0920, (32,)), 'Columbo_PrePose_P2': (0x801D7F74, (32,)),
    'Kelly_Pose_P1': (0x801CFFFC, _A_POSE), 'Kelly_Pose_P2': (0x801D7650, _A_POSE),
    'KittyN_Pose_P1': (0x801CD734, _A_POSE), 'KittyN_Pose_P2': (0x801D4550, _A_POSE),
    'Shorty_Pigtails_P1': (0x801CFE7C, (32,)), 'Shorty_Pigtails_P2': (0x801D74D0, (32,)),
    'Comet_Draw_P1': (0x801D006C, (32,)), 'Comet_Draw2_P1': (0x801D0218, (32,)),
    'Comet_Draw_P2': (0x801D76C0, (32,)), 'Comet_Draw2_P2': (0x801D786C, (32,)),
    'Tsutomu_Draw_P1': (0x801CFB64, (32,)), 'Tsutomu_Draw_P2': (0x801D6DB0, (32,)),
    'ChichiSally_Draw_P1': (0x801CF8B4, (32,)), 'ChichiSally_Draw_P2': (0x801D6F08, (32,)),
    'ChichiSally_Draw_P1c': (0x801CFA20, (32,)), 'ChichiSally_Draw_P2c': (0x801D7074, (32,)),
    'ChichiSally_Frame_P1c': (0x801CF71C, (32,)), 'ChichiSally_Frame_P2c': (0x801D6D70, (32,)),
}
_A_named = {v[0] for v in list(_A_LOAD_STUBS.values()) + list(_A_DRAW_STUBS.values())}
_A_TABLE = {f'CharOverlayFn_{a:08X}': (a, (32,)) for a in _A_table_targets() if a not in _A_named}


def _A_package(rng, put):
    """Package at _A_PKG: 8 children {offset, size}; child i's data at +0x200 * (i + 1), first word its count."""
    for i in range(8):
        put(_A_PKG + 8 + 8 * i, struct.pack('<II', 0x200 * (i + 1), rng.randrange(0x40, 0x4000)))
        body = bytearray(rng.getrandbits(8 * 0x40).to_bytes(0x40, 'little'))
        struct.pack_into('<I', body, 0, rng.choice([1, 2, 3, rng.randrange(1, 31), rng.randrange(1, 31)]))
        put(_A_PKG + 0x200 * (i + 1), body)


def _A_load_state(rng, companion):
    data = []
    put = lambda a, b: data.append((a, bytes(b)))
    put(_A_ACTOR, rng.getrandbits(8 * 0x10000).to_bytes(0x10000, 'little'))    # actors, nodes, allocations
    other = bytearray(rng.getrandbits(8 * 0x100).to_bytes(0x100, 'little'))
    other[4] = rng.choice([0, 0, rng.randrange(256)])
    put(_A_OTHER, other)
    _A_package(rng, put)
    mem = []
    add = lambda a, v, n: mem.append((a, v, n))
    add(0x8005E6A4, rng.choice([1, 1, 2, 3, 4, 5, 5]), 2)                        # g_GameType
    rets = {'Clip_IndexTable': [rng.choice([0, 1, 5, 20, 40, rng.randrange(41)]) for _ in range(3)]}
    clob = [rng.randrange(1 << 32) for _ in range(12)]
    if companion:
        side = rng.randrange(2)
        add(_A_SLOTS, _A_OTHER, 4)                                               # slots[0]: the main actor
        add(_A_SLOTS + 4, rng.randrange(1 << 32), 4)
        add(_A_CHILD, rng.randrange(4), 4)
        idv = rng.choice([6, 6, 12, 12, 10, 14, rng.randrange(19)])
        args = [rng.choice([0x80053F6C, 0x8005312C, rng.randrange(1 << 32)]), side,
                _A_ACTOR + rng.randrange(4), _A_SLOTS, rng.randrange(8) << 5 | idv, _A_PKG, _A_CHILD]
        return dict(mem=mem, bytes=data, args=args, rets=rets, clobber=clob)
    side = rng.randrange(2)
    idv = rng.choice([5, 6, 10, 14, 0x12, 0x12, 0, 3, 4, 7, 15, rng.randrange(19), rng.randrange(19)])
    cost = rng.choice([0, 1, 4, 5, rng.randrange(8)])
    add(_A_DANCERS, _A_OTHER, 4)                                                  # [0][0]: id 0x12 tests its kind
    add(_A_DANCERS + 4, rng.randrange(1 << 32), 4)
    add(_A_DANCERS + 8, _A_OTHER, 4)
    add(_A_DANCERS + 12, rng.randrange(1 << 32), 4)
    add(0x80060E20, rng.randrange(1 << 32), 4)
    add(0x80060E28, rng.randrange(1 << 32), 4)
    # id 0x12's texture-slot record (CharTexSlots[side][18] = 800546EC on both sides): its three rows are equal in
    # the executable, so it gets random contents here, or the private copy's row order (0, 1, 2, 0, 1) would not be
    # observable
    put(0x800546EC, rng.getrandbits(8 * 0x90).to_bytes(0x90, 'little'))
    args = [cost << 5 | idv, side, _A_ACTOR, _A_DANCERS + 8 * side, _A_PKG, rng.choice([0, 0, 1, 2])]
    return dict(mem=mem, bytes=data, args=args, rets=rets, clobber=clob)


def _A_draw_state(rng):
    data = []
    put = lambda a, b: data.append((a, bytes(b)))
    a = bytearray(rng.getrandbits(8 * 0x1600).to_bytes(0x1600, 'little'))
    pk = lambda off, fmt, v: struct.pack_into('<' + fmt, a, off, v)
    for off in (0, 1, 2):
        pk(off, 'B', rng.choice([1] * 12 + [0]))
    pk(3, 'B', rng.choice([0, 1, 1]))
    idv = rng.choice([2, 3, 4, 5, 7, 12, 14, 14, rng.randrange(19), rng.randrange(19)])
    side = rng.choice([0, 1, 0, 1, 2, 3, 0, 1, 2, 3, 4])                      # 4: no such side (draw switch end)
    pk(4, 'B', idv)
    pk(5, 'B', side)
    pk(6, 'B', rng.choice([0, 0, 1, 2]))
    pk(0x28, 'I', _A_NODES)
    pk(0x1544, 'H', rng.choice([0x1000, 0x1000, rng.randrange(0x1000), rng.randrange(0x1000, 0x10000)]))
    otz = rng.choice([0x10, 0x5F, 0x60, 0x100, 0x400, 0x800, 0x105F, 0x1060, 0x1FFF, rng.randrange(0x2000),
                      *(rng.randrange(0x60, 0x400) for _ in range(5))])
    lim = 0x24000 // otz if otz else 0
    flag = rng.choice([0, 0, 0, 0, 0, 0x4000])
    pick = lambda hi: rng.choice([-lim - 1, -lim, -lim + 1, 0, 0, 0, 0, 0, 0, hi - 1, hi,
                                  rng.randrange(-0x8000, 0x8000)])
    pk(0x810, 'h', max(-0x8000, min(0x7FFF, pick(lim + 0x200))))
    pk(0x814, 'h', max(-0x8000, min(0x7FFF, pick(lim + 0xF0))))
    pk(0x818, 'h', otz | flag | rng.choice([0, 0x2000]))
    put(_A_ACTOR, a)
    nodes = bytearray(rng.getrandbits(8 * 0x300).to_bytes(0x300, 'little'))
    free = [0x94, 0x98]                                       # open sibling / child links; they lead to later nodes
    for k in range(4):
        struct.pack_into('<III', nodes, 0xB0 * k + 0x94, 0, 0, _A_NODES + 0xB0 * (k + 1))
        if k:
            struct.pack_into('<I', nodes, free.pop(rng.randrange(len(free))), _A_NODES + 0xB0 * k)
            free += [0xB0 * k + 0x94, 0xB0 * k + 0x98]
    put(_A_NODES, nodes)
    stage = bytearray(rng.getrandbits(8 * 0x60).to_bytes(0x60, 'little'))
    stage[0] = rng.choice([0, 5, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 12, 1, 13, rng.randrange(256)])
    if idv == 12 and rng.random() < 0.5:                      # Columbo's own rule on stage kind 12
        stage[0] = 12
    put(_A_STAGE, stage)
    put(0x8005E4D0, rng.getrandbits(256).to_bytes(32, 'little'))                 # g_CameraView
    mem = []
    add = lambda adr, v, n: mem.append((adr, v, n))
    add(0x8008A2C8, _A_STAGE, 4)
    add(0x80060CB8, rng.randrange(1 << 32), 4)                                    # g_LightSource
    add(0x8005E7C4, rng.choice([0, 0, 0, 1]), 1)                                  # g_PauseFlag
    add(0x8005E53C, rng.choice([-1, 0, 1, 1, 1, 5]) & 0xFFFFFFFF, 4)              # g_floor_hidden
    add(0x801E4A4C, rng.choice([0, 1]), 1)
    add(0x801E53C7, rng.choice([0, 1]), 1)
    add(0x80060E1C, rng.randrange(1 << 32), 4)
    add(0x80060E24, rng.randrange(1 << 32), 4)
    return dict(mem=mem, bytes=data, args=[_A_ACTOR], clobber=[rng.randrange(1 << 32) for _ in range(12)])

UNITS = [
    dict(name='Actor_LoadCompanion', entry=0x80030704, source=READABLE / 'actor_package.c', ret=32,
         state=lambda rng: _A_load_state(rng, True), stubs={**_A_LOAD_STUBS, **_A_TABLE}),
    dict(name='Actor_LoadModelPackage', entry=0x80030A4C, source=READABLE / 'actor_package.c', ret=32,
         state=lambda rng: _A_load_state(rng, False), stubs={**_A_LOAD_STUBS, **_A_TABLE}),
    dict(name='Actor_PoseAndDraw', nested=[0x8002BDE0], entry=0x8002BEB4, source=READABLE / 'dancer_draw.c', ret=0, state=_A_draw_state,
         stubs={**_A_DRAW_STUBS, **_A_TABLE}),
]
