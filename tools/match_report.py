"""Per-function byte-match report between a retail binary and a rebuilt binary.

  python tools/match_report.py --retail RETAIL.bin --built BUILT.bin --functions FUNCS.json
  python tools/match_report.py --retail RETAIL.bin --built BUILT.bin --functions FUNCS.json --json report.json
  python tools/match_report.py --retail RETAIL.bin --built BUILT.bin --functions FUNCS.json --require-exact

Compares each function's 32-bit little-endian words without masking relocations: any
word that differs is a mismatch. Ranges must be 4-byte aligned and within bounds, and
function names must be unique.

Input JSON format (--functions):
  A JSON array of function range objects:
  [
    {
      "name": "GameFlow_Init",
      "retail_offset": 0,
      "built_offset": 0,
      "retail_size": 16,
      "built_size": 16
    }
  ]

  Each object requires:
    name           non-empty unique string
    retail_offset  non-negative 4-byte-aligned byte offset in --retail
    built_offset   non-negative 4-byte-aligned byte offset in --built
    retail_size    non-negative 4-byte-aligned byte length in --retail
    built_size     non-negative 4-byte-aligned byte length in --built

Output JSON format (--json):
  {
    "exact": 1,
    "total": 2,
    "functions": [
      {
        "name": "GameFlow_Init",
        "exact": true,
        "matching_words": 4,
        "total_words": 4,
        "retail_size": 16,
        "built_size": 16,
        "first_diff_offset": null
      }
    ]
  }

  `functions` is sorted by `name`. `total_words` is max(retail_size, built_size) // 4.
  `first_diff_offset` is the byte offset from the start of the function to the first
  differing 32-bit word (or the end of the shorter range if only sizes differ), or
  null when `exact` is true.

Exit codes:
  0  report completed (including when mismatches exist, unless --require-exact is set)
  1  --require-exact was passed and at least one function did not match exactly
  2  invalid CLI arguments, unreadable/unwritable file, malformed JSON, or invalid ranges
"""
import argparse
from collections.abc import Mapping
import csv
import io
import json
from pathlib import Path
import struct
import sys

REQUIRED_FIELDS = ('name', 'retail_offset', 'built_offset', 'retail_size', 'built_size')
CSV_COLUMNS = ('name', 'retail_size', 'built_size', 'matching_words', 'total_words', 'exact')
CSV_INT_COLUMNS = ('retail_size', 'built_size', 'matching_words', 'total_words')


def _get_field(fn, field):
    if isinstance(fn, Mapping):
        if field not in fn:
            raise ValueError(f'function entry missing required field {field!r}')
        return fn[field]
    if not hasattr(fn, field):
        raise ValueError(f'function entry missing required attribute {field!r}')
    return getattr(fn, field)


def _check_int(name, field, value):
    if isinstance(value, bool) or not isinstance(value, int):
        raise ValueError(f'{name}: {field} must be an integer, got {type(value).__name__}')
    return value


def _check_range(name, label, offset, size, length):
    if offset < 0:
        raise ValueError(f'{name}: {label}_offset ({offset}) must be non-negative')
    if size < 0:
        raise ValueError(f'{name}: {label}_size ({size}) must be non-negative')
    if offset % 4 != 0:
        raise ValueError(f'{name}: {label}_offset ({offset:#x}) is not 4-byte aligned')
    if size % 4 != 0:
        raise ValueError(f'{name}: {label}_size ({size:#x}) is not 4-byte aligned')
    if offset + size > length:
        raise ValueError(
            f'{name}: {label} range [{offset:#x}, {offset + size:#x}) exceeds binary size {length:#x}'
        )


def compare(retail: bytes, built: bytes, functions):
    """Compare named function ranges between retail and built binaries.

    Each item in `functions` provides `name`, `retail_offset`, `built_offset`,
    `retail_size`, and `built_size` (as mapping keys or attributes). Returns a list
    of per-function report dicts sorted by `name`.
    """
    if not isinstance(retail, (bytes, bytearray, memoryview)):
        raise ValueError(f'retail must be bytes-like, got {type(retail).__name__}')
    if not isinstance(built, (bytes, bytearray, memoryview)):
        raise ValueError(f'built must be bytes-like, got {type(built).__name__}')

    retail_view = memoryview(retail)
    built_view = memoryview(built)
    retail_len = len(retail_view)
    built_len = len(built_view)

    seen = set()
    rows = []
    for fn in functions:
        name = _get_field(fn, 'name')
        if not isinstance(name, str) or not name:
            raise ValueError('function name must be a non-empty string')
        if name in seen:
            raise ValueError(f'duplicate function name: {name!r}')
        seen.add(name)

        retail_offset = _check_int(name, 'retail_offset', _get_field(fn, 'retail_offset'))
        built_offset = _check_int(name, 'built_offset', _get_field(fn, 'built_offset'))
        retail_size = _check_int(name, 'retail_size', _get_field(fn, 'retail_size'))
        built_size = _check_int(name, 'built_size', _get_field(fn, 'built_size'))

        _check_range(name, 'retail', retail_offset, retail_size, retail_len)
        _check_range(name, 'built', built_offset, built_size, built_len)

        retail_words = retail_size // 4
        built_words = built_size // 4
        common_words = min(retail_words, built_words)
        total_words = max(retail_words, built_words)

        matching_words = 0
        first_diff_offset = None
        if common_words:
            r_unpack = struct.unpack_from(f'<{common_words}I', retail_view, retail_offset)
            b_unpack = struct.unpack_from(f'<{common_words}I', built_view, built_offset)
            for idx, (rw, bw) in enumerate(zip(r_unpack, b_unpack)):
                if rw == bw:
                    matching_words += 1
                elif first_diff_offset is None:
                    first_diff_offset = idx * 4

        if first_diff_offset is None and retail_size != built_size:
            first_diff_offset = common_words * 4

        exact = retail_size == built_size and matching_words == total_words
        rows.append({
            'name': name,
            'exact': exact,
            'matching_words': matching_words,
            'total_words': total_words,
            'retail_size': retail_size,
            'built_size': built_size,
            'first_diff_offset': first_diff_offset,
        })

    rows.sort(key=lambda row: row['name'])
    return rows


def format_table(rows):
    """Format per-function match results as an aligned text table plus summary line."""
    headers = ('Function', 'Match', 'Words', 'Size', 'First diff')
    cells = [
        (
            row['name'],
            'exact' if row['exact'] else 'diff',
            f"{row['matching_words']}/{row['total_words']}",
            f"{row['retail_size']:#x}/{row['built_size']:#x}",
            '-' if row['first_diff_offset'] is None else f"{row['first_diff_offset']:#x}",
        )
        for row in rows
    ]
    widths = [
        max([len(headers[i]), *(len(c[i]) for c in cells)])
        for i in range(len(headers))
    ]
    lines = [
        '  '.join(headers[i].ljust(widths[i]) for i in range(len(headers))).rstrip(),
        '  '.join('-' * widths[i] for i in range(len(headers))),
    ]
    for cell in cells:
        lines.append('  '.join(cell[i].ljust(widths[i]) for i in range(len(headers))).rstrip())
    exact_count = sum(1 for row in rows if row['exact'])
    lines.append(f'exact {exact_count}/{len(rows)}')
    return '\n'.join(lines)


def format_json(rows):
    """Serialize per-function match results in the documented JSON report format."""
    payload = {
        'exact': sum(1 for row in rows if row['exact']),
        'total': len(rows),
        'functions': rows,
    }
    return json.dumps(payload, indent=2) + '\n'


def format_csv(rows) -> str:
    """Serialize per-function match results as CSV sorted by function name."""
    buf = io.StringIO()
    writer = csv.writer(buf, lineterminator='\n')
    writer.writerow(CSV_COLUMNS)
    for row in sorted(rows, key=lambda r: r['name']):
        writer.writerow([
            row['name'],
            row['retail_size'],
            row['built_size'],
            row['matching_words'],
            row['total_words'],
            'yes' if row['exact'] else 'no',
        ])
    return buf.getvalue()


def read_csv(path):
    """Read per-function match results from a CSV file produced by format_csv."""
    path = Path(path)
    rows = []
    with path.open(encoding='utf-8', newline='') as f:
        reader = csv.DictReader(f)
        if reader.fieldnames is None:
            raise ValueError(f'{path}:1: missing CSV header')
        missing = [col for col in CSV_COLUMNS if col not in reader.fieldnames]
        if missing:
            raise ValueError(f'{path}:1: missing required column(s): {", ".join(missing)}')

        for raw in reader:
            line_no = reader.line_num
            if raw.get(None):
                raise ValueError(f'{path}:{line_no}: unexpected extra column(s)')
            name = raw['name']
            if name is None or not name.strip():
                raise ValueError(f'{path}:{line_no}: name must be non-empty')

            entry = {'name': name}
            for col in CSV_INT_COLUMNS:
                val = raw[col]
                if val is None:
                    raise ValueError(f'{path}:{line_no}: missing value for {col!r}')
                try:
                    num = int(val)
                except ValueError:
                    raise ValueError(f'{path}:{line_no}: invalid integer for {col!r}: {val!r}') from None
                if num < 0:
                    raise ValueError(f'{path}:{line_no}: {col!r} must be non-negative, got {num}')
                entry[col] = num

            exact_val = raw['exact']
            if exact_val == 'yes':
                entry['exact'] = True
            elif exact_val == 'no':
                entry['exact'] = False
            else:
                raise ValueError(
                    f"{path}:{line_no}: invalid value for 'exact': {exact_val!r} (expected 'yes' or 'no')"
                )
            rows.append(entry)
    return rows


def load_functions(path):
    """Load and validate the top-level JSON structure of a functions specification file."""
    data = json.loads(Path(path).read_text(encoding='utf-8'))
    if not isinstance(data, list):
        raise ValueError(f'{path}: functions JSON must be a list of objects')
    for idx, item in enumerate(data):
        if not isinstance(item, dict):
            raise ValueError(f'{path}: entry {idx} must be a JSON object')
    return data


def main(argv=None):
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument('--retail', type=Path, required=True, help='Path to the retail binary.')
    parser.add_argument('--built', type=Path, required=True, help='Path to the rebuilt binary.')
    parser.add_argument('--functions', type=Path, required=True, help='Path to the function ranges JSON file.')
    parser.add_argument('--json', type=Path, default=None, help='Optional path to write the JSON report.')
    parser.add_argument('--require-exact', action='store_true', help='Exit 1 if any function does not match exactly.')
    args = parser.parse_args(argv)

    try:
        retail = args.retail.read_bytes()
        built = args.built.read_bytes()
        functions = load_functions(args.functions)
        rows = compare(retail, built, functions)
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        print(f'match_report: {exc}', file=sys.stderr)
        return 2

    exact_count = sum(1 for row in rows if row['exact'])
    if args.json is not None:
        try:
            args.json.write_bytes(format_json(rows).encode('utf-8'))
        except OSError as exc:
            print(f'match_report: {exc}', file=sys.stderr)
            return 2

    print(format_table(rows))
    if args.require_exact and exact_count < len(rows):
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())


def merge_csv(path, rows):
    """`rows` plus the rows of the score file at `path` for other functions, by name."""
    names = {r['name'] for r in rows}
    old = [r for r in read_csv(path) if r['name'] not in names] if path.is_file() else []
    return sorted(old + list(rows), key=lambda r: r['name'])
