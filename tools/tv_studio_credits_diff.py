"""Behaviour proof of the credits routine of the ending TV studio (src/stage_overlays_retail/tv_studio/) against retail.

Stage12_DrawCredits runs from the untouched overlay (BUST2.BIN entry 245 item 0) and from the C on the same RAM: over
the whole staff roll, then over random lines. Every RAM byte outside the stack and the return value must agree.

    python tools/tv_studio_credits_diff.py [--states N]
"""
import argparse
import random
import struct
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stage_decomp_harness as H  # noqa: E402

SOURCE = H.ROOT / 'src/stage_overlays_retail/tv_studio/tv_studio_credits.c'
NAME, ENTRY, LINES, LEFT = 'Stage12_DrawCredits', 0x801E08C4, 0x801E85D8, 0x44
OT_POINTER, SPRITES, FREE = 0x8006EE74, 0x80099956, 0x801D0000
LETTERS = b"AAVWTCGYRO++ !&'(),-./0123456789?BDEFHIJKLMNPQSUXZ\xb1"


def image():
    """RAM with the executable, the overlay, an empty ordering table and a made-up font and logo record."""
    ram = H.ram_image()
    code = H.dbi_code(H.resolve(H.bust(), [245, 0]))
    ram[H.STAGE_BASE & 0x1FFFFF:(H.STAGE_BASE & 0x1FFFFF) + len(code)] = code
    ram += bytes(0x1000)
    H.p32(ram, H.G_PRIM_NEXT, H.PRIMS)
    H.p32(ram, OT_POINTER, H.OT)
    H.p32(ram, H.OT + 12, 0x00FFFFFF)
    struct.pack_into('<BBhhHH', ram, SPRITES & 0x1FFFFF, 0, 0x80, 128, 60, 0x7A00, 0x001E)
    struct.pack_into('<BBhhHH', ram, (SPRITES + 0x30) & 0x1FFFFF, 16, 32, 100, 40, 0x7A40, 0x001F)
    return ram


def states(ram, count):
    """(ram, first line, left, scroll): the whole roll, then `count` random lines."""
    for scroll in range(240, -4700, -37):
        yield ram, LINES, LEFT, scroll
    rng = random.Random(20261230)
    for _ in range(count):
        other, y = bytearray(ram), rng.randrange(5000)
        text = bytes(rng.choice(LETTERS) for _ in range(rng.randrange(1, 40)))
        struct.pack_into('<hHhhI12x', other, FREE & 0x1FFFFF, rng.randrange(-50, 200), y, rng.randrange(4), 0, FREE + 64)
        at = (FREE + 64) & 0x1FFFFF
        other[at:at + len(text) + 1] = text + b'\0'
        yield other, FREE, rng.randrange(100), rng.randrange(-200, 450) - y


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=150)
    count = ap.parse_args().states
    if count <= 0:
        ap.error('--states must be positive')
    base = image()
    with tempfile.TemporaryDirectory(prefix='tv_studio_credits_') as work:
        blob, syms = H.compile_c(SOURCE, Path(work))
    machine, mask, drew, total = H.Machine(bytes(base), [], {}), H.mask_for(len(blob)), 0, 0
    for ram, line, left, scroll in states(base, count):
        args = (line, left, scroll & 0xFFFFFFFF)
        other = bytearray(ram)
        other[H.BLOB & 0x1FFFFF:(H.BLOB & 0x1FFFFF) + len(blob)] = blob
        x = machine.run(bytes(ram), ENTRY, args)
        y = machine.run(bytes(other), syms[NAME], args)
        problem = H.compare(x, y, mask, 32)
        if problem:
            print(f'{NAME} {ENTRY:08X} FAIL state {total}, scroll {scroll}: {problem[:300]}')
            return 1
        total += 1
        drew += H.u32(x['ram'], H.G_PRIM_NEXT) != H.PRIMS
    if drew <= total // 2:
        print(f'{NAME} {ENTRY:08X} FAIL only {drew} of {total} states drew a letter')
        return 1
    print(f'{NAME} {ENTRY:08X} pass: {total} states equal to retail, {drew} drew letters')
    return 0


if __name__ == '__main__':
    sys.exit(main())
