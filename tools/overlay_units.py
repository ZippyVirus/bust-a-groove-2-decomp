"""What the overlay_diff unit files share: prototypes with retail addresses, and a routine's stubs.

A prototype line is `int F(args);   /* 80xxxxxx */`. The stubs of a routine are the targets of every `jal` in its
retail bytes, with argument widths read from those prototypes.
"""
import csv
import re
import struct

WIDTHS = {'u8': 8, 's8': 8, 'char': 8, 'u16': 16, 's16': 16, 'short': 16}
PROTOTYPE = re.compile(r'^([\w ]+?[\s\*]+)(\w+)\s*\(([^;{]*)\)\s*;\s*/\*\s*(80[0-9A-F]{6})\s*\*/', re.M | re.S)


def width(param):
    if '*' in param:
        return 32
    words = [w for w in param.split() if w != 'const']
    return WIDTHS.get(words[0] if words else 'int', 32)


def prototypes(headers):
    """name -> (address, argument widths, return width; 0 for void)."""
    out = {}
    for header in headers:
        for result, name, params, address in PROTOTYPE.findall(header.read_text(encoding='utf-8')):
            params = [p.strip() for p in params.split(',') if p.strip() not in ('', 'void')]
            ret = 0 if result.strip() == 'void' else width(result.strip())
            out[name] = (int(address, 16), tuple(width(p) for p in params), ret)
    return out


def ledger(path, names=None):
    """name -> (address, bytes) from a retail_ledger.csv (only `names` if given)."""
    with path.open(encoding='utf-8', newline='') as f:
        return {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)
                if names is None or r['name'] in names}


def defined(sources, ledger_):
    """routine name -> the source file of `sources` that defines it."""
    out = {}
    for source in sorted(sources):
        for name in re.findall(r'^[A-Za-z][\w \*]*?\b(\w+)\([^;{]*\)\s*\{', source.read_text(encoding='utf-8'), re.M):
            if name in ledger_:
                out[name] = source
    return out


def callees(image, ledger_, protos, name):
    """{callee: (address, argument widths)} for every jal in `name`'s retail bytes."""
    by_address = {v[0]: k for k, v in protos.items()}
    start, size = ledger_[name]
    out = {}
    for a in range(start, start + size, 4):
        word = struct.unpack_from('<I', image, a & 0x1FFFFF)[0]
        if word >> 26 == 3:
            target = 0x80000000 | (word & 0x3FFFFFF) << 2
            callee = by_address.get(target)
            if callee is None:
                raise SystemExit(f'{name}: retail calls {target:08X}, which has no prototype')
            out[callee] = (target, protos[callee][1])
    return out


CFLAGS = ['-fno-inline', '-fno-inline-small-functions', '-fno-inline-functions-called-once', '-fno-ipa-sra',
          '-fno-ipa-cp', '-fno-ipa-ra', '-fno-ipa-icf', '-fno-ipa-pure-const']
