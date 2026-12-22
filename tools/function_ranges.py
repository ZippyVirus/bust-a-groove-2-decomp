"""Extract retail function address ranges from splat assembly and pair them with built file ranges.

Produces the per-function range list expected by tools/match_report.py.
"""
from pathlib import Path
import re

INSN_COMMENT = re.compile(r'/\*\s*([0-9A-Fa-f]+)\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]+)\s*\*/')


def split_functions(folder) -> dict:
    """Return {name: (retail_address, size_in_bytes)} from every */*.s under folder."""
    functions = {}
    for path in sorted(Path(folder).glob('*/*.s')):
        current = None
        inner = set()
        first_addr = None
        expected_addr = None
        count = 0
        for line in path.read_text(encoding='utf-8').splitlines():
            tokens = line.split('#', 1)[0].split()
            first = tokens[0] if tokens else ''
            if first == 'glabel' and len(tokens) >= 2:
                name = tokens[1]
                if current is None:
                    if name in functions:
                        raise ValueError(f'duplicate function name: {name}')
                    current = name
                    inner = set()
                    first_addr = None
                    expected_addr = None
                    count = 0
                else:
                    inner.add(name)
                continue
            if first == 'endlabel' and len(tokens) >= 2:
                name = tokens[1]
                if current is not None and name == current:
                    if first_addr is None:
                        raise ValueError(f'{current}: no instructions found in {path}')
                    functions[current] = (first_addr, count * 4)
                    current = None
                    inner = set()
                elif current is not None and name in inner:
                    inner.remove(name)
                continue
            if current is not None:
                match = INSN_COMMENT.search(line)
                if match:
                    addr = int(match.group(2), 16)
                    if first_addr is None:
                        first_addr = addr
                        expected_addr = addr + 4
                        count = 1
                    else:
                        if addr != expected_addr:
                            raise ValueError(
                                f'{current}: non-consecutive address 0x{addr:08X} '
                                f'(expected 0x{expected_addr:08X})'
                            )
                        expected_addr += 4
                        count += 1
        if current is not None:
            raise ValueError(f'{current}: missing endlabel in {path}')
    return functions


def report_functions(retail, base, built) -> list:
    """Pair retail (address, size) and built (offset, size) maps into match_report.py input dicts sorted by retail address."""
    rows = []
    for name, (retail_addr, retail_size) in sorted(retail.items(), key=lambda kv: (kv[1][0], kv[0])):
        if name in built:
            built_offset, built_size = built[name]
        else:
            built_offset, built_size = 0, 0
        rows.append({
            'name': name,
            'retail_offset': retail_addr - base,
            'built_offset': built_offset,
            'retail_size': retail_size,
            'built_size': built_size,
        })
    return rows
