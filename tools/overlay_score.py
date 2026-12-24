"""Byte-match score of an overlay's C with the retail compiler (tools/main_exe_score.py, on an overlay).

Writes decomp/<component>/byte_match.csv; a source CC1PSX does not compile is reported and left out of it.

    python tools/overlay_score.py character_select
    python tools/overlay_score.py title --sources options.c     (keeps the other sources' rows)
"""
import argparse
import csv
import subprocess
import tempfile
from pathlib import Path

import main_exe_score as s
import match_report
import overlay_diff


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('component', choices=sorted(overlay_diff.COMPONENTS))
    ap.add_argument('--sources', nargs='+', help='score only these files and keep the other rows')
    args = ap.parse_args()
    component = args.component
    image = overlay_diff.overlay_image(overlay_diff.COMPONENTS[component])
    s.EXE_BASE = overlay_diff.m.GF_BASE
    s.main_exe_diff.executable = lambda: bytes(image[s.EXE_BASE & 0x1FFFFF:])
    folder = s.ROOT / 'decomp' / component
    with (folder / 'retail_ledger.csv').open(encoding='utf-8', newline='') as f:
        ledger = {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)}
    rows, failed = [], []
    with tempfile.TemporaryDirectory(prefix='overlay_score_') as work:
        src = s.ROOT / 'src' / f'{component}_retail'
        for source in [src / n for n in args.sources] if args.sources else sorted(src.glob('*.c')):
            try:
                rows += s.score(source, ledger, Path(work))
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
