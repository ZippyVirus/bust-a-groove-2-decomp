"""Byte-match score of an overlay's C with the retail compiler (tools/main_exe_score.py, on an overlay).

Writes decomp/<component>/byte_match.csv. When a source cannot be scored, the tables stay as they are and the run fails: a
table without that source's functions would look complete.

    python tools/overlay_score.py character_select
    python tools/overlay_score.py title --sources options.c     (keeps the other sources' rows)
    python tools/overlay_score.py character_overlays            (each function at the copy its ledger row names, and
                                                                 whole characters for both sides: side_ledger.csv)
    python tools/overlay_score.py stage_overlays                (every stage with C here)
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


def side_jobs(units, load):
    """Whole characters (tools/character_overlays_units/_characters.py): all routines of a side at once.
    [(source, {routine: (address, bytes)}, RAM image, overlay base, where the source's own constants are)]"""
    jobs = {}
    for u in units:
        if 'character' in u:
            job = jobs.setdefault((u['source'], u['ovl_base']), (u['source'], {}, load(u), u['ovl_base'], u['constants']))
            job[1][u['symbol']] = (u['entry'], u['size'])
    return list(jobs.values())


def side_rows(jobs, work):
    """(side_ledger.csv's rows, byte_match.csv's rows): every routine of every whole character, for P1 and for P2."""
    sides, scored = [], []
    for source, names, image, ovl_base, constants in jobs:
        s.main_exe_diff.executable = lambda: bytes(image[s.EXE_BASE & 0x1FFFFF:])
        s.RODATA[source.stem] = constants
        try:
            rows = {r['name']: r for r in s.score(source, names, work, ovl_base)}
        finally:
            del s.RODATA[source.stem]
        first = ovl_base == 0x801CC510
        scored += rows.values() if first else ()
        for name, (address, size) in names.items():
            r = rows.get(name)
            sides.append(dict(character=source.parent.name, side='P1' if first else 'P2', address=f'{address:08X}',
                              name=name, bytes=size, state='missing' if r is None else 'exact' if r['exact'] else
                              'NONMATCHING', matching_words=r['matching_words'] if r else 0,
                              total_words=r['total_words'] if r else size // 4))
    return sides, scored


def write_sides(path, rows):
    with path.open('w', encoding='utf-8', newline='') as f:
        out = csv.DictWriter(f, rows[0], lineterminator='\n')
        out.writeheader()
        out.writerows(rows)


def copy_jobs(ledger):
    """The same for the character overlays: (the jobs for each single ledger function in the overlay copy at its ledger
    address, the jobs for whole characters)."""
    import overlay_copies_diff as copies
    every, units = copies.load_units(), {}
    for u in every:
        if 'character' in u:
            continue
        name = u.get('symbol', u['name'])
        if ledger.get(name, (0,))[0] == u['entry']:
            units.setdefault(name, u)
    base, archive = copies.m.base_image(), copies.m.project_file('extracted/USA/BUST2.BIN').read_bytes()

    def load(u):
        image = bytearray(base)
        body, at = copies.copy_code(archive, u['overlay']), u['ovl_base'] & 0x1FFFFF
        image[at:at + len(body)] = body
        return image
    return ([(u['source'], {name: ledger[name]}, load(u), u['ovl_base']) for name, u in sorted(units.items())],
            side_jobs(every, load))


def stage_jobs(ledger):
    """The same for the stage overlays with C here (BUST2.BIN entry, item 0, at 801DB1B8)."""
    import stage_decomp_harness as h
    jobs = []
    for folder, entry in (('shorty', 242), ('bio', 231), ('capoeira', 232), ('comet', 233), ('hiro', 235), ('kelly', 236), ('tsutomu', 244), ('tv_studio', 245)):
        image, code = h.ram_image(), h.dbi_code(h.resolve(h.bust(), [entry, 0]))
        image[h.STAGE_BASE & 0x1FFFFF:(h.STAGE_BASE & 0x1FFFFF) + len(code)] = code
        jobs += [(source, ledger, image, None)
                 for source in sorted((s.ROOT / 'src/stage_overlays_retail' / folder).glob('*.c'))]
    return jobs


def score_jobs(jobs, work):
    """(byte_match.csv's rows, a line for each source that could not be scored)."""
    rows, failed = [], []
    for source, names, image, ovl_base in jobs:
        s.main_exe_diff.executable = lambda: bytes(image[s.EXE_BASE & 0x1FFFFF:])
        try:
            rows += s.score(source, names, work, ovl_base)
        except (SystemExit, subprocess.CalledProcessError) as ex:
            failed.append(f'{source.name}: {str(ex)[:600]}')
    return rows, failed


def read_ledger(folder):
    with (folder / 'retail_ledger.csv').open(encoding='utf-8', newline='') as f:
        return {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('component', choices=sorted([*overlay_diff.COMPONENTS, 'character_overlays', 'stage_overlays']))
    ap.add_argument('--sources', nargs='+', help='score only these files and keep the other rows')
    args = ap.parse_args(argv)
    component = args.component
    s.EXE_BASE = overlay_diff.m.GF_BASE
    folder = s.ROOT / 'decomp' / component
    ledger, whole = read_ledger(folder), []
    if component == 'character_overlays':
        jobs, whole = copy_jobs(ledger)
    elif component == 'stage_overlays':
        jobs = stage_jobs(ledger)
    else:
        jobs = component_jobs(component, args.sources, ledger)
    with tempfile.TemporaryDirectory(prefix='overlay_score_') as work:
        rows, failed = score_jobs(jobs, Path(work))
        if whole and not failed:
            sides, scored = side_rows(whole, Path(work))
            write_sides(folder / 'side_ledger.csv', sides)
            rows = sorted(rows + scored, key=lambda r: r['name'])
            print(f'whole characters: {sum(r["state"] == "exact" for r in sides)} of {len(sides)} routines exact, '
                  'P1 and P2 counted apart (side_ledger.csv)')
    if not failed:
        kept = match_report.merge_csv(folder / 'byte_match.csv', rows) if args.sources else rows
        (folder / 'byte_match.csv').write_bytes(match_report.format_csv(kept).encode('utf-8'))
    exact = sum(r['exact'] for r in rows)
    print(f'{exact} of {len(rows)} scored functions are byte-exact; {len(ledger) - len(rows)} not scored')
    for line in failed:
        print('not scored:', line)
    not_scored = sorted(set(ledger) - {r['name'] for r in rows})
    if not_scored:
        print('not scored functions:', ', '.join(not_scored))
    if failed:
        raise SystemExit(f'{component}: no table written, {len(failed)} files failed')


if __name__ == '__main__':
    main()
