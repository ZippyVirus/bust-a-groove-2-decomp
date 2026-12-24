"""Behaviour proof of an overlay's C against the retail bytes (the method of tools/main_exe_diff.py, with the
overlay loaded at 8008F6C0 instead of Game Flow).

    python tools/overlay_diff.py character_select [--units A,B] [--states N]

Units come from tools/<component>_units/*.py. Exit code 1 on any difference. This is synthetic behaviour evidence:
generated states and stubbed calls, not captured game states and not a byte match.
"""
import argparse
import gc
from pathlib import Path
import subprocess
import sys
import tempfile

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import main_exe_diff as m  # noqa: E402

COMPONENTS = {'character_select': 5, 'title': 2, 'endings': 3}          # BUST2.BIN entry


def overlay_image(entry):
    """2 MB of RAM with the retail executable and BUST2.BIN entry `entry` loaded at 8008F6C0."""
    archive = m.project_file('extracted/USA/BUST2.BIN').read_bytes()
    offset, size = m.table(archive)[entry]
    overlay = archive[offset:offset + size]
    if overlay[:4] == b'BPE_':
        overlay = m.bpe.decompress(overlay)
    assert overlay[:4] == b'DBI_', f'BUST2.BIN entry {entry} is not a code overlay'
    ram = bytearray(0x200000)
    exe = m.executable()
    ram[0x10000:0x10000 + len(exe)] = exe
    base = m.GF_BASE & 0x1FFFFF
    ram[base:base + len(overlay) - 12] = overlay[12:]
    return ram


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('component', choices=sorted(COMPONENTS))
    ap.add_argument('--states', type=int, default=300)
    ap.add_argument('--units', default='', help='comma-separated unit names (default: all)')
    a = ap.parse_args()
    if a.states <= 0:
        ap.error('--states must be positive')
    m.UNIT_DIR = TOOLS_DIR / f'{a.component}_units'
    units = m.load_units()
    only = set(filter(None, a.units.split(',')))
    unknown = only - {u['name'] for u in units}
    if unknown:
        ap.error(f'unknown units: {", ".join(sorted(unknown))}')
    units = [u for u in units if not only or u['name'] in only]
    if not units:
        ap.error('no units found')
    image, failed = overlay_image(COMPONENTS[a.component]), 0
    with tempfile.TemporaryDirectory(prefix='overlay_diff_') as work:
        for u in units:
            try:
                problem = m.run_unit(u, a.states, Path(work), image)
            except (RuntimeError, SystemExit, KeyError, subprocess.CalledProcessError) as ex:
                problem = f'error: {ex}'
            failed += problem is not None
            gc.collect()
            print(f'{u["name"]:32} {u["entry"]:08X} {"pass" if problem is None else "FAIL " + problem[:700]}',
                  flush=True)
    print(f'{len(units) - failed} of {len(units)} units passed, {a.states} states each')
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
