"""Print or update the decompilation progress table from retail_ledger.csv files."""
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
DANCE_VIEW_LEDGER_PATH = ROOT / 'decomp/dance_view/retail_ledger.csv'
TITLE_LEDGER_PATH = ROOT / 'decomp/title/retail_ledger.csv'
TITLE_BYTE_MATCH_PATH = ROOT / 'decomp/title/byte_match.csv'
MAIN_LEDGER_PATH = ROOT / 'decomp/main_executable/retail_ledger.csv'
MAIN_BYTE_MATCH_PATH = ROOT / 'decomp/main_executable/byte_match.csv'
# found in the objects of the PsyQ SDK by tools/psyq_match_library.py; never counted as C
MAIN_LIBRARY_PATH = ROOT / 'decomp/main_executable/library_ledger.csv'

# the resident text, 80011700..8004ED8C (PsyQ library code included)
MAIN_EXE_TEXT_BYTES = 0x3ED8C - 0x1700
DANCE_VIEW_TEXT_BYTES = 10212
TITLE_TEXT_BYTES = 0xC4B8 - 0x198
# Overlays proven by tools/overlay_diff.py: (table name, decomp folder, code bytes of the retail overlay).
OVERLAYS = (
    ('Character Select', 'character_select', 0x69FC - 0xAC), ('Endings', 'endings', 0x800956AC - 0x8008F858),
    # one copy per distinct module: the code of 18 characters at P1, costume 1, and of the shared ending host, from the end
    # of each one's constants to its data block (until 2027-01-01: 271136, without the functions nobody had found yet)
    ('Character overlays', 'character_overlays', 274400),
    # one copy of each of the 13 stage modules
    ('Stage overlays', 'stage_overlays', 443012),
)
# Code of a component with no ledger of its own (none now).
OTHER_CODE_BYTES = {}

START_MARKER = '<!-- progress:start -->'
END_MARKER = '<!-- progress:end -->'


def load_ledger_stats(path, total_code_bytes=None, byte_match_path=None):
    with open(path, encoding='utf-8', newline='') as f:
        rows = [row for row in csv.DictReader(f) if row['kind'] == 'function']

    functions = len(rows)
    ledger_bytes = sum(int(row['bytes']) for row in rows)
    code_bytes = ledger_bytes if total_code_bytes is None else total_code_bytes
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


def load_library_stats(path, ledger_path):
    """(functions, code bytes) identified as PsyQ library and not in the C ledger, so that the two never overlap.

    Of a function that is in both, only the padding behind it is left: the C ledger does not count that.
    """
    with open(ledger_path, encoding='utf-8', newline='') as f:
        in_c = {row['address'].upper(): int(row['bytes']) for row in csv.DictReader(f) if row['kind'] == 'function'}
    with open(path, encoding='utf-8', newline='') as f:
        rows = [row for row in csv.DictReader(f) if row['kind'] in ('function', 'mark')]
    return (sum(row['kind'] == 'function' and row['address'].upper() not in in_c for row in rows),
            sum(int(row['bytes']) - in_c.get(row['address'].upper(), 0) for row in rows))


def load_game_flow_stats(path, byte_match_path=BYTE_MATCH_PATH):
    return load_ledger_stats(path, byte_match_path=byte_match_path)


def pct(part, total):
    return f'{(100.0 * part / total) if total else 0.0:.1f}%'


def format_component_row(name, functions_label, stats):
    code_bytes = stats['code_bytes']
    if stats['scored_functions']:
        exact = (
            f"{stats['exact_functions']} of {stats['scored_functions']} functions, "
            f"{pct(stats['exact_bytes'], code_bytes)} of bytes"
        )
    else:
        exact = 'not scored'
    functions, library_bytes = stats.get('library', (0, 0))
    library = f'{functions} functions, {pct(library_bytes, code_bytes)} of bytes' if functions else '-'
    return (
        f'| {name} | {functions_label} | {code_bytes:,} '
        f"| {pct(stats['c_bytes'], code_bytes)} "
        f"| {pct(stats['captured_bytes'], code_bytes)} "
        f"| {pct(stats['synthetic_bytes'], code_bytes)} "
        f"| {exact} "
        f"| {library} |"
    )


def load_overlay_stats(root=ROOT):
    """[(table name, stats)] for every overlay of OVERLAYS that has a ledger."""
    return [(name, load_ledger_stats(root / 'decomp' / folder / 'retail_ledger.csv', code_bytes,
                                     root / 'decomp' / folder / 'byte_match.csv'))
            for name, folder, code_bytes in OVERLAYS if (root / 'decomp' / folder / 'retail_ledger.csv').exists()]


def build_table(stats, dance_view_stats=None, title_stats=None, main_stats=None, overlay_stats=()):
    components = [stats]
    if dance_view_stats is not None:
        components.append(dance_view_stats)
    if title_stats is not None:
        components.append(title_stats)
    if main_stats is not None:
        components.append(main_stats)
    components += [s for _name, s in overlay_stats]

    # without a ledger of its own the main program still counts towards the whole
    unlisted_main = 0 if main_stats is not None else MAIN_EXE_TEXT_BYTES
    whole_code_bytes = unlisted_main + sum(s['code_bytes'] for s in components) + sum(OTHER_CODE_BYTES.values())
    whole_c_bytes = sum(s['c_bytes'] for s in components)
    whole_captured_bytes = sum(s['captured_bytes'] for s in components)
    whole_synthetic_bytes = sum(s['synthetic_bytes'] for s in components)
    whole_exact_bytes = sum(s['exact_bytes'] for s in components)
    whole_library_bytes = sum(s.get('library', (0, 0))[1] for s in components)

    whole_c = pct(whole_c_bytes, whole_code_bytes)

    lines = [
        '| Component | Functions | Code bytes | In C | Differential (captured) | Differential (synthetic) | Byte-exact (original compiler) | PsyQ library, identified (not C) |',
        '| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |',
        format_component_row('Game Flow', stats['functions'], stats),
    ]
    if dance_view_stats is not None:
        lines.append(
            format_component_row('Dance View', f"{dance_view_stats['functions']} reconstructed", dance_view_stats)
        )
    if title_stats is not None:
        lines.append(format_component_row('Title and Options', f"{title_stats['functions']} reconstructed", title_stats))
    if main_stats is not None:
        lines.append(format_component_row('Main program', f"{main_stats['functions']} reconstructed", main_stats))
    lines += [format_component_row(name, f"{s['functions']} reconstructed", s) for name, s in overlay_stats]
    lines.append(
        (
            f'| Whole game | - | {whole_code_bytes:,} '
            f'| {whole_c} '
            f'| {pct(whole_captured_bytes, whole_code_bytes)} '
            f'| {pct(whole_synthetic_bytes, whole_code_bytes)} '
            f'| {pct(whole_exact_bytes, whole_code_bytes)} '
            f'| {pct(whole_library_bytes, whole_code_bytes)} |'
        )
    )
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

    game_flow_stats = load_game_flow_stats(LEDGER_PATH)
    dance_view_stats = None
    if DANCE_VIEW_LEDGER_PATH.exists():
        dance_view_stats = load_ledger_stats(
            DANCE_VIEW_LEDGER_PATH,
            total_code_bytes=DANCE_VIEW_TEXT_BYTES,
        )

    title_stats = None
    if TITLE_LEDGER_PATH.exists():
        title_stats = load_ledger_stats(TITLE_LEDGER_PATH, TITLE_TEXT_BYTES, TITLE_BYTE_MATCH_PATH)

    main_stats = None
    if MAIN_LEDGER_PATH.exists():
        main_stats = load_ledger_stats(MAIN_LEDGER_PATH, MAIN_EXE_TEXT_BYTES, MAIN_BYTE_MATCH_PATH)
        if MAIN_LIBRARY_PATH.exists():
            main_stats['library'] = load_library_stats(MAIN_LIBRARY_PATH, MAIN_LEDGER_PATH)

    table = build_table(game_flow_stats, dance_view_stats, title_stats, main_stats, load_overlay_stats())
    if args.write:
        target = args.write if args.write.is_absolute() else ROOT / args.write
        write_readme(target, table)
    else:
        print(table)


if __name__ == '__main__':
    main()
