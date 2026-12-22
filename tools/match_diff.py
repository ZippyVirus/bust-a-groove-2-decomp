"""Side-by-side per-function diff between retail Ghidra text and a GNU as listing.

  python tools/match_diff.py NAME [NAME ...] --retail FILE --listing FILE --words FILE
  python tools/match_diff.py NAME --retail FILE --listing FILE --words FILE --context 5
  python tools/match_diff.py NAME --retail FILE --listing FILE --words FILE --full

Aligns retail 32-bit MIPS instructions against the linked words of our build,
displaying the retail disassembly alongside the compiler's GNU `as -aln` listing
so differences in instruction selection, registers, or branch targets stand out.

Exit codes:
  0  diff printed successfully
  2  invalid CLI arguments, unreadable file, malformed input, or unknown function name
"""
import argparse
import difflib
import json
from pathlib import Path
import re
import sys

_BRANCH_OPCODES = frozenset((1, 4, 5, 6, 7))
_JUMP_OPCODE = 2
_RETAIL_TEXT_WIDTH = 34
_LEFT_COL_WIDTH = 1 + 1 + 4 + 1 + _RETAIL_TEXT_WIDTH

_REG_NAMES = {
    '0': 'zero',
    '1': 'at',
    '2': 'v0',
    '3': 'v1',
    '4': 'a0',
    '5': 'a1',
    '6': 'a2',
    '7': 'a3',
    '8': 't0',
    '9': 't1',
    '10': 't2',
    '11': 't3',
    '12': 't4',
    '13': 't5',
    '14': 't6',
    '15': 't7',
    '16': 's0',
    '17': 's1',
    '18': 's2',
    '19': 's3',
    '20': 's4',
    '21': 's5',
    '22': 's6',
    '23': 's7',
    '24': 't8',
    '25': 't9',
    '26': 'k0',
    '27': 'k1',
    '28': 'gp',
    '29': 'sp',
    'sp': 'sp',
    '30': 's8',
    'fp': 's8',
    '31': 'ra',
}

_REG_RE = re.compile(r'(?<![A-Za-z0-9_])\$(3[01]|[12][0-9]|[0-9]|sp|fp)(?![A-Za-z0-9_])')
_HEX4_PLUS_RE = re.compile(r'^[0-9a-fA-F]{4,}$')
_HEX8_RE = re.compile(r'^[0-9a-fA-F]{8}$')
_LOCAL_LABEL_RE = re.compile(r'^(\$L[^\s:]+):\s*(.*)$')


def _strip_comment(line: str) -> str:
    """Remove `# ...` comments outside single or double quotes."""
    in_quote = None
    escaped = False
    for idx, ch in enumerate(line):
        if in_quote is not None:
            if escaped:
                escaped = False
            elif ch == '\\':
                escaped = True
            elif ch == in_quote:
                in_quote = None
        else:
            if ch in ('"', "'"):
                in_quote = ch
            elif ch == '#':
                return line[:idx]
    return line


def _normalize_asm_text(text: str) -> str:
    """Strip comments, collapse whitespace, and replace numeric registers with ABI names."""
    cleaned = re.sub(r'[ \t]+', ' ', _strip_comment(text)).strip()
    return _REG_RE.sub(lambda m: _REG_NAMES[m.group(1)], cleaned)


def read_retail(text: str) -> dict[str, list[tuple[int, int, str]]]:
    """Parse Ghidra-exported retail text into {name: [(address, word, text), ...]}."""
    functions: dict[str, list[tuple[int, int, str]]] = {}
    current_name: str | None = None

    for line_no, raw_line in enumerate(text.splitlines(), start=1):
        stripped = raw_line.strip()
        if not stripped:
            continue
        if stripped.startswith('@'):
            parts = stripped[1:].split(None, 1)
            if len(parts) != 2:
                raise ValueError(f'retail:{line_no}: malformed function header: {raw_line!r}')
            int(parts[0], 16)
            current_name = parts[1].strip()
            functions[current_name] = []
            continue

        if current_name is None:
            raise ValueError(f'retail:{line_no}: instruction before any @<addr> <name> header')

        parts = stripped.split(None, 2)
        if len(parts) < 2:
            raise ValueError(f'retail:{line_no}: malformed instruction line: {raw_line!r}')
        address = int(parts[0], 16)
        raw_bytes = bytes.fromhex(parts[1])
        if len(raw_bytes) != 4:
            raise ValueError(f'retail:{line_no}: expected 4 instruction bytes, got {len(raw_bytes)}')
        word = int.from_bytes(raw_bytes, 'little')
        insn_text = parts[2] if len(parts) == 3 else ''
        functions[current_name].append((address, word, insn_text))

    return functions


def read_listing(text: str) -> dict[str, list[tuple[str, tuple[str, ...]]]]:
    """Parse a GNU `as -aln` listing into {name: [(text, labels), ...]}."""
    functions: dict[str, list[tuple[str, tuple[str, ...]]]] = {}
    pending_ent: str | None = None
    current_name: str | None = None
    pending_labels: list[str] = []

    for raw_line in text.splitlines():
        if '\t' in raw_line:
            prefix, source = raw_line.split('\t', 1)
        else:
            prefix, source = raw_line, None

        tokens = prefix.split()
        if not tokens or not tokens[0].isdigit():
            continue

        emits_word = False
        is_continuation = False
        if len(tokens) == 3 and _HEX4_PLUS_RE.match(tokens[1]) and _HEX8_RE.match(tokens[2]):
            emits_word = True
        elif len(tokens) == 2 and _HEX8_RE.match(tokens[1]) and (source is None or not source.strip()):
            emits_word = True
            is_continuation = True

        if is_continuation:
            if current_name is not None:
                functions[current_name].append(('"', tuple(pending_labels)))
                pending_labels.clear()
            continue

        cleaned = _normalize_asm_text(source) if source is not None else ''

        if cleaned.startswith('.ent '):
            ent_parts = cleaned.split(None, 1)
            if len(ent_parts) == 2:
                pending_ent = ent_parts[1].strip()
            continue

        if current_name is not None and (cleaned == '.end' or cleaned.startswith('.end ')):
            end_parts = cleaned.split(None, 1)
            if len(end_parts) == 1 or end_parts[1].strip() == current_name:
                current_name = None
                pending_labels.clear()
            continue

        if pending_ent is not None and cleaned.startswith(f'{pending_ent}:'):
            rest = cleaned[len(pending_ent) + 1:].strip()
            current_name = pending_ent
            pending_ent = None
            functions[current_name] = []
            pending_labels.clear()
            cleaned = rest
            if not cleaned and not emits_word:
                continue

        if current_name is None:
            continue

        while cleaned:
            label_match = _LOCAL_LABEL_RE.match(cleaned)
            if not label_match:
                break
            pending_labels.append(label_match.group(1))
            cleaned = label_match.group(2).strip()

        if emits_word:
            functions[current_name].append((cleaned, tuple(pending_labels)))
            pending_labels.clear()

    return functions


def _branch_masked_key(word: int) -> int:
    op = (word >> 26) & 0x3F
    if op in _BRANCH_OPCODES:
        return word & 0xFFFF0000
    if op == _JUMP_OPCODE:
        return word & 0xFC000000
    return word & 0xFFFFFFFF


def _looser_key(word: int) -> tuple[int, int]:
    op = (word >> 26) & 0x3F
    if op == 0:
        return (0, word & 0x3F)
    if op == 1:
        return (1, (word >> 16) & 0x1F)
    return (op, 0)


def _is_branch_or_jump(word: int) -> bool:
    op = (word >> 26) & 0x3F
    return op in _BRANCH_OPCODES or op == _JUMP_OPCODE


def _branch_or_jump_target(address: int, word: int) -> int:
    op = (word >> 26) & 0x3F
    if op == _JUMP_OPCODE:
        index = word & 0x03FFFFFF
        return ((address + 4) & 0xF0000000) | (index << 2)
    imm = word & 0xFFFF
    if imm >= 0x8000:
        imm -= 0x10000
    return (address + 4 + (imm << 2)) & 0xFFFFFFFF


def align(retail_words: list[int], our_words: list[int]) -> list[tuple[int | None, int | None]]:
    """Align retail and built instruction word sequences."""
    a = [_branch_masked_key(w) for w in retail_words]
    b = [_branch_masked_key(w) for w in our_words]
    matcher = difflib.SequenceMatcher(None, a, b, autojunk=False)
    pairs: list[tuple[int | None, int | None]] = []

    for tag, i1, i2, j1, j2 in matcher.get_opcodes():
        if tag == 'equal':
            for i, j in zip(range(i1, i2), range(j1, j2)):
                pairs.append((i, j))
        elif tag == 'delete':
            for i in range(i1, i2):
                pairs.append((i, None))
        elif tag == 'insert':
            for j in range(j1, j2):
                pairs.append((None, j))
        elif tag == 'replace':
            sub_a = [_looser_key(retail_words[i]) for i in range(i1, i2)]
            sub_b = [_looser_key(our_words[j]) for j in range(j1, j2)]
            sub_matcher = difflib.SequenceMatcher(None, sub_a, sub_b, autojunk=False)
            for stag, si1, si2, sj1, sj2 in sub_matcher.get_opcodes():
                if stag == 'equal':
                    for offset in range(si2 - si1):
                        pairs.append((i1 + si1 + offset, j1 + sj1 + offset))
                elif stag == 'delete':
                    for i in range(i1 + si1, i1 + si2):
                        pairs.append((i, None))
                elif stag == 'insert':
                    for j in range(j1 + sj1, j1 + sj2):
                        pairs.append((None, j))
                elif stag == 'replace':
                    r_len = si2 - si1
                    o_len = sj2 - sj1
                    common = min(r_len, o_len)
                    for offset in range(common):
                        pairs.append((i1 + si1 + offset, j1 + sj1 + offset))
                    for offset in range(common, r_len):
                        pairs.append((i1 + si1 + offset, None))
                    for offset in range(common, o_len):
                        pairs.append((None, j1 + sj1 + offset))

    return pairs


def marks(
    retail: list[tuple[int, int, str]] | list[int],
    ours: list[int],
    pairs: list[tuple[int | None, int | None]],
    our_address: int,
) -> list[str]:
    """Classify each aligned pair with a single-character diff mark."""
    if retail and isinstance(retail[0], tuple):
        retail_addrs = [entry[0] for entry in retail]
        retail_words = [entry[1] for entry in retail]
    else:
        retail_addrs = [our_address + 4 * idx for idx in range(len(retail))]
        retail_words = list(retail)

    retail_addr_to_pair: dict[int, int] = {}
    our_addr_to_pair: dict[int, int] = {}
    for pair_idx, (ri, oj) in enumerate(pairs):
        if ri is not None:
            retail_addr_to_pair[retail_addrs[ri]] = pair_idx
        if oj is not None:
            our_addr_to_pair[our_address + 4 * oj] = pair_idx

    result: list[str] = []
    for ri, oj in pairs:
        if ri is not None and oj is None:
            result.append('<')
            continue
        if ri is None and oj is not None:
            result.append('>')
            continue
        if ri is None and oj is None:
            result.append(' ')
            continue

        rw = retail_words[ri]
        ow = ours[oj]

        if _is_branch_or_jump(rw) and _branch_masked_key(rw) == _branch_masked_key(ow):
            r_target = _branch_or_jump_target(retail_addrs[ri], rw)
            o_target = _branch_or_jump_target(our_address + 4 * oj, ow)
            r_in = r_target in retail_addr_to_pair
            o_in = o_target in our_addr_to_pair
            if r_in and o_in:
                same_target = retail_addr_to_pair[r_target] == our_addr_to_pair[o_target]
            elif not r_in and not o_in:
                same_target = r_target == o_target
            else:
                same_target = False
            result.append(' ' if same_target else 'b')
        elif rw == ow:
            result.append(' ')
        elif _looser_key(rw) == _looser_key(ow):
            result.append('r')
        else:
            result.append('!')

    return result


def format_diff(
    name: str,
    retail: list[tuple[int, int, str]],
    ours_words: list[int],
    ours_listing: list[tuple[str, tuple[str, ...]]],
    context: int | None = 3,
    *,
    our_address: int | None = None,
) -> str:
    """Format a side-by-side diff for one function."""
    retail_words = [entry[1] for entry in retail]
    base_addr = our_address if our_address is not None else (retail[0][0] if retail else 0)

    pairs = align(retail_words, ours_words)
    row_marks = marks(retail, ours_words, pairs, base_addr)

    exact_words = sum(1 for rw, ow in zip(retail_words, ours_words) if rw == ow)
    total_words = max(len(retail_words), len(ours_words))
    retail_size = len(retail_words) * 4
    our_size = len(ours_words) * 4
    diff_rows = sum(1 for m in row_marks if m != ' ')

    header = (
        f'{name}  exact {exact_words} of {total_words} words, '
        f'size {retail_size:#x} retail / {our_size:#x} ours, '
        f'{diff_rows} differing rows'
    )
    if diff_rows == 0:
        return f'{header}\n   no differences'

    if context is None:
        visible = [True] * len(pairs)
    else:
        diff_indices = [idx for idx, m in enumerate(row_marks) if m != ' ']
        visible = [any(abs(idx - d) <= context for d in diff_indices) for idx in range(len(pairs))]

    lines = [header]
    in_skip = False
    label_prefix = ' ' * _LEFT_COL_WIDTH

    for idx, ((ri, oj), mark) in enumerate(zip(pairs, row_marks)):
        if not visible[idx]:
            if not in_skip:
                lines.append('   ...')
                in_skip = True
            continue
        in_skip = False

        if oj is not None and oj < len(ours_listing):
            o_text, labels = ours_listing[oj]
        else:
            o_text, labels = '', ()

        for label in labels:
            shown_label = label if label.endswith(':') else f'{label}:'
            lines.append(f'{label_prefix} | {shown_label}')

        if ri is not None:
            r_addr, _, r_text = retail[ri]
            left = f'{mark} {r_addr & 0xFFFF:04x} {r_text:<{_RETAIL_TEXT_WIDTH}}'
        else:
            left = f'{mark} {"":4} {"":<{_RETAIL_TEXT_WIDTH}}'

        if oj is not None:
            right = f'{oj * 4:03x} {o_text}'.rstrip()
            lines.append(f'{left} | {right}')
        else:
            lines.append(f'{left} |')

    return '\n'.join(lines)


def _configure_stdio() -> None:
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, 'reconfigure'):
            stream.reconfigure(encoding='utf-8', errors='replace')


def main(argv: list[str] | None = None) -> int:
    _configure_stdio()

    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument('names', nargs='+', metavar='NAME', help='Function name(s) to diff.')
    parser.add_argument('--retail', type=Path, required=True, help='Path to the retail text file.')
    parser.add_argument('--listing', type=Path, required=True, help='Path to the GNU as -aln listing file.')
    parser.add_argument('--words', type=Path, required=True, help='Path to the linked words JSON file.')
    parser.add_argument('--context', type=int, default=3, help='Unchanged rows to show around each diff (default: 3).')
    parser.add_argument('--full', action='store_true', help='Print every row without context skipping.')
    args = parser.parse_args(argv)

    if args.context < 0:
        print('match_diff: --context must be non-negative', file=sys.stderr)
        return 2

    try:
        retail_map = read_retail(args.retail.read_text(encoding='utf-8'))
        listing_map = read_listing(args.listing.read_text(encoding='utf-8'))
        words_map = json.loads(args.words.read_text(encoding='utf-8'))
        if not isinstance(words_map, dict):
            raise ValueError(f'{args.words}: words JSON must be a mapping of function names')
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        print(f'match_diff: {exc}', file=sys.stderr)
        return 2

    context = None if args.full else args.context
    outputs: list[str] = []

    for name in args.names:
        missing = []
        if name not in retail_map:
            missing.append(('retail', retail_map.keys()))
        if name not in listing_map:
            missing.append(('listing', listing_map.keys()))
        if name not in words_map:
            missing.append(('words', words_map.keys()))

        if missing:
            missing_sources = ', '.join(label for label, _ in missing)
            candidate_names = sorted({k for _, keys in missing for k in keys})
            close = difflib.get_close_matches(name, candidate_names, n=5)
            msg = f"match_diff: unknown function {name!r} (not found in {missing_sources})"
            if close:
                msg += f"; close matches: {', '.join(close)}"
            print(msg, file=sys.stderr)
            return 2

        entry = words_map[name]
        if not isinstance(entry, dict) or 'words' not in entry or 'address' not in entry:
            print(f'match_diff: {args.words}: invalid entry for {name!r}', file=sys.stderr)
            return 2

        outputs.append(
            format_diff(
                name,
                retail_map[name],
                entry['words'],
                listing_map[name],
                context=context,
                our_address=entry['address'],
            )
        )

    print('\n\n'.join(outputs))
    return 0


if __name__ == '__main__':
    sys.exit(main())
