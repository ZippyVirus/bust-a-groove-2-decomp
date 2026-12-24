"""Behaviour proof of Comet's four billboard routines (src/stage_overlays_retail/comet/) against retail.

The retail executable installs and runs Comet's stage (tools/stage_decomp_harness.py Scene, BUST2.BIN entry 233);
each state then varies the arguments, the frame step and the camera, and runs the retail routine and the C.

    python tools/comet_billboard_diff.py [--states N]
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

SOURCE = H.ROOT / 'src/stage_overlays_retail/comet/comet_billboard.c'
FREE = d.FREE
ROUTINES = {'CometBillboard_Base': (0x801DFD2C, 'base'), 'CometBillboard_Turned': (0x801E0744, 'turned'),
            'CometBillboard_TurnedCam': (0x801E28A0, 'turned'), 'CometBillboard_BaseH': (0x801E2D68, 'baseh')}


def args_for(rng, ram, kind):
    for k in range(3):
        struct.pack_into('<h', ram, (FREE + 2 * k) & 0x1FFFFF, rng.randrange(-3000, 3000))
    colour = [rng.randrange(256) for _ in range(3)]
    tex = [rng.randrange(256), rng.randrange(256), rng.randrange(0x10000), rng.randrange(1, 64), rng.randrange(1, 64),
           rng.randrange(0x10000)]
    scale = rng.choice([0x50, 0x94, 0x100, 0x200])
    semi = rng.choice([0, 1, 2, 3])
    ot = H.OT + 4 * rng.choice([0, 0x140, 0x180, 0x200])
    second = {'base': [rng.choice([0x50, 0x94, 0x200])], 'turned': [rng.choice([0, 0x200, 0x400, rng.randrange(0x10000)])]}
    return tuple(colour + [FREE] + tex + [scale] + second.get(kind, []) + [semi, ot])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=150)
    states = ap.parse_args().states
    if states <= 0:
        ap.error('--states must be positive')
    scene = H.Scene(233, 2, 8)                 # kind 2; its model is package child 8
    scene.camera()
    snaps = []
    for _ in range(3):
        scene.frame()
        snaps.append((bytes(scene.ram), {k: list(v) if isinstance(v, list) else v for k, v in scene.gte.items()}))
    with tempfile.TemporaryDirectory(prefix='comet_billboard_') as work:
        blob, syms = H.compile_c(SOURCE, Path(work))
    reference = H.Machine(scene.ram, scene.code_ranges, H.FRAME_STUBS)
    candidate = H.Machine(scene.ram, scene.code_ranges + [(H.BLOB, H.BLOB + len(blob))], H.FRAME_STUBS)
    mask, failed = H.mask_for(len(blob)), 0
    for name, (entry, kind) in ROUTINES.items():
        rng, problem, drew = random.Random(20261210 ^ entry), None, 0
        for i in range(states):
            snap, gte = snaps[i % len(snaps)]
            ram = bytearray(snap)
            struct.pack_into('<I', ram, H.G_FRAME_STEP & 0x1FFFFF, rng.choice([1, 2]))
            args = args_for(rng, ram, kind)
            if rng.random() < 0.85:            # mostly aim the camera near the point so quads are drawn
                gte = d.look_at(rng, ram, gte, [d.s16(ram, FREE + 2 * k) + rng.randrange(-300, 300) for k in range(3)])
            other = bytearray(ram)
            other[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
            seed = rng.randrange(1 << 30)
            x = reference.run(bytes(ram), entry, args, gte=gte, rets={'rand': H.RandSeq(seed)})
            y = candidate.run(bytes(other), syms[name], args, gte=gte, rets={'rand': H.RandSeq(seed)})
            problem = H.compare(x, y, mask, 0)
            if problem:
                problem = f'state {i}: {problem}'
                break
            drew += H.u32(x['ram'], H.G_PRIM_NEXT) != H.u32(ram, H.G_PRIM_NEXT)
        if problem is None and drew <= states // 4:
            problem = f'only {drew} of {states} states drew a quad'
        failed += problem is not None
        print(f'{name:28} {entry:08X} {"pass" if problem is None else "FAIL " + problem[:300]} (drew {drew})')
    print(f'{len(ROUTINES) - failed} of {len(ROUTINES)} routines equal to retail, {states} states each')
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
