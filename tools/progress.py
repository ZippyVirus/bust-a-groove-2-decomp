"""Print or update the decompilation progress table from decomp/game_flow/retail_ledger.csv."""
import argparse
import csv
from pathlib import Path
import re

try:
    from . import match_report
except ImportError:
    import match_report

ROOT = Path(__file__).resolve().parents[1]
LEDGER_PATH = ROOT / 'decomp/game_flow/retail_ledger.csv'
BYTE_MATCH_PATH = ROOT / 'decomp/game_flow/byte_match.csv'

MAIN_EXE_TEXT_BYTES = 0x4E800
# Other overlay code byte totals are not measured yet.
OTHER_CODE_BYTES = {}

START_MARKER = '<!-- progress:start -->'
END_MARKER = '<!-- progress:end -->'


def load_game_flow_stats(path, byte_match_path=BYTE_MATCH_PATH):
    with open(path, encoding='utf-8', newline='') as f:
        rows = [row for row in csv.DictReader(f) if row['kind'] == 'function']

    functions = len(rows)
    code_bytes = sum(int(row['bytes']) for row in rows)
    c_bytes = sum(int(row['bytes']) for row in rows if row['build'] == 'C')
    captured_bytes = sum(int(row['bytes']) for row in rows if 'captured' in row['verification'])
    synthetic_bytes = sum(int(row['bytes']) for row in rows if 'synthetic' in row['verification'])

    bm_path = Path(byte_match_path) if byte_match_path is not None else None
    if bm_path is not None and bm_path.exists():
        match_rows = match_report.read_csv(bm_path)
        exact_rows = [row for row in match_rows if row['exact']]
        exact_bytes = sum(row['retail_size'] for row in exact_rows)
        exact_functions = len(exact_rows)
        scored_functions = len(match_rows)
    else:
        exact_bytes = 0
        exact_functions = 0
        scored_functions = 0

    return {
        'functions': functions,
        'code_bytes': code_bytes,
        'c_bytes': c_bytes,
        'captured_bytes': captured_bytes,
        'synthetic_bytes': synthetic_bytes,
        'exact_bytes': exact_bytes,
        'exact_functions': exact_functions,
        'scored_functions': scored_functions,
    }


def pct(part, total):
    return f'{(100.0 * part / total) if total else 0.0:.1f}%'


def build_table(stats):
    code_bytes = stats['code_bytes']
    whole_code_bytes = MAIN_EXE_TEXT_BYTES + code_bytes + sum(OTHER_CODE_BYTES.values())
    whole_c = pct(stats['c_bytes'], whole_code_bytes)
    if not OTHER_CODE_BYTES:
        whole_c = f'{whole_c} (upper bound: character and stage overlays not counted yet)'

    if stats['scored_functions']:
        game_flow_exact = (
            f"{stats['exact_functions']} of {stats['scored_functions']} functions, "
            f"{pct(stats['exact_bytes'], code_bytes)} of bytes"
        )
    else:
        game_flow_exact = 'not scored'

    lines = [
        '| Component | Functions | Code bytes | In C | Differential (captured) | Differential (synthetic) | Byte-exact (original compiler) |',
        '| --- | ---: | ---: | ---: | ---: | ---: | ---: |',
        (
            f"| Game Flow | {stats['functions']} | {code_bytes:,} "
            f"| {pct(stats['c_bytes'], code_bytes)} "
            f"| {pct(stats['captured_bytes'], code_bytes)} "
            f"| {pct(stats['synthetic_bytes'], code_bytes)} "
            f"| {game_flow_exact} |"
        ),
        (
            f"| Whole game | - | {whole_code_bytes:,} "
            f"| {whole_c} "
            f"| {pct(stats['captured_bytes'], whole_code_bytes)} "
            f"| {pct(stats['synthetic_bytes'], whole_code_bytes)} "
            f"| {pct(stats['exact_bytes'], whole_code_bytes)} |"
        ),
    ]
    return '\n'.join(lines)


def write_readme(path, table):
    text = path.read_text(encoding='utf-8')
    pattern = re.compile(
        re.escape(START_MARKER) + r'.*?' + re.escape(END_MARKER),
        re.DOTALL,
    )
    if not pattern.search(text):
        raise SystemExit(f'{path}: missing {START_MARKER} / {END_MARKER} markers')
    replacement = f'{START_MARKER}\n{table}\n{END_MARKER}'
    updated = pattern.sub(lambda _m: replacement, text, count=1)
    path.write_bytes(updated.replace('\r\n', '\n').encode('utf-8'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', type=Path, help='Replace the progress table between markers in this file.')
    args = parser.parse_args()

    table = build_table(load_game_flow_stats(LEDGER_PATH))
    if args.write:
        target = args.write if args.write.is_absolute() else ROOT / args.write
        write_readme(target, table)
    else:
        print(table)


if __name__ == '__main__':
    main()
