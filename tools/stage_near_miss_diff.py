"""Behaviour proof of the stage routines whose C does not give retail's exact bytes yet (NONMATCHING in their source).

The retail executable installs and runs the stage (tools/stage_decomp_harness.py Scene); each state then varies what the
routine reads, and retail's routine and the C run from the same memory. They must agree on RAM, on the calls to the sound
and rand, on the return value, on the saved registers and on the GTE. The floor helpers that are assembly in retail have
their own check, stage_floor_diff.py.

    python tools/stage_near_miss_diff.py [--states N] [--only NAME] [--mutants]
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
ENTRY, KIND, MODEL_CHILD = 244, 3, 8    # Tsutomu's stage in BUST2.BIN; its number in the game; its model in the package
NODES, OBJECTS = 54, 13
DRAGON, CHAIN = 0x801E322C, 0x801E3804
CONFETTI, CONFETTI_WAY, WIND = 0x801E2404, 0x801E2804, 0x801E3204
MATCH_FRAMES = 0x8006EE80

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


# routine: (source, retail address, states, must it draw, the state maker, one deliberate fault)
ROUTINES = {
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


# results that hold whatever was on the stack before, in retail too: the unused fourth half of the dragon's place, and the
# GTE's input vectors, because PointList_Project loads three points past the end of its list
UNSET_RAM = {'TsutomuDragon_Rise': [(CHAIN + 0x0A, CHAIN + 0x0C)]}
UNSET_GTE = {'TsutomuStage_DrawWall': ('v', 'vz')}


def compile_source(source, home, work):
    shared = H.addresses((SOURCES / 'shorty/shorty_stage.h').read_text(encoding='utf-8'))
    return H.compile_c(source, work, defines=(f'-I{home}',), extra_symbols=shared)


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
        problem = H.compare(x, y, mask)
        if problem:
            return f'state {i}: {problem[:300]}', drew
        drew += H.u32(x['ram'], H.G_PRIM_NEXT) != H.u32(ram, H.G_PRIM_NEXT)
    if draws and drew <= states // 4:
        return f'only {drew} of {states} states drew anything', drew
    return None, drew


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, help='states for each routine instead of its own number')
    ap.add_argument('--only', choices=sorted(ROUTINES), action='append')
    ap.add_argument('--mutants', action='store_true', help='check that one deliberate fault in each routine is caught')
    opts = ap.parse_args()
    if opts.states is not None and opts.states <= 0:
        ap.error('--states must be positive')
    names, failed, built = opts.only or list(ROUTINES), 0, {}
    with tempfile.TemporaryDirectory(prefix='stage_near_miss_') as work:
        work = Path(work)
        (work / 'memset.c').write_text(BIOS_MEMSET)
        bios, _ = H.compile_c(work / 'memset.c', work / 'bios', base=0x80000000 + H.BIOS_A0, end=H.RET)
        scene = H.Scene(ENTRY, KIND, MODEL_CHILD, bios=bios)
        scene.camera()
        snaps = []
        for _ in range(3):
            scene.frame()
            snaps.append((bytes(scene.ram), dict(H.get_gte(scene.machine.gte))))
        for name in names:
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
