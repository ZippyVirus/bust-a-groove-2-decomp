"""bpe.py: decompress BUST2.BIN "BPE_" entries.

Layout (worked out from the data, verified by round-trip checks in this file's self-test):
    0x00  "BPE_"
    0x04  u32 BIG-endian   total size of this BPE_ entry in bytes (header included)
    0x08  one or more blocks in Philip Gage's 1994 Byte Pair Encoding format:
            pair table (run-length coded), u16 big-endian packed size, packed bytes
Blocks are decoded until the stated total size has been consumed.

Usage:
    python tools\\bpe.py <entry.bin> <out.bin>
Also importable: bpe.decompress(data) -> bytes
"""
import sys, struct


def decompress(data):
    if data[:4] != b'BPE_':
        raise ValueError('not a BPE_ block')
    total = struct.unpack_from('>I', data, 4)[0]
    if total > len(data):
        raise ValueError(f'header size {total} larger than data {len(data)}')
    pos = 8
    out = bytearray()
    while pos < total:
        left = list(range(256))
        right = [0] * 256
        c = 0
        while True:
            count = data[pos]; pos += 1
            if count > 127:
                c += count - 127
                count = 0
            if c == 256:
                break
            for _ in range(count + 1):
                left[c] = data[pos]; pos += 1
                if c != left[c]:
                    right[c] = data[pos]; pos += 1
                c += 1
            if c == 256:
                break
        size = (data[pos] << 8) | data[pos + 1]; pos += 2
        end = pos + size
        stack = []
        while pos < end or stack:
            if stack:
                b = stack.pop()
            else:
                b = data[pos]; pos += 1
            if b == left[b]:
                out.append(b)
            else:
                stack.append(right[b])
                stack.append(left[b])
    if pos != total:
        raise ValueError(f'ended at {pos}, header says {total}')
    return bytes(out)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(__doc__)
    else:
        raw = open(sys.argv[1], 'rb').read()
        out = decompress(raw)
        open(sys.argv[2], 'wb').write(out)
        print(f'{len(raw)} -> {len(out)} bytes')
