"""Byte-match score of an overlay's C with the retail compiler (tools/main_exe_score.py, on an overlay).

Writes decomp/<component>/byte_match.csv; a source CC1PSX does not compile is reported and left out of it.

    python tools/overlay_score.py character_select
    python tools/overlay_score.py title --sources options.c     (keeps the other sources' rows)
    python tools/overlay_score.py character_overlays            (each function at the copy its ledger row names)
    python tools/overlay_score.py stage_overlays                (Shorty's stage, Comet's billboards, the credits)
"""
import argparse
import csv
import subprocess
import tempfile
from pathlib import Path

import main_exe_score as s
import match_report
import overlay_diff


def component_jobs(component, sources, ledger):
    """(source, ledger, RAM image, overlay base) for an overlay with one image."""
    image = overlay_diff.overlay_image(overlay_diff.COMPONENTS[component])
    src = s.ROOT / 'src' / f'{component}_retail'
    return [(source, ledger, image, None)
            for source in ([src / n for n in sources] if sources else sorted(src.glob('*.c')))]


def copy_jobs(ledger):
    """The same for the character overlays: each ledger function in the overlay copy at its ledger address."""
    import overlay_copies_diff as copies
    units = {}
    for u in copies.load_units():
        name = u.get('symbol', u['name'])
        if ledger.get(name, (0,))[0] == u['entry']:
            units.setdefault(name, u)
    base, archive = copies.m.base_image(), copies.m.project_file('extracted/USA/BUST2.BIN').read_bytes()
    jobs = []
    for name, u in sorted(units.items()):
        image = bytearray(base)
        body, at = copies.copy_code(archive, u['overlay']), u['ovl_base'] & 0x1FFFFF
        image[at:at + len(body)] = body
        jobs.append((u['source'], {name: ledger[name]}, image, u['ovl_base']))
    return jobs


def stage_jobs(ledger):
    """The same for the stage overlays with C here (BUST2.BIN entry, item 0, at 801DB1B8)."""
    import stage_decomp_harness as h
    jobs = []
    for folder, entry in (('shorty', 242), ('comet', 233), ('tv_studio', 245)):
        image, code = h.ram_image(), h.dbi_code(h.resolve(h.bust(), [entry, 0]))
        image[h.STAGE_BASE & 0x1FFFFF:(h.STAGE_BASE & 0x1FFFFF) + len(code)] = code
        jobs += [(source, ledger, image, None)
                 for source in sorted((s.ROOT / 'src/stage_overlays_retail' / folder).glob('*.c'))]
    return jobs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('component', choices=sorted([*overlay_diff.COMPONENTS, 'character_overlays', 'stage_overlays']))
    ap.add_argument('--sources', nargs='+', help='score only these files and keep the other rows')
    args = ap.parse_args()
    component = args.component
    s.EXE_BASE = overlay_diff.m.GF_BASE
    folder = s.ROOT / 'decomp' / component
    with (folder / 'retail_ledger.csv').open(encoding='utf-8', newline='') as f:
        ledger = {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)}
    rows, failed = [], []
    if component == 'character_overlays':
        jobs = copy_jobs(ledger)
    elif component == 'stage_overlays':
        jobs = stage_jobs(ledger)
    else:
        jobs = component_jobs(component, args.sources, ledger)
    with tempfile.TemporaryDirectory(prefix='overlay_score_') as work:
        for source, names, image, ovl_base in jobs:
            s.main_exe_diff.executable = lambda: bytes(image[s.EXE_BASE & 0x1FFFFF:])
            try:
                rows += s.score(source, names, Path(work), ovl_base)
            except (SystemExit, subprocess.CalledProcessError) as ex:
                failed.append(f'{source.name}: {str(ex)[:600]}')
    kept = match_report.merge_csv(folder / 'byte_match.csv', rows) if args.sources else rows
    (folder / 'byte_match.csv').write_bytes(match_report.format_csv(kept).encode('utf-8'))
    exact = sum(r['exact'] for r in rows)
    print(f'{exact} of {len(rows)} scored functions are byte-exact; {len(ledger) - len(rows)} not scored')
    for line in failed:
        print('not scored:', line)
    not_scored = sorted(set(ledger) - {r['name'] for r in rows})
    if not_scored:
        print('not scored functions:', ', '.join(not_scored))


if __name__ == '__main__':
    main()
