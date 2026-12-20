"""bust2inv.py: inventory everything inside BUST2.BIN, recursively.

Container formats handled (all verified on USA and JPN):
  DF2_  top-level archive: count, then count x (offset, size)
  DFS_  sub-archive, same layout (offsets relative to the DFS_ start)
  BPE_  compressed entry (Byte Pair Encoding, see tools/bpe.py); decompressed and walked
Leaf types recognised by their magic (identification only; contents not decoded):
  DBI_  code overlay: 12-byte header, then MIPS code+data loaded at RAM 0x8008F6C0 (USA)
  TIM   PlayStation texture/image (first word 0x10)
  VAB   sound bank ("pBAV")
  SEQ   sequence ("pQES")
  SEDT  unknown "SEDT" block
  other first 4 bytes shown in hex

Usage:
    python tools\\bust2inv.py <BUST2.BIN>                 summary
    python tools\\bust2inv.py <BUST2.BIN> --csv out.csv   full list (one row per item, with path)
    python tools\\bust2inv.py <BUST2.BIN> --overlays      list code overlays with a few strings each
"""
import sys, struct, re, csv, os, collections, importlib.util

_here = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('bpe', os.path.join(_here, 'bpe.py'))
bpe = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(bpe)

TIM_FLAGS = {0, 1, 2, 3, 8, 9}


def kind(b):
    m = b[:4]
    if m in (b'DF2_', b'DFS_', b'BPE_', b'DBI_', b'SEDT'):
        return m.decode()
    if m == b'pBAV':
        return 'VAB'
    if m == b'pQES':
        return 'SEQ'
    if len(b) >= 8 and struct.unpack_from('<I', b, 0)[0] == 0x10 and struct.unpack_from('<I', b, 4)[0] in TIM_FLAGS:
        return 'TIM'
    return 'raw:' + m.hex()


def table(b):
    n = struct.unpack_from('<I', b, 4)[0]
    if n == 0 or n > 4096 or 8 + 8 * n > len(b):
        return None
    out = []
    for i in range(n):
        off, size = struct.unpack_from('<II', b, 8 + 8 * i)
        if off + size > len(b):
            return None
        out.append((off, size))
    return out


def walk(b, path, rows, depth=0):
    k = kind(b)
    rows.append((path, k, len(b), b))
    if k in ('DF2_', 'DFS_'):
        t = table(b)
        if t is None:
            rows[-1] = (path, k + '(bad table)', len(b), b)
            return
        for i, (off, size) in enumerate(t):
            walk(b[off:off + size], f'{path}/{i}', rows, depth + 1)
    elif k == 'BPE_':
        try:
            walk(bpe.decompress(b), path + '/bpe', rows, depth + 1)
        except Exception as e:
            rows[-1] = (path, 'BPE_(error: %s)' % e, len(b), b)


def strings(b, n=6):
    s = [m.group().decode() for m in re.finditer(rb'[A-Za-z][A-Za-z0-9 _\-\.\\;]{4,}', b)]
    return s[:n]


def main():
    if len(sys.argv) < 2:
        print(__doc__); return
    data = open(sys.argv[1], 'rb').read()
    rows = []
    walk(data, '', rows)
    if '--csv' in sys.argv:
        out = sys.argv[sys.argv.index('--csv') + 1]
        with open(out, 'w', newline='') as f:
            w = csv.writer(f)
            w.writerow(['path', 'type', 'size'])
            for p, k, size, _ in rows:
                w.writerow([p or '/', k, size])
        print('wrote', out)
    if '--overlays' in sys.argv:
        for p, k, size, b in rows:
            if k == 'DBI_':
                print(f'{p:14s} {size:8d}  {strings(b)}')
        return
    c = collections.Counter(k if not k.startswith('raw:') else 'other' for _, k, _, _ in rows)
    leaves = [r for r in rows if r[1] not in ('DF2_', 'DFS_', 'BPE_')]
    print(f'{len(rows)} items ({len(leaves)} leaves)')
    for k, n in c.most_common():
        print(f'  {k:10s} {n}')


if __name__ == '__main__':
    main()
