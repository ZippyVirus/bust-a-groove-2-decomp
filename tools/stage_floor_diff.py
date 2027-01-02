"""Behaviour proof of the two hand-written floor helpers of Bi-O's, Comet's and Kelly's stages and of the ending TV studio.

..Floor_LightRow and ..Floor_ProjectRow are assembly in retail, so their C cannot give the same bytes. Both sides run on
the same random RAM and GTE state; RAM, saved registers and the whole GTE register file must agree. ..Floor_Draw and
..Floor_Init are byte-exact and need no such check. Shorty's copy is tested by shorty_stage_diff.py.

    python tools/stage_floor_diff.py [--stage bio|comet|kelly|tv_studio] [--states N] [--mutants]
"""
import argparse
import random
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stage_decomp_harness as H  # noqa: E402

SOURCES = H.ROOT / 'src/stage_overlays_retail'
# source, BUST2.BIN entry, (LightRow, ProjectRow, the first byte behind them), the normal (8 bytes) and the colour (4) LightRow
# loads, the loops' limit
STAGES = {
    'bio': ('bio/bio_floor.c', 231, 'BioFloor', (0x801E1D3C, 0x801E1DDC, 0x801E1F00), 0x801E2DEC, 9),
    'comet': ('comet/comet_floor.c', 233, 'CometFloor', (0x801E33A8, 0x801E3410, 0x801E3508), 0x801E4438, 19),
    'kelly': ('kelly/kelly_floor.c', 236, 'KellyFloor', (0x801DB248, 0x801DB2CC, 0x801DB3E4), 0x801E6964, 11),
    'tv_studio': ('tv_studio/tv_studio_floor.c', 245, 'StudioFloor', (0x801E026C, 0x801E02D4, 0x801E03CC), 0x801E83EC, 31),
}
DATA = 0x801D0000                       # free RAM for the arrays


def mutants(limit):
    return [
        ('last light', f'for (n = 0; n < {limit}; n += 3) {{', f'for (n = 0; n < {limit - 3}; n += 3) {{'),
        ('last point', f'more = n < {limit};', f'more = n < {limit - 3};'),
        ('depth register', 'gte_swc2(19, sz - 1);\n        gte_swc2(8', 'gte_swc2(18, sz - 1);\n        gte_swc2(8'),
    ]


def light_row(rng, ram, normal):
    for k in range(40):
        H.p32(ram, DATA + 4 * k, rng.randrange(0x1001))
    ram[normal & 0x1FFFFF:(normal & 0x1FFFFF) + 12] = rng.randbytes(12)
    return DATA, DATA + 0x200


def project_row(rng, ram, _normal):
    ram[DATA & 0x1FFFFF:(DATA & 0x1FFFFF) + 80] = b''.join(
        (rng.randrange(-0x2000, 0x2000) & 0xFFFF).to_bytes(2, 'little') for _ in range(40))
    return rng.randrange(-0x2000, 0x2000) & 0xFFFFFFFF, DATA, DATA + 0x200, DATA + 0x400, DATA + 0x600


def random_gte(rng):
    """A plausible camera and light: rotation-sized matrices, a translation in front of the screen, H = 512."""
    gte = H.GTEStage()
    for i in range(31):
        gte.ctc2(i, rng.getrandbits(32) & 0x0FFF0FFF)
    for i in (5, 6):
        gte.ctc2(i, rng.randrange(-0x800, 0x800) & 0xFFFFFFFF)
    gte.ctc2(7, rng.randrange(0x1000, 0x6000))
    for i, value in ((24, 256 << 16), (25, 120 << 16), (26, 512)):
        gte.ctc2(i, value)
    return H.get_gte(gte)


def check(base, stage, source, states, quiet=False):
    """None when both helpers agree on every state, else the first difference."""
    shared = H.addresses((SOURCES / 'shorty/shorty_stage.h').read_text(encoding='utf-8'))
    home, _entry, prefix, (light, project, end), normal, _limit = STAGES[stage]
    with tempfile.TemporaryDirectory(prefix='stage_floor_') as work:
        blob, syms = H.compile_c(source, Path(work), defines=(f'-I{(SOURCES / home).parent}',), extra_symbols=shared)
    image = bytearray(base)
    image[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
    machine = H.Machine(bytes(image), [(light, end), (H.BLOB, H.BLOB + len(blob))])
    mask = H.mask_for(len(blob))
    for name, entry, make in ((prefix + '_LightRow', light, light_row), (prefix + '_ProjectRow', project, project_row)):
        rng = random.Random(20270101 + entry)
        for i in range(states):
            ram = bytearray(image)
            args, gte = make(rng, ram, normal), random_gte(rng)
            x = machine.run(bytes(ram), entry, args, gte=gte)
            y = machine.run(bytes(ram), syms[name], args, gte=gte)
            problem = H.compare(x, y, mask, 0)
            if problem:
                return f'{name} {entry:08X} FAIL state {i}: {problem[:300]}'
        if not quiet:
            print(f'{name} {entry:08X} pass: {states} states equal to retail')
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=150)
    ap.add_argument('--mutants', action='store_true', help='check that one deliberate change at a time is caught')
    ap.add_argument('--stage', choices=sorted(STAGES), action='append', help='only this stage')
    opts = ap.parse_args()
    return max([run(stage, opts) for stage in opts.stage or sorted(STAGES)])


def run(stage, opts):
    home, entry, _prefix, _code, _normal, limit = STAGES[stage]
    source = SOURCES / home
    base = H.ram_image()
    code = H.dbi_code(H.resolve(H.bust(), [entry, 0]))
    base[H.STAGE_BASE & 0x1FFFFF:(H.STAGE_BASE & 0x1FFFFF) + len(code)] = code
    if not opts.mutants:
        problem = check(base, stage, source, opts.states)
        if problem:
            print(problem)
        return 1 if problem else 0
    text, missed = source.read_text(encoding='utf-8'), 0
    for label, old, new in mutants(limit):
        assert text.count(old) == 1, f'mutant {label!r}: {text.count(old)} matches'
        with tempfile.TemporaryDirectory(prefix='stage_floor_mutant_') as work:
            for header in source.parent.glob('*.h'):
                (Path(work) / header.name).write_bytes(header.read_bytes())
            mutated = Path(work) / source.name
            mutated.write_text(text.replace(old, new), encoding='utf-8')
            hit = check(base, stage, mutated, opts.states, quiet=True)
        print(f'{stage}: mutant {label} ' + (f'caught: {hit}' if hit else 'SURVIVED'))
        missed += not hit
    return 1 if missed else 0


if __name__ == '__main__':
    sys.exit(main())
