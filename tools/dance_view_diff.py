"""Differential harness: retail C (src/dance_view_retail/dance_view_retail.c) vs retail BUST2.BIN row 6.

Compiles the retail C reconstruction into a single .text blob at 0x80180000 using the GNU mipsel toolchain,
loads both the untouched retail Dance View overlay (0x8008F6C0) and the C blob into two Unicorn MIPS machines,
and compares call logs and RAM below the stack after DanceView_Init and after DanceView_Start.

Usage:
    python3 tools/dance_view_diff.py path/to/BUST2.BIN
    python3 tools/dance_view_diff.py                     # falls back to extracted/USA/BUST2.BIN via project_file
"""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))

import bag2_decomp  # noqa: E402

SOURCE = ROOT / 'src/dance_view_retail/dance_view_retail.c'
ROW_INDEX = 6
DBI_HEADER_SIZE = 12

RAM = 0x80000000
RAM_SIZE = 0x200000
OVERLAY_BASE = 0x8008F6C0
BLOB_BASE = 0x80180000
STACK_LO = 0x801FF000
STACK_TOP = 0x801FFF00
RETURN = 0x80000100
MAX_STEPS = 200000

RETAIL_INIT = 0x80091C30
RETAIL_START = 0x80091D5C

STUBS = {
    0x8001DFAC: 'Unknown_8001DFAC',
    0x80033324: 'Scene_LoadStep',
    0x80013E50: 'Unknown_80013E50',
    0x80029088: 'Actor_BindData',
    0x80035BE0: 'Xa_Prepare',
    0x80035760: 'Xa_Play',
    0x80035AA8: 'Unknown_80035AA8',
}
STUB_ARGS = {
    'Unknown_8001DFAC': 2,
    'Scene_LoadStep': 1,
    'Unknown_80013E50': 0,
    'Actor_BindData': 2,
    'Xa_Prepare': 1,
    'Xa_Play': 2,
    'Unknown_80035AA8': 1,
}

ACTIVE_SIDE = 0x8005FBB8
PLAYER_CHAR = 0x8005FB90
COSTUME = 0x8005FB58
LANGUAGE = 0x8005E6C0
ACTOR_DATA = 0x80060E30
STAGE_OBJECT = 0x8008A2C8
STAGE_KIND = 0x8008A308
XA_TRACK = 0x8008A350
STAGE_CLIP_TABLE = 0x80100000

NONZERO_ACTOR_DATA = (0x11110001, 0x22220002, 0x33330003, 0x44440004)
DIRTY_RANGES = (
    (0x8005F7C0, 0x8005FC90),
    (0x8006EE78, 0x8006EE7C),
    (0x8008A304, 0x8008A31C),
    (0x800925C0, 0x80092820),
)


def resolve_toolchain():
    tools = bag2_decomp.toolchain()
    resolved = {}
    for name, path in tools.items():
        if not path.exists() and path.suffix == '.exe' and path.with_suffix('').exists():
            resolved[name] = path.with_suffix('')
        else:
            resolved[name] = path
    return resolved


def load_retail_overlay(archive_path):
    data = Path(archive_path).read_bytes()
    if data[:4] != b'DF2_':
        raise ValueError(f'{archive_path}: expected DF2_ archive header')
    rows = bag2_decomp.archive_rows(data)
    if ROW_INDEX >= len(rows):
        raise ValueError(f'{archive_path}: archive has only {len(rows)} rows (need row {ROW_INDEX})')
    offset, size = rows[ROW_INDEX]
    entry = data[offset:offset + size]
    if entry[:4] != b'DBI_' or len(entry) <= DBI_HEADER_SIZE:
        raise ValueError(f'{archive_path}: row {ROW_INDEX} is not a valid DBI_ overlay')
    overlay = entry[DBI_HEADER_SIZE:]
    expected = bag2_decomp.PROGRAMS['dance_view_retail']['sha1']
    if hashlib.sha1(overlay).hexdigest() != expected:
        raise ValueError(f'{archive_path}: row {ROW_INDEX} differs from USA retail')
    return overlay


def build_retail_blob(source_path=SOURCE):
    """Compile and link dance_view_retail.c as a single .text blob at BLOB_BASE.

    Returns (blob_bytes, c_init_addr, c_start_addr).
    """
    tools = resolve_toolchain()
    with tempfile.TemporaryDirectory(prefix='dance_view_diff_') as tmp:
        tmp_dir = Path(tmp)
        obj = tmp_dir / 'dance_view_retail.o'
        elf = tmp_dir / 'dance_view_retail.elf'
        bin_path = tmp_dir / 'dance_view_retail.bin'

        subprocess.run(
            [str(tools['gcc']), *bag2_decomp.GCC_FLAGS, '-c', str(source_path), '-o', str(obj)],
            cwd=ROOT,
            check=True,
        )
        defsyms = [f'--defsym={name}=0x{addr:08X}' for addr, name in sorted(STUBS.items())]
        subprocess.run(
            [
                str(tools['ld']), '-EL', '-nostdlib', '-e', 'DanceView_Init',
                '-Ttext', f'0x{BLOB_BASE:08X}', *defsyms, str(obj), '-o', str(elf),
            ],
            cwd=ROOT,
            check=True,
        )
        nm_out = subprocess.run(
            [str(tools['nm']), '--defined-only', str(elf)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=True,
        ).stdout
        symbols = {}
        for line in nm_out.splitlines():
            parts = line.split()
            if len(parts) >= 3:
                symbols[parts[2]] = int(parts[0], 16) & 0xFFFFFFFF
        for required in ('DanceView_Init', 'DanceView_Start'):
            if required not in symbols:
                raise RuntimeError(f'{required} not found in linked ELF symbols')

        subprocess.run(
            [str(tools['objcopy']), '-O', 'binary', '-j', '.text', str(elf), str(bin_path)],
            cwd=ROOT,
            check=True,
        )
        blob = bin_path.read_bytes()
        if not blob:
            raise RuntimeError('extracted .text blob is empty')
        if BLOB_BASE + len(blob) > STACK_LO:
            raise RuntimeError(f'blob (0x{len(blob):X} bytes) overlaps stack at 0x{STACK_LO:08X}')
        return blob, symbols['DanceView_Init'], symbols['DanceView_Start']


def _load_unicorn():
    try:
        from unicorn import (
            UC_ARCH_MIPS,
            UC_HOOK_CODE,
            UC_MODE_LITTLE_ENDIAN,
            UC_MODE_MIPS32,
            Uc,
        )
        from unicorn.mips_const import (
            UC_MIPS_REG_A0,
            UC_MIPS_REG_A1,
            UC_MIPS_REG_PC,
            UC_MIPS_REG_RA,
            UC_MIPS_REG_SP,
            UC_MIPS_REG_V0,
        )
    except ImportError as exc:
        raise SystemExit(f'unicorn is required to run the differential harness: {exc}')
    return {
        'Uc': Uc,
        'UC_ARCH_MIPS': UC_ARCH_MIPS,
        'UC_MODE_MIPS32': UC_MODE_MIPS32,
        'UC_MODE_LITTLE_ENDIAN': UC_MODE_LITTLE_ENDIAN,
        'UC_HOOK_CODE': UC_HOOK_CODE,
        'UC_MIPS_REG_A0': UC_MIPS_REG_A0,
        'UC_MIPS_REG_A1': UC_MIPS_REG_A1,
        'UC_MIPS_REG_PC': UC_MIPS_REG_PC,
        'UC_MIPS_REG_RA': UC_MIPS_REG_RA,
        'UC_MIPS_REG_SP': UC_MIPS_REG_SP,
        'UC_MIPS_REG_V0': UC_MIPS_REG_V0,
    }


class Machine:
    def __init__(self, uc_mod, overlay, blob):
        self.u = uc_mod
        self.uc = uc_mod['Uc'](
            uc_mod['UC_ARCH_MIPS'],
            uc_mod['UC_MODE_MIPS32'] + uc_mod['UC_MODE_LITTLE_ENDIAN'],
        )
        self.uc.mem_map(0, RAM_SIZE)
        self.put(OVERLAY_BASE, overlay)
        self.put(BLOB_BASE, blob)
        self.calls = []
        for address in STUBS:
            self.put(address, struct.pack('<II', 0x03E00008, 0))  # jr $ra; nop
        self.uc.hook_add(uc_mod['UC_HOOK_CODE'], self._on_stub, begin=min(STUBS), end=max(STUBS))
        self.put(STAGE_OBJECT, struct.pack('<I', STAGE_KIND))
        self.put(STAGE_KIND + 0xA4, struct.pack('<I', STAGE_CLIP_TABLE))
        self.put(
            STAGE_CLIP_TABLE,
            b''.join(struct.pack('<I', 0x80110000 + 16 * k) for k in range(64)),
        )

    def _on_stub(self, uc, address, size, user):
        name = STUBS.get(address)
        if name is None:
            return
        a0 = uc.reg_read(self.u['UC_MIPS_REG_A0']) & 0xFFFFFFFF
        a1 = uc.reg_read(self.u['UC_MIPS_REG_A1']) & 0xFFFFFFFF
        self.calls.append((name, a0, a1)[:1 + STUB_ARGS[name]])
        if name == 'Xa_Play':
            uc.mem_write(XA_TRACK & 0x1FFFFFFF, struct.pack('<h', a0 & 0xFF))
        uc.reg_write(self.u['UC_MIPS_REG_V0'], 0)

    def put(self, address, data):
        self.uc.mem_write(address & 0x1FFFFFFF, bytes(data))

    def get(self, address, length):
        return bytes(self.uc.mem_read(address & 0x1FFFFFFF, length))

    def seed_dirty(self, fill=0xA5):
        for start, stop in DIRTY_RANGES:
            self.put(start, bytes([fill]) * (stop - start))

    def setup(self, side, char, costume, language, actor_data=NONZERO_ACTOR_DATA):
        other_char = (char + 1) % 12
        chars = (char, other_char) if side == 0 else (other_char, char)
        costumes = (costume, costume ^ 1) if side == 0 else (costume ^ 1, costume)
        self.put(ACTIVE_SIDE, bytes((side,)))
        self.put(PLAYER_CHAR, struct.pack('<ii', *chars))
        self.put(COSTUME, bytes(costumes))
        self.put(LANGUAGE, bytes((language,)))
        self.put(ACTOR_DATA, struct.pack('<4I', *actor_data))

    def call(self, entry):
        self.uc.reg_write(self.u['UC_MIPS_REG_SP'], STACK_TOP)
        self.uc.reg_write(self.u['UC_MIPS_REG_RA'], RETURN)
        self.uc.emu_start(entry, RETURN, count=MAX_STEPS)
        pc = self.uc.reg_read(self.u['UC_MIPS_REG_PC']) & 0xFFFFFFFF
        if pc != RETURN:
            raise RuntimeError(
                f'execution from 0x{entry:08X} stopped at 0x{pc:08X} instead of RETURN (0x{RETURN:08X})'
            )

    def snapshot(self):
        return self.get(RAM, STACK_LO - RAM)


def compare_phase(phase, retail_m, c_m):
    errors = []
    if retail_m.calls != c_m.calls:
        errors.append(f'{phase} call log mismatch: retail={retail_m.calls} c={c_m.calls}')
    retail_mem = retail_m.snapshot()
    c_mem = c_m.snapshot()
    if retail_mem != c_mem:
        diffs = [(RAM + i, rb, cb) for i, (rb, cb) in enumerate(zip(retail_mem, c_mem)) if rb != cb]
        sample = ', '.join(f'0x{addr:08X}: retail=0x{rb:02X} c=0x{cb:02X}' for addr, rb, cb in diffs[:8])
        more = f' (+{len(diffs) - 8} more)' if len(diffs) > 8 else ''
        errors.append(f'{phase} RAM mismatch ({len(diffs)} bytes): {sample}{more}')
    return errors


def run_case(uc_mod, overlay, blob, c_init, c_start, side, char, costume, language, actor_data, dirty):
    retail_m = Machine(uc_mod, overlay, blob)
    c_m = Machine(uc_mod, overlay, blob)
    for machine in (retail_m, c_m):
        if dirty:
            machine.seed_dirty()
        machine.setup(side, char, costume, language, actor_data=actor_data)

    try:
        retail_m.call(RETAIL_INIT)
        c_m.call(c_init)
    except Exception as exc:
        return [f'Init execution error: {exc}']

    errors = compare_phase('Init', retail_m, c_m)
    if errors:
        return errors

    retail_m.calls.clear()
    c_m.calls.clear()

    try:
        retail_m.call(RETAIL_START)
        c_m.call(c_start)
    except Exception as exc:
        return [f'Start execution error: {exc}']

    return compare_phase('Start', retail_m, c_m)


def build_test_cases():
    cases = []
    for char in range(12):
        for side in (0, 1):
            for costume in (0, 1):
                for language in (0, 1):
                    cases.append((
                        f'char={char:02d} side={side + 1}P costume={costume} lang={language}',
                        side, char, costume, language, NONZERO_ACTOR_DATA, False,
                    ))
    for side, char, costume, language in (
        (0, 0, 0, 0),
        (1, 3, 1, 1),
        (0, 11, 1, 0),
    ):
        cases.append((
            f'dirty char={char:02d} side={side + 1}P costume={costume} lang={language}',
            side, char, costume, language, NONZERO_ACTOR_DATA, True,
        ))
    return cases


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument(
        'archive',
        nargs='?',
        default=None,
        help='Path to retail USA BUST2.BIN (default: extracted/USA/BUST2.BIN via project_file)',
    )
    parser.add_argument(
        '--source',
        default=str(SOURCE),
        help='Path to retail C source (default: src/dance_view_retail/dance_view_retail.c)',
    )
    args = parser.parse_args(argv)

    archive_path = Path(args.archive) if args.archive else bag2_decomp.project_file('extracted/USA/BUST2.BIN')
    overlay = load_retail_overlay(archive_path)
    blob, c_init, c_start = build_retail_blob(Path(args.source))
    uc_mod = _load_unicorn()

    print(
        f'Loaded retail row {ROW_INDEX} ({len(overlay)} bytes at 0x{OVERLAY_BASE:08X}) and '
        f'C blob ({len(blob)} bytes at 0x{BLOB_BASE:08X}; '
        f'Init=0x{c_init:08X}, Start=0x{c_start:08X})'
    )

    cases = build_test_cases()
    passed = 0
    failed = 0
    for label, side, char, costume, language, actor_data, dirty in cases:
        errors = run_case(
            uc_mod, overlay, blob, c_init, c_start,
            side=side, char=char, costume=costume, language=language,
            actor_data=actor_data, dirty=dirty,
        )
        if errors:
            failed += 1
            print(f'FAIL  {label}')
            for err in errors:
                print(f'      {err}')
        else:
            passed += 1
            print(f'PASS  {label}')

    print(f'Summary: {passed}/{len(cases)} passed, {failed} failed')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
