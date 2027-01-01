"""Behaviour proof of the ending TV studio stage routines (src/stage_overlays_retail/tv_studio/tv_studio_stage.c).

Each of the 13 routines runs from the untouched retail overlay (BUST2.BIN entry 245 item 0, loaded at 801DB1B8) and
from the compiled C on identical random RAM states. External calls and drawing helpers are stubbed so both sides
must make the same calls with the same arguments in the same order, keep the stack inside 801FC000..80200000, return
the same value, and leave every RAM byte outside the stack, compiled code, and stub slots identical.

    python tools/tv_studio_stage_diff.py [--states N] [--mutants]
"""
import argparse
import random
import struct
import sys
import tempfile
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stage_decomp_harness as H  # noqa: E402

SOURCE = H.ROOT / 'src/stage_overlays_retail/tv_studio/tv_studio_stage.c'
REAL_STACK = (0x801FC000, 0x80200000)

G_STAGE_OBJECT = 0x8008A2C8
G_STAGE_SPRITES = 0x80055EA4
G_BEAT_FIRST = 0x8005FBCC
G_BEAT_NOW = 0x8005FBDA
G_BEAT_RUNNING = 0x8005FBF6
G_FRAME_STEP = 0x8006EE8C
G_FRAME_COUNT = 0x8006EE78

G_LIGHT_TARGET_PARAM = 0x80060710
G_LIGHT_TARGET_MATRIX = 0x80060758
G_LIGHT_TIME_A = 0x800607B8
G_LIGHT_TIME_B = 0x800607C8
G_LIGHT_TARGET_COLOUR = 0x800607D8
G_LIGHT_TIME_C = 0x800607E8
G_LIGHT_ELAPSED_A = 0x800608A0
G_LIGHT_ELAPSED_B = 0x800608B0
G_LIGHT_ELAPSED_C = 0x800608D0

G_STUDIO_LIGHT_START = 0x801E7890
G_STUDIO_LIGHT_DANCE = 0x801E7944
G_STUDIO_LIGHT_DARK = 0x801E79F8
G_STUDIO_LIGHT_SHOW = 0x801E7AAC
G_STUDIO_SHOW = 0x801E7CDC
G_STUDIO = 0x801E8EB4
STUDIO_SIZE = 0x65C
G_CREDITS_TIME = 0x801E9514
G_CREDITS_PHASE = 0x801E9518
G_CREDITS_HOLD = 0x801E951C

# Free RAM for the fake stage record and a random LightPreset argument.
STAGE_REC = 0x801D0000
NODE_BIAS = 0x801D0100
NODE_SHOWN = 0x801D0200
NODES = 0x801D0400
CRANE_HEIGHT = NODES + 0x558
PRESET_BUF = 0x801D1000
PRESET_SIZE = 0xB4

STUBS = {
    0x8004B5DC: 'rand',
    0x800482F4: 'MoveImage',
    0x80022D48: 'Light_Update',
    0x80023504: 'Light_SetStageLights',
    0x801DE970: 'Studio_AudiencePose1',
    0x801DEB24: 'Studio_AudiencePose2',
    0x801DEBE8: 'Studio_AudiencePose3',
    0x801DE2A4: 'Studio_DrawLamps',
    0x801DE4D0: 'Studio_DrawBulbs',
    0x801DECD8: 'Studio_DrawPerson',
    0x801DF948: 'Studio_DrawCone',
    0x801E08C4: 'Stage12_DrawCredits',
}

H.STUB_ARGS.update({
    'Light_SetStageLights': ('v', 'v', 'v'),
    'Studio_AudiencePose1': (),
    'Studio_AudiencePose2': (),
    'Studio_AudiencePose3': (),
    'Studio_DrawLamps': (),
    'Studio_DrawBulbs': (),
    'Studio_DrawPerson': ('v', 6, 12, 'v', 6, 6),
    'Studio_DrawCone': (12, 6, 3, 'v'),
    'Stage12_DrawCredits': ('v', 'v', 'v'),
})

ROUTINES = [
    ('Studio_Command', 0x801DD8E0, 0),
    ('Studio_SetLight', 0x801DDBE8, 0),
    ('Studio_Update', 0x801DDDD4, 0),
    ('Studio_PreDraw', 0x801DDDF4, 0),
    ('Studio_PostDraw', 0x801DDDFC, 0),
    ('Studio_Init', 0x801DDFF0, 32),
    ('Studio_ResetState', 0x801DE1B4, 0),
    ('Studio_StepCrane', 0x801DE878, 0),
    ('Studio_ResetAudience', 0x801DE940, 0),
    ('Studio_DrawAudienceFront', 0x801DF470, 0),
    ('Studio_SetPalette', 0x801E0860, 0),
    ('Stage12_CreditsReset', 0x801E0EAC, 0),
    ('Stage12_CreditsUpdate', 0x801E0EC8, 0),
]

MUTANTS = [
    ('crane step', 'CRANE_HEIGHT += 0x10;', 'CRANE_HEIGHT += 0x11;'),
    ('beat mask', '((g_BeatNow - g_BeatFirst) & 7) == 0', '((g_BeatNow - g_BeatFirst) & 3) == 0'),
    ('credits hold', 'if (g_CreditsHold >= 480)', 'if (g_CreditsHold >= 481)'),
    ('palette row', 'set->clutY + 3', 'set->clutY + 4'),
    ('cone size', '0x352', '0x353'),
    ('bob limit', 'st->bob[i] >= 0x400', 'st->bob[i] > 0x400'),
    ('person turn', '-turn - 0x400', '-turn + 0x400'),
    ('head limit', 'st->head[i].swing.angle <= st->head[i].swing.start', 'st->head[i].swing.angle < st->head[i].swing.start - 1'),
    ('init node 42', 'g_StageObject->nodeBias[42] = 0x80;', 'g_StageObject->nodeBias[42] = 0x81;'),
    ('bright palette', 'Studio_SetPalette(5);', 'Studio_SetPalette(4);'),
]


def mask_for(blob_len):
    """Compare all RAM except the real stack (801FC000..80200000), compiled blob, and stub slots."""
    m = np.ones(0x201000, dtype=bool)
    for lo, hi in (REAL_STACK, (H.BLOB, H.BLOB + max(blob_len, 0x1000)), (H.SLOTS, H.SLOTS + 0x400)):
        m[lo & 0x1FFFFF:(lo & 0x1FFFFF) + (hi - lo)] = False
    return m


def image():
    """RAM with the executable, the TV studio overlay, and stage record pointers."""
    ram = H.ram_image()
    code = H.dbi_code(H.resolve(H.bust(), [245, 0]))
    assert H.STAGE_BASE + len(code) <= REAL_STACK[0], 'overlay overlaps stack'
    ram[H.STAGE_BASE & 0x1FFFFF:(H.STAGE_BASE & 0x1FFFFF) + len(code)] = code
    ram += bytes(0x1000)
    H.p32(ram, G_STAGE_OBJECT, STAGE_REC)
    H.p32(ram, STAGE_REC + 0x10, NODE_BIAS)
    H.p32(ram, STAGE_REC + 0x14, NODE_SHOWN)
    H.p32(ram, STAGE_REC + 0x28, NODES)
    return ram


def watch_stack(machine):
    """Record the lowest and highest sp seen while a routine runs."""
    bounds = [H.SP, H.SP]

    def on_code(uc, a, size, _):
        sp = uc.reg_read(H.R.UC_MIPS_REG_SP)
        if sp < bounds[0]:
            bounds[0] = sp
        if sp > bounds[1]:
            bounds[1] = sp

    machine.uc.hook_add(H.UC_HOOK_CODE, on_code)
    return bounds


def fill_random(ram, addr, size, rng):
    off = addr & 0x1FFFFF
    ram[off:off + size] = rng.randbytes(size)


def random_state(base, rng):
    """Copy `base` and randomise the overlay, stage record, beat, sprite, light, and credits state."""
    ram = bytearray(base)
    node_count = rng.randint(43, 60)
    ram[(STAGE_REC + 2) & 0x1FFFFF] = node_count
    fill_random(ram, NODE_BIAS, 60 * 2, rng)
    fill_random(ram, NODE_SHOWN, 60, rng)

    fill_random(ram, G_STUDIO, STUDIO_SIZE, rng)
    crane = rng.randrange(4)
    rest = rng.randint(-0x4000, 0x4000)
    mode = rng.randrange(4)
    if mode == 0:
        height = rest + 0x400 - rng.choice([1, 8, 0x10, 0x11, 0x80, 0x400])
    elif mode == 1:
        height = rest + 0x400
    elif mode == 2:
        height = rest + 0x400 + rng.choice([1, 0x10, 0x80, 0x400])
    else:
        height = rest + rng.randint(-0x200, 0x600)
    struct.pack_into('<B3xi4h', ram, G_STUDIO & 0x1FFFFF, crane, rest,
                     rng.randrange(4), rng.randrange(2), rng.randrange(2), rng.randrange(3))
    struct.pack_into('<i', ram, CRANE_HEIGHT & 0x1FFFFF, height)
    # The people: angles and heights close to their limits. Their own generator, seeded from the state, leaves the
    # sequence of the other routines' states as it was.
    people = random.Random(bytes(ram[G_STUDIO & 0x1FFFFF:(G_STUDIO & 0x1FFFFF) + STUDIO_SIZE]))
    for i in range(50):
        at = G_STUDIO & 0x1FFFFF
        ram[at + 0x4E + i] = people.choice([0, 0, 1, people.randrange(256)])
        ram[at + 0xB2 + i] = people.randrange(2)
        struct.pack_into('<h', ram, at + 0xE4 + 2 * i, people.randint(0, 0x400) & ~0x3F)
        struct.pack_into('<h', ram, at + 0x148 + 2 * i, people.randrange(3))
        for swing in (0x1AC, 0x404):
            angle = people.randint(-0x300, 0x300)
            struct.pack_into('<6h', ram, at + swing + 12 * i, people.randrange(3), people.randrange(2), angle,
                             people.randint(-0x40, 0x40), angle + people.randint(-0x40, 0x40), angle + people.randint(-0x40, 0x40))
    struct.pack_into('<i', ram, G_FRAME_COUNT & 0x1FFFFF, people.getrandbits(31))

    struct.pack_into('<b', ram, G_STUDIO_SHOW & 0x1FFFFF, rng.randint(-1, 2))
    ram[G_BEAT_RUNNING & 0x1FFFFF] = rng.randrange(2)
    first = rng.randint(-100, 500)
    beat_kind = rng.randrange(4)
    if beat_kind == 0:
        now = first + 8 * rng.randint(0, 16)
    elif beat_kind == 1:
        now = first + 8 * rng.randint(0, 16) + rng.choice([1, 2, 3, 4, 4, 5, 6, 7])
    elif beat_kind == 2:
        now = first - rng.randint(1, 32)
    else:
        now = rng.randint(-100, 500)
    struct.pack_into('<h', ram, G_BEAT_FIRST & 0x1FFFFF, first)
    struct.pack_into('<h', ram, G_BEAT_NOW & 0x1FFFFF, now)
    struct.pack_into('<i', ram, G_FRAME_STEP & 0x1FFFFF, rng.randint(1, 4))

    time_kind = rng.randrange(4)
    if time_kind == 0:
        credits_time = 0x24A0 + rng.randint(-8, 8)
    elif time_kind == 1:
        credits_time = 0x25CC + rng.randint(-8, 8)
    else:
        credits_time = rng.randint(-200, 0x3000)
    credits_phase = rng.randrange(4)
    credits_hold = 480 + rng.randint(-8, 8) if rng.randrange(2) else rng.randint(-20, 600)
    struct.pack_into('<3i', ram, G_CREDITS_TIME & 0x1FFFFF, credits_time, credits_phase, credits_hold)

    for idx in (0, 2):
        rec = G_STAGE_SPRITES + idx * 0x30
        fill_random(ram, rec, 0x30, rng)
        struct.pack_into('<2h', ram, (rec + 0x20) & 0x1FFFFF, rng.randint(0, 1023), rng.randint(0, 511))

    fill_random(ram, G_LIGHT_TARGET_PARAM, 0x48, rng)
    fill_random(ram, G_LIGHT_TARGET_MATRIX, 0x60, rng)
    fill_random(ram, G_LIGHT_TIME_A, 12, rng)
    fill_random(ram, G_LIGHT_TIME_B, 12, rng)
    fill_random(ram, G_LIGHT_TARGET_COLOUR, 12, rng)
    fill_random(ram, G_LIGHT_TIME_C, 12, rng)
    fill_random(ram, G_LIGHT_ELAPSED_A, 12, rng)
    fill_random(ram, G_LIGHT_ELAPSED_B, 12, rng)
    fill_random(ram, G_LIGHT_ELAPSED_C, 12, rng)
    return ram


def args_for(name, index, ram, rng):
    """Build the call arguments for one state of `name`."""
    if name == 'Studio_Command':
        if index < 15:
            cmd = index - 1
        else:
            cmd = rng.randint(-2, 15)
        return (cmd & 0xFFFFFFFF,)
    if name == 'Studio_SetLight':
        fill_random(ram, PRESET_BUF, PRESET_SIZE, rng)
        preset = rng.choice([PRESET_BUF, G_STUDIO_LIGHT_START, G_STUDIO_LIGHT_DANCE,
                             G_STUDIO_LIGHT_DARK, G_STUDIO_LIGHT_SHOW])
        timings = tuple(rng.randint(-100, 300) & 0xFFFFFFFF for _ in range(6))
        return (preset,) + timings
    if name == 'Studio_Init':
        return (rng.randint(-0x7FFFFFFF, 0x7FFFFFFF) & 0xFFFFFFFF,)
    if name == 'Studio_ResetState':
        return (G_STUDIO,)
    if name == 'Studio_SetPalette':
        return (rng.randint(-4, 12) & 0xFFFFFFFF,)
    return ()


def check_one(base, blob, syms, count, quiet=False):
    """Run all 13 routines against retail. Return a failure message string or None on full pass."""
    machine = H.Machine(bytes(base), [], STUBS)
    bounds = watch_stack(machine)
    mask = mask_for(len(blob))
    for name, entry, ret_bits in ROUTINES:
        rng = random.Random(20261229 + entry)
        for i in range(count):
            ram = random_state(base, rng)
            args = args_for(name, i, ram, rng)
            other = bytearray(ram)
            other[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
            seed = rng.getrandbits(32)

            bounds[0] = bounds[1] = H.SP
            x = machine.run(bytes(ram), entry, args, rets={'rand': H.RandSeq(seed)})
            assert REAL_STACK[0] <= bounds[0] <= bounds[1] <= REAL_STACK[1], (
                f'{name} retail stack out of range: {bounds[0]:08X}..{bounds[1]:08X}'
            )

            bounds[0] = bounds[1] = H.SP
            y = machine.run(bytes(other), syms[name], args, rets={'rand': H.RandSeq(seed)})
            assert REAL_STACK[0] <= bounds[0] <= bounds[1] <= REAL_STACK[1], (
                f'{name} C stack out of range: {bounds[0]:08X}..{bounds[1]:08X}'
            )

            problem = H.compare(x, y, mask, ret_bits)
            if problem:
                return f'{name} {entry:08X} FAIL state {i}: {problem[:300]}'
        if not quiet:
            print(f'{name} {entry:08X} pass: {count} states equal to retail')
    return None


def compile_source(source):
    with tempfile.TemporaryDirectory(prefix='tv_studio_stage_') as work:
        return H.compile_c(source, Path(work), defines=(f'-I{SOURCE.parent}',))


def run_mutants(base, count):
    """Compile one deliberate change at a time and verify every mutant is caught."""
    text = SOURCE.read_text(encoding='utf-8')
    missed = []
    for label, old, new in MUTANTS:
        assert text.count(old) == 1, f'mutant {label!r}: expected 1 match for {old!r}, got {text.count(old)}'
        with tempfile.TemporaryDirectory(prefix='tv_studio_mutant_') as work:
            mutated = Path(work) / SOURCE.name
            mutated.write_text(text.replace(old, new, 1), encoding='utf-8')
            for header in SOURCE.parent.glob('*.h'):
                (Path(work) / header.name).write_bytes(header.read_bytes())
            blob, syms = H.compile_c(mutated, Path(work), defines=(f'-I{SOURCE.parent}',))
        hit = check_one(base, blob, syms, count, quiet=True)
        if hit:
            print(f'mutant {label} caught: {hit}')
        else:
            print(f'mutant {label} SURVIVED')
            missed.append(label)
    return 1 if missed else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=150)
    ap.add_argument('--mutants', action='store_true')
    opts = ap.parse_args()
    if opts.states <= 0:
        ap.error('--states must be positive')
    base = image()
    if opts.mutants:
        return run_mutants(base, opts.states)
    blob, syms = compile_source(SOURCE)
    problem = check_one(base, blob, syms, opts.states)
    if problem:
        print(problem)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
