"""Behaviour proof of the character overlays' C (src/character_overlays_retail/) against retail.

Every character's code overlay exists as separate copies (P1 at 801CC510, P2 at 801D3B64, two costumes). A unit in
tools/character_overlays_units/ names one routine of one copy; the same C is compiled with that copy's base
(-DOVL_BASE), and runs beside the copy's retail bytes under tools/main_exe_diff.py.

`undefined=[(address, bytes)]` in a unit names bytes whose value C does not define, such as a copied struct's unset pad:
retail stores what lay on its stack there. They are left out of the comparison, and the unit file says why.

    python tools/overlay_copies_diff.py [--units Heat_Setup_C1_P1,...] [--states N]
"""
import argparse
import gc
import importlib.util
import re
import subprocess
import sys
import tempfile
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
UNIT_DIR = TOOLS_DIR / 'character_overlays_units'
sys.path.insert(0, str(TOOLS_DIR))
sys.path.insert(0, str(UNIT_DIR))
import main_exe_diff as m  # noqa: E402
from _copies import COPIES, disc_name  # noqa: E402,F401


class Machine(m.Machine):
    """A side whose undefined bytes read as 0 in the result, and that compares the registers a state calls its `results`."""
    undefined = ()

    def run(self, state):
        out = super().run(state)
        for name in state.get('results', ()):
            out['calls'].append((name, self.uc.reg_read(getattr(m.R, f'UC_MIPS_REG_{name.upper()}'))))
        if self.undefined:
            out['ram'] = out['ram'].copy()
            for address, count in self.undefined:
                out['ram'][address & 0x1FFFFF:(address & 0x1FFFFF) + count] = 0
        return out


def compile_once(compile_unit):
    """`compile_unit`, with one compilation for all the units that use the same source, flags and base."""
    done = {}

    def compiled(src, work, cflags=(), ovl_base=None):
        key = Path(src), Path(src).read_bytes(), tuple(cflags), ovl_base
        if key not in done:
            done[key] = compile_unit(src, work, cflags, ovl_base)
        return done[key]
    return compiled


m.Machine, m.compile_unit = Machine, compile_once(m.compile_unit)


def run_unit(unit, states, work, archive, base):
    """None when the unit's routine behaves as its retail copy, else what differs."""
    image = bytearray(base)
    body, at = copy_code(archive, unit['overlay']), unit['ovl_base'] & 0x1FFFFF
    image[at:at + len(body)] = body
    Machine.undefined = unit.get('undefined', ())
    if 'run' in unit:                                     # a nested function: run the routine it is written in
        unit = dict(unit, entry=unit['run'][0], symbol=unit['run'][1])
    return m.run_unit(unit, states, work, image)


def load_units():
    """Every unit with a retail proof, its state bound (the sources' CE symbol pool is empty here)."""
    out = []
    for f in sorted(UNIT_DIR.glob('[!_]*.py')):
        spec = importlib.util.spec_from_file_location(f'character_overlays_units_{f.stem}', f)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        for u in mod.UNITS:
            if 'retail' not in u.get('modes', ('retail',)) or 'retail' in u.get('not_in', {}):
                continue
            if 'state_with_pool' in u:
                u = dict(u, state=lambda rng, fn=u['state_with_pool']: fn(rng, {}))
            out.append(u)
    return out


def copy_code(archive, name):
    """The code bytes of one overlay copy, without its 12-byte DBI header."""
    data = archive
    for index in COPIES[name]:
        if data[:4] == b'BPE_':
            data = m.bpe.decompress(data)
        offset, size = m.table(data)[index]
        data = data[offset:offset + size]
    if data[:4] == b'BPE_':
        data = m.bpe.decompress(data)
    assert data[:4] == b'DBI_', f'{name} is not a code overlay'
    return data[12:]


def whole_source(path):
    """The text of a character's overlay.c with the routines of ../shared/ in their places, under the character's names:
    its header says what OWN(GetActors) is called (`#define OWN(name) Strike_##name`)."""
    path = Path(path)
    text = re.sub(r'^#include "(\.\./shared/\w+\.c)"\n', lambda i: (path.parent / i[1]).read_text(encoding='utf-8'),
                  path.read_text(encoding='utf-8'), flags=re.M)
    for macro, prefix in shared_names(path.parent):
        text = re.sub(rf'\b{macro}\((\w+)\)', rf'{prefix}\1', text)
    return text


def shared_names(folder):
    """[(macro, prefix)]: what a character's header calls the routines of ../shared/."""
    header = (folder / f'{folder.name}.h').read_text(encoding='utf-8')
    return re.findall(r'^#define (\w+)\(name\) (\w+)##name$', header, re.M)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=200)
    ap.add_argument('--units', default='', help='comma-separated unit names (default: all)')
    a = ap.parse_args()
    if a.states <= 0:
        ap.error('--states must be positive')
    units = load_units()
    only = set(filter(None, a.units.split(',')))
    unknown = only - {u['name'] for u in units}
    if unknown:
        ap.error(f'unknown units: {", ".join(sorted(unknown))}')
    units = [u for u in units if not only or u['name'] in only]
    base, archive, failed = m.base_image(), m.project_file('extracted/USA/BUST2.BIN').read_bytes(), 0
    with tempfile.TemporaryDirectory(prefix='overlay_copies_diff_') as work:
        for u in units:
            try:
                problem = run_unit(u, a.states, Path(work), archive, base)
            except (RuntimeError, SystemExit, KeyError, IndexError, subprocess.CalledProcessError) as ex:
                problem = f'error: {ex!r}'
            failed += problem is not None
            gc.collect()
            print(f'{u["name"]:40} {u["entry"]:08X} {"pass" if problem is None else "FAIL " + problem[:300]}',
                  flush=True)
    print(f'{len(units) - failed} of {len(units)} units passed, {a.states} states each')
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
