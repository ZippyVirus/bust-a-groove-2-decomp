"""Behaviour proof of the stage routines whose C does not give retail's exact bytes yet (NONMATCHING in their source).

The retail executable installs and runs the stage (tools/stage_decomp_harness.py Scene); each state then varies what the
routine reads, and retail's routine and the C run from the same memory. They must agree on RAM, on the calls to the sound
and rand, on the return value, on the saved registers and on the GTE. The floor helpers that are assembly in retail have
their own check, stage_floor_diff.py.

    python tools/stage_near_miss_diff.py [--states N] [--stage bio|kelly|tsutomu] [--only NAME] [--mutants]
"""
import argparse
import random
import struct
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import shorty_stage_diff as d  # noqa: E402
import stage_decomp_harness as H  # noqa: E402

SOURCES = H.ROOT / 'src/stage_overlays_retail'
# the folder: the stage's entry in BUST2.BIN; its number in the game; its model in the package
STAGES = {'bio': (231, 9, 11), 'kelly': (236, 4, 8), 'tsutomu': (244, 3, 8)}
# Tsutomu's stage
NODES, OBJECTS = 54, 13
DRAGON, CHAIN = 0x801E322C, 0x801E3804
CONFETTI, CONFETTI_WAY, WIND = 0x801E2404, 0x801E2804, 0x801E3204
MATCH_FRAMES = 0x8006EE80
# Bi-O's stage
WAVES, CURTAINS, BANNERS = 0x801E3090, 0x801E3CC0, 0x801E4490
CURTAIN_SCALES, CURTAIN_NODES = 0x801E2BC4, 0x801E2C04
BIO_NODES = 54
LIGHT_BLENDS = (0x80060710, 0x800608E0)
# Kelly's stage
PUPPET, PUPPET_PARTS = 0x801E7504, 21
PUPPET_STEP, PUPPET_WAIT = 0x801DF470, 15   # the routine that runs it; 15 pictures between two states kept for the test
KELLY_SPARKS = 0x801E7C74

# the stage clears lists with the BIOS routine memset, A(2Bh), which has no code in this RAM image
BIOS_MEMSET = '''
void *memset_(volatile unsigned char *p, int value, int bytes)
{
    volatile unsigned char *at = p;
    while (bytes-- > 0) *at++ = value;
    return (void *)p;
}
'''


def half(ram, a, *values):
    struct.pack_into(f'<{len(values)}H', ram, a & 0x1FFFFF, *(v & 0xFFFF for v in values))


def node(ram, n):
    return H.u32(ram, H.u32(ram, H.G_STAGE_OBJECT) + 0x20) + 0xB0 * n


def in_world(ram, at):
    """A point of the stage in world coordinates, through the stage object's matrix."""
    rig = (H.u32(ram, H.G_STAGE_OBJECT) + 0x34) & 0x1FFFFF
    m, t = struct.unpack_from('<9h', ram, rig), struct.unpack_from('<3i', ram, rig + 0x14)
    return [(sum(m[3 * i + j] * at[j] for j in range(3)) >> 12) + t[i] for i in range(3)]


def turn_angles(rng, ram):
    for k in range(512):
        half(ram, CHAIN + 0x98 + 8 * k, *(rng.randrange(-0x1000, 0x1000) for _ in range(4)))


def chain_turn(rng, ram, gte):
    turn_angles(rng, ram)
    return [rng.randrange(-0x1000, 0x1000) for _ in range(3)], gte


def chain_init(rng, ram, gte):
    turn_angles(rng, ram)
    objects = H.u32(ram, H.u32(ram, H.G_STAGE_OBJECT) + 0x28)
    for k in range(5, OBJECTS):
        H.p32(ram, objects + 0x20 * k + 0x14, rng.randrange(-0x3000, 0x3000))
    return [], gte


def dragon_rise(rng, ram, gte):
    turn_angles(rng, ram)
    H.p32(ram, DRAGON + 4, rng.choice([0, 0x3E, 0x3F, 0x7E, 0x7F, 0x1FE, 0x1FF, 0x200, rng.randrange(0x200)]))
    H.p32(ram, H.G_FRAME_STEP, rng.randrange(1, 5))     # never 0 in the game: `head` would stay unset
    return [H.u32(ram, H.G_STAGE_OBJECT)], gte


def confetti_draw(rng, ram, gte):
    at = [rng.randrange(-2000, 2000), rng.randrange(0, 1500), rng.randrange(-2000, 2000)]
    for k in range(128):
        half(ram, CONFETTI + 8 * k, *(v + rng.randrange(-600, 600) for v in at), rng.randrange(32))
        used = rng.choice([0, 1, 1, 1, 7])
        half(ram, CONFETTI_WAY + 8 * k, *(rng.randrange(-20, 20) for _ in range(3)), used | rng.randrange(3) << 4)
    half(ram, WIND, *(rng.randrange(-4, 5) for _ in range(3)))
    H.p32(ram, MATCH_FRAMES, rng.choice([7, 15, rng.randrange(1 << 16)]))
    return [], d.look_at(rng, ram, gte, in_world(ram, at))


def move_corners(rng, ram, numbers):
    for n in numbers:
        for axis in range(3):
            H.p32(ram, node(ram, n) + 0x18 + 4 * axis, rng.randrange(-0x3000, 0x3000))


def mesh_init(rng, ram, gte):
    move_corners(rng, ram, (24, 25, 26, 27))
    return [d.FREE], gte


def draw_wall(rng, ram, gte):
    nodes = rng.sample(range(NODES), 4)
    if rng.random() < 0.5:
        nodes = [23, 22, *rng.choice([(26, 27), (27, 25), (25, 24)])]
    else:
        move_corners(rng, ram, nodes)
    middle = [sum(struct.unpack_from('<i', ram, (node(ram, n) + 0x18 + 4 * axis) & 0x1FFFFF)[0] for n in nodes[2:]) >> 3
              for axis in range(3)]
    return [*nodes, rng.choice([4, 4, 1, 2, 3, 7])], d.look_at(rng, ram, gte, middle)


def spread(rng, ram, at, points, size):
    """Write `points` points about a random place, each within `size` of it; returns the place."""
    middle = [rng.randrange(-4000, 4000), rng.randrange(-1500, 1500), rng.randrange(-4000, 4000)]
    for k in range(points):
        half(ram, at + 8 * k, *(v + rng.randrange(-size, size + 1) for v in middle))
    return middle


def waves_init(rng, ram, gte):
    mesh = H.u32(ram, node(ram, 4) + 0x8C)
    for k in range(30, 38):
        half(ram, H.u32(ram, mesh + 4) + 8 * k, *(rng.randrange(-0x8000, 0x8000) for _ in range(3)))
    lo = WAVES & 0x1FFFFF
    ram[lo:lo + 0x5A0] = rng.randbytes(0x5A0)
    return [], gte


def wave_shades(rng, ram):
    for w in (WAVES, WAVES + 0x2D0):
        for k in range(45):
            H.p32(ram, w + 0x168 + 4 * k, rng.randrange(0x1000))
            half(ram, w + 0x21C + 2 * k, rng.randrange(-20, 21))
            half(ram, w + 0x276 + 2 * k, rng.choice([0, 0, 0, 1, 2]))


def waves_step(rng, ram, gte):
    wave_shades(rng, ram)
    middle = spread(rng, ram, WAVES, 45, 500)
    spread(rng, ram, WAVES + 0x2D0, 45, 500)
    return [], d.look_at(rng, ram, gte, [middle[0], -500, middle[2]])


def wave_draw(rng, ram, gte):
    wave_shades(rng, ram)
    n = rng.randrange(2)
    wave = WAVES + 0x2D0 * n
    return [n, wave, 2, 3, wave + 0x276], d.look_at(rng, ram, gte, spread(rng, ram, wave, 45, rng.choice([100, 500])))


def curtains_init(rng, ram, gte):
    for k in range(2):
        n = struct.unpack_from('<h', ram, (CURTAIN_NODES + 2 * k) & 0x1FFFFF)[0]
        for axis in range(3):
            H.p32(ram, node(ram, n) + 0x40 + 4 * axis, rng.randrange(-0x3000, 0x3000))
            H.p32(ram, CURTAIN_SCALES + 16 * k + 4 * axis, rng.randrange(-0x3000, 0x3000))
    lo = CURTAINS & 0x1FFFFF
    ram[lo:lo + 0x7D0] = rng.randbytes(0x7D0)
    return [], gte


def curtain_draw(rng, ram, gte):
    n = rng.randrange(2)
    curtain = CURTAINS + 0x3E8 * n
    at = [rng.randrange(-4000, 4000), rng.randrange(-1000, 1000), rng.randrange(-4000, 4000)]
    half(ram, curtain, *at)
    for axis in range(3):
        H.p32(ram, curtain + 0x290 + 4 * axis, rng.randrange(0x800, 0x1801))
    for k in range(45):
        half(ram, curtain + 8 + 8 * k, rng.randrange(-800, 801), rng.randrange(-800, 801), rng.randrange(-300, 300))
    return [n, curtain + 8, 2, 3], d.look_at(rng, ram, gte, at)


def banner_draw(rng, ram, gte):
    return [BANNERS], d.look_at(rng, ram, gte, spread(rng, ram, BANNERS, 10, 300))


def show_nodes(rng, ram, gte):
    draw = H.u32(ram, H.u32(ram, H.G_STAGE_OBJECT) + 0x14) & 0x1FFFFF
    ram[draw:draw + BIO_NODES] = bytes(rng.randrange(3) for _ in range(BIO_NODES))
    return [rng.choice([0, 0, 1, 2])], gte


def light_preset(rng, ram, gte):
    lo, hi = (a & 0x1FFFFF for a in LIGHT_BLENDS)
    ram[lo:hi] = rng.randbytes(hi - lo)
    return [rng.randrange(4), rng.randrange(1, 300)], gte


def street_setup(rng, ram, gte):
    lo = KELLY_SPARKS & 0x1FFFFF
    ram[lo:lo + 64 * 0x18] = rng.randbytes(64 * 0x18)
    mesh = H.u32(ram, node(ram, 16) + 0x8C)
    for k in (22, 23):
        half(ram, H.u32(ram, mesh + 4) + 8 * k, *(rng.randrange(-0x4000, 0x4000) for _ in range(3)))
    return [], gte


def far_floor(rng, ram, gte):
    half(ram, 0x801E6F38, *(rng.randrange(-0x1000, 0x1001) for _ in range(3)))
    return [], d.look_at(rng, ram, gte, [rng.randrange(-2600, 2600), 0, rng.randrange(0x1B80, 0x3390)])


def puppet_parts(rng, ram):
    """Shake the angles of the paper man, who stands in one of the poses of his dances."""
    for k in range(PUPPET_PARTS):
        part = PUPPET + 0xC + 0x58 * k
        if rng.random() < 0.7:
            half(ram, part, *(rng.randrange(-0x400, 0x401) for _ in range(3)))
        half(ram, part + 8, *(rng.randrange(-0x400, 0x401) for _ in range(3)))


def puppet_step(rng, ram, gte):
    if rng.random() < 0.5:
        half(ram, PUPPET, rng.randrange(1, 18))
        half(ram, PUPPET + 2, rng.choice([0, 7, 15, 23, 24, 63, rng.randrange(200)]))
    for axis in range(3):
        H.p32(ram, PUPPET + 0x758 + 4 * axis, rng.randrange(-3000, 3000))
    return [], d.look_at(rng, ram, gte, in_street(ram))


def puppet_place(rng, ram, gte):
    puppet_parts(rng, ram)
    return [PUPPET], gte


def puppet_draw(rng, ram, gte):
    puppet_parts(rng, ram)
    return [PUPPET], d.look_at(rng, ram, gte, in_street(ram))


def in_street(ram):
    return list(struct.unpack_from('<3i', ram, (PUPPET + 0x758) & 0x1FFFFF))


# routine: (source, retail address, states, must it draw, the state maker, one deliberate fault)
ROUTINES = {
    'BioStage_ShowNodes': ('bio/bio_stage.c', 0x801DB7C4, 60, False, show_nodes, ('draw[51] = 0', 'draw[50] = 0')),
    'BioStage_SetLightPreset': ('bio/bio_sky.c', 0x801E03B4, 60, False, light_preset,
                                ('g_LightElapsedB[i] = 0', 'g_LightElapsedB[i] = 1')),
    'BioWaves_Init': ('bio/bio_waves.c', 0x801DCB98, 60, False, waves_init, ('if (j == 0 || j == 8)', 'if (j == 0 || j == 7)')),
    'BioWaves_Step': ('bio/bio_waves.c', 0x801DCF1C, 60, True, waves_step, ('* 5 >> 10', '* 5 >> 11')),
    'BioWave_Draw': ('bio/bio_waves.c', 0x801DD390, 150, True, wave_draw,
                     ('if ((edge + k + cols)[1] == 1)', 'if ((edge + k + cols)[0] == 1)')),
    'BioCurtains_Init': ('bio/bio_sheets.c', 0x801DEB44, 60, False, curtains_init,
                         ('SET_VECTOR(corner[3], 800, -1600, 0)', 'SET_VECTOR(corner[3], 800, -1601, 0)')),
    'BioCurtain_Draw': ('bio/bio_sheets.c', 0x801DEDF8, 150, True, curtain_draw, ('y > 0 && y < 260', 'y > 0 && y < 240')),
    'BioBanner_Draw': ('bio/bio_sheets.c', 0x801DF534, 150, True, banner_draw, ('            h = 11;', '            h = 12;')),
    'KellyStage_Setup': ('kelly/kelly_stage.c', 0x801DBEEC, 60, False, street_setup,
                         ('ot_bias[13] = -300', 'ot_bias[13] = -301')),
    'KellyFloor_DrawFar': ('kelly/kelly_floor.c', 0x801E5E2C, 60, True, far_floor,
                           ('p->v1 = q[i].v0;', 'p->v1 = q[i].v2;')),
    'KellyPuppet_Step': ('kelly/kelly_puppet.c', 0x801DF470, 300, True, puppet_step,
                         ('.state - 11) < 4', '.state - 11) < 5')),
    'KellyPuppet_Place': ('kelly/kelly_puppet.c', 0x801E0C24, 60, False, puppet_place,
                          ('o->turn.vz + o->rot.vz', 'o->turn.vz - o->rot.vz')),
    'KellyPuppet_Draw': ('kelly/kelly_puppet.c', 0x801E0F44, 300, True, puppet_draw,
                         ('xy[i][1].vy > xy[q->parent->index][1].vy', 'xy[i][1].vy > xy[q->parent->index][2].vy')),
    'TsutomuChain_Turn': ('tsutomu/tsutomu_dragon.c', 0x801DFC50, 60, False, chain_turn,
                          ('for (i = 510; i >= 0; i--, to--', 'for (i = 510; i > 0; i--, to--')),
    'TsutomuChain_Init': ('tsutomu/tsutomu_dragon.c', 0x801DFB08, 12, False, chain_init,
                          ('link[6].behind = 0', 'link[5].behind = 0')),
    'TsutomuDragon_Rise': ('tsutomu/tsutomu_dragon.c', 0x801DD100, 150, False, dragon_rise,
                           ('- g_TsutomuChain.angle[0].vz - 0x200)', '- g_TsutomuChain.angle[0].vz - 0x1FF)')),
    'TsutomuConfetti_Draw': ('tsutomu/tsutomu_sparks.c', 0x801DF528, 150, True, confetti_draw,
                             ('(pos->pad >> 3) << 3', '(pos->pad >> 2) << 3')),
    'TsutomuMesh_Init': ('tsutomu/tsutomu_scenery.c', 0x801E06A8, 150, False, mesh_init,
                         ('((y + x) & 1) * 3 + 9', '((y + x) & 1) * 3 + 8')),
    'TsutomuStage_DrawWall': ('tsutomu/tsutomu_scenery.c', 0x801E0C64, 300, True, draw_wall,
                              ('0x80 + k * 32', '0x80 + k * 31')),
}


# results that hold whatever was on the stack before, in retail too: the unused fourth half of a vector (the dragon's place;
# the places of the 64 sparks that KellySpark_Add copies), and the
# GTE's input vectors, because PointList_Project loads three points past the end of its list
UNSET_RAM = {'TsutomuDragon_Rise': [(CHAIN + 0x0A, CHAIN + 0x0C)],
             'KellyPuppet_Step': [(KELLY_SPARKS + 0x18 * k + 6, KELLY_SPARKS + 0x18 * k + 8) for k in range(64)]}
UNSET_GTE = {'TsutomuStage_DrawWall': ('v', 'vz')}


def compile_source(source, home, work):
    shared = H.addresses((SOURCES / 'shorty/shorty_stage.h').read_text(encoding='utf-8'))
    return H.compile_c(source, work, defines=(f'-I{home}',), extra_symbols=shared)


def folder(name):
    return ROUTINES[name][0].split('/')[0]


def run_scene(stage, bios):
    """The stage as the retail code installed it, and three frames of it."""
    scene = H.Scene(*STAGES[stage], bios=bios)
    scene.camera()
    snaps = []
    for _ in range(3):
        scene.frame()
        snaps.append((bytes(scene.ram), dict(H.get_gte(scene.machine.gte))))
    if stage == 'kelly':                # the paper man's dances, from the moment he is painted on the street
        for picture in range(1500):
            scene.frame_setup()
            scene.call(PUPPET_STEP)
            if picture % PUPPET_WAIT == 0:
                snaps.append((bytes(scene.ram), dict(H.get_gte(scene.machine.gte))))
    return scene, snaps


def check(name, scene, snaps, compiled, states):
    """(None or the first difference, how many states drew something)"""
    _source, entry, _states, draws, make, _fault = ROUTINES[name]
    blob, syms = compiled
    reference = H.Machine(scene.ram, scene.code_ranges, H.FRAME_STUBS)
    candidate = H.Machine(scene.ram, scene.code_ranges + [(H.BLOB, H.BLOB + len(blob))], H.FRAME_STUBS)
    mask, rng, drew = H.mask_for(len(blob)), random.Random(20270101 ^ entry), 0
    for lo, hi in UNSET_RAM.get(name, ()):
        mask[lo & 0x1FFFFF:hi & 0x1FFFFF] = False
    for i in range(states):
        snap, gte = snaps[i % len(snaps)]
        ram = bytearray(snap)
        args, gte = make(rng, ram, gte)
        other = bytearray(ram)
        other[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
        seed = rng.randrange(1 << 30)
        x = reference.run(bytes(ram), entry, args, gte=gte, rets={'rand': H.RandSeq(seed)})
        y = candidate.run(bytes(other), syms[name], args, gte=gte, rets={'rand': H.RandSeq(seed)})
        for key in UNSET_GTE.get(name, ()):
            del x['gte'][key], y['gte'][key]
        problem = H.compare(x, y, mask, 0 if name.startswith('Bio') else 32)     # all of Bi-O's are void
        if problem:
            return f'state {i}: {problem[:300]}', drew
        drew += H.u32(x['ram'], H.G_PRIM_NEXT) != H.u32(ram, H.G_PRIM_NEXT)
    if draws and drew <= states // 4:
        return f'only {drew} of {states} states drew anything', drew
    return None, drew


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, help='states for each routine instead of its own number')
    ap.add_argument('--stage', choices=sorted(STAGES), action='append', help='only this stage')
    ap.add_argument('--only', choices=sorted(ROUTINES), action='append')
    ap.add_argument('--mutants', action='store_true', help='check that one deliberate fault in each routine is caught')
    opts = ap.parse_args()
    if opts.states is not None and opts.states <= 0:
        ap.error('--states must be positive')
    names, failed, built = opts.only or [n for n in ROUTINES if folder(n) in (opts.stage or STAGES)], 0, {}
    with tempfile.TemporaryDirectory(prefix='stage_near_miss_') as work:
        work = Path(work)
        (work / 'memset.c').write_text(BIOS_MEMSET)
        bios, _ = H.compile_c(work / 'memset.c', work / 'bios', base=0x80000000 + H.BIOS_A0, end=H.RET)
        scenes = {stage: run_scene(stage, bios) for stage in dict.fromkeys(map(folder, names))}
        for name in names:
            scene, snaps = scenes[folder(name)]
            source, entry, states, _draws, _make, (old, new) = ROUTINES[name]
            source, states = SOURCES / source, opts.states or states
            if opts.mutants:
                text = source.read_text(encoding='utf-8')
                assert text.count(old) == 1, f'{name}: {text.count(old)} places for the fault'
                mutated = work / name / source.name
                mutated.parent.mkdir()
                for header in source.parent.glob('*.h'):
                    (mutated.parent / header.name).write_bytes(header.read_bytes())
                mutated.write_text(text.replace(old, new), encoding='utf-8')
                problem, _ = check(name, scene, snaps, compile_source(mutated, source.parent, work / name / 'o'), states)
                print(f'{name:22} fault ' + (f'caught: {problem}' if problem else 'SURVIVED'))
                failed += not problem
                continue
            if source not in built:
                built[source] = compile_source(source, source.parent, work / source.stem)
            problem, drew = check(name, scene, snaps, built[source], states)
            print(f'{name:22} {entry:08X} ' + (f'FAIL {problem}' if problem else f'pass: {states} states equal to retail')
                  + (f' ({drew} drew)' if drew else ''))
            failed += problem is not None
    print(f'{len(names) - failed} of {len(names)} ' + ('faults caught' if opts.mutants else 'routines equal to retail'))
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
