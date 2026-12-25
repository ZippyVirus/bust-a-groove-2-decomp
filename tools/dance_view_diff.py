"""Differential harness: retail C (src/dance_view_retail/dance_view_retail.c) vs retail BUST2.BIN row 6.

Compiles the retail C reconstruction into a single .text blob at 0x80180000 using the GNU mipsel toolchain,
loads both the untouched retail Dance View overlay (0x8008F6C0) and the C blob into two Unicorn MIPS machines,
and compares call logs, return values, and RAM below the stack for DanceView_Init, DanceView_Start,
DanceView_ClipAvailable, DanceView_AimCamera, DanceView_FreeCameraPad, and DanceView_FreeCameraPlace.

Usage:
    python3 tools/dance_view_diff.py path/to/BUST2.BIN
    python3 tools/dance_view_diff.py                     # falls back to extracted/USA/BUST2.BIN via project_file
"""
import argparse
import hashlib
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
import zlib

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
RETAIL_CLIP_AVAILABLE = 0x8008F988
RETAIL_AIM_CAMERA = 0x8008FA08
RETAIL_FREE_CAMERA_PAD = 0x8009067C
RETAIL_FREE_CAMERA_PAD_STOPS = (0x80090948, 0x8009094C, 0x80090950)
RETAIL_FREE_CAMERA_PLACE = 0x80091A5C
RETAIL_FREE_CAMERA_PLACE_STOP = 0x80091C00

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

CAMERA_STUBS = {
    0x800452DC: 'SquareRoot0',
    0x8004765C: 'ratan2',
    0x80014584: 'Camera_Reset',
    0x8001EEF8: 'Matrix_FromAngles',
    0x80045D7C: 'ApplyMatrixSV',
}
CAMERA_DATA_SYMS = {
    0x80052B48: 'g_EndPoseCount',
    0x80052B5C: 'g_SoloClipCount',
    0x80052B70: 'g_FeverClipCount',
    0x8005E4A8: 'g_CameraTarget',
    0x8005E530: 'g_CameraAngles',
    0x8005E538: 'g_CameraPos',
}
REQUIRED_FUNCS = (
    'DanceView_Init',
    'DanceView_Start',
    'DanceView_ClipAvailable',
    'DanceView_AimCamera',
    'DanceView_FreeCameraPad',
    'DanceView_FreeCameraPlace',
)

ACTIVE_SIDE = 0x8005FBB8
PLAYER_CHAR = 0x8005FB90
COSTUME = 0x8005FB58
LANGUAGE = 0x8005E6C0
ACTOR_DATA = 0x80060E30
STAGE_OBJECT = 0x8008A2C8
STAGE_KIND = 0x8008A308
XA_TRACK = 0x8008A350
STAGE_CLIP_TABLE = 0x80100000

END_POSE_COUNT = 0x80052B48
SOLO_CLIP_COUNT = 0x80052B5C
FEVER_CLIP_COUNT = 0x80052B70
CAMERA_TARGET = 0x8005E4A8
CAMERA_ANGLES = 0x8005E530
CAMERA_POS = 0x8005E538
PAD_BASE = 0x8005FD60
FRAME_STEP = 0x8006EE8C
PAUSE_MENU_OPEN = 0x8008A322
DV_ZOOM_MAX = 0x80092458
DV_ZOOM_MIN = 0x80092470
DV_CAMERA_MODE = 0x800927C5
DV_YAW = 0x800927C6
DV_PITCH = 0x800927C8
DV_DISTANCE = 0x800927CA
DV_DISPLAY = 0x800927F8
DV_CAMERA_NO = 0x80092800
AIM_TARGET_ADDR = 0x80100400
DANCER_OBJS = (0x80120000, 0x80122000, 0x80124000, 0x80126000)
CLOBBER_VALUE = 0xDEAD0000
CLOBBER_REG_KEYS = (
    'UC_MIPS_REG_AT',
    'UC_MIPS_REG_V1',
    'UC_MIPS_REG_A0',
    'UC_MIPS_REG_A1',
    'UC_MIPS_REG_A2',
    'UC_MIPS_REG_A3',
    'UC_MIPS_REG_T0',
    'UC_MIPS_REG_T1',
    'UC_MIPS_REG_T2',
    'UC_MIPS_REG_T3',
    'UC_MIPS_REG_T4',
    'UC_MIPS_REG_T5',
    'UC_MIPS_REG_T6',
    'UC_MIPS_REG_T7',
    'UC_MIPS_REG_T8',
    'UC_MIPS_REG_T9',
)
CAMERA_CHECK_RANGES = (
    (0x8005E400, 0x8005E600),
    (0x8005FB00, 0x8005FE00),
    (0x80060E00, 0x80060F00),
    (0x80092000, 0x80092900),
)
PAD_HELD_BITS = (0x8000, 0x4000, 0x2000, 0x1000, 0x8, 0x2)
PAD_PRESSED_BITS = (0x20, 0x40)
PITCH_LIMITS = (0, -0x100, 0x380, -0x380)
SPECIAL_CHARS = (10, 12, 14, 16)
CAMERA_SEED = 20261224
MAX_GROUP_FAILURES = 5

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

    Returns (blob_bytes, symbols_dict).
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
        all_defsyms = {**STUBS, **CAMERA_STUBS, **CAMERA_DATA_SYMS}
        defsyms = [f'--defsym={name}=0x{addr:08X}' for addr, name in sorted(all_defsyms.items())]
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
        for required in REQUIRED_FUNCS:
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
        return blob, {name: symbols[name] for name in REQUIRED_FUNCS}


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
            UC_MIPS_REG_A2,
            UC_MIPS_REG_A3,
            UC_MIPS_REG_AT,
            UC_MIPS_REG_PC,
            UC_MIPS_REG_RA,
            UC_MIPS_REG_S5,
            UC_MIPS_REG_S7,
            UC_MIPS_REG_SP,
            UC_MIPS_REG_T0,
            UC_MIPS_REG_T1,
            UC_MIPS_REG_T2,
            UC_MIPS_REG_T3,
            UC_MIPS_REG_T4,
            UC_MIPS_REG_T5,
            UC_MIPS_REG_T6,
            UC_MIPS_REG_T7,
            UC_MIPS_REG_T8,
            UC_MIPS_REG_T9,
            UC_MIPS_REG_V0,
            UC_MIPS_REG_V1,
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
        'UC_MIPS_REG_A2': UC_MIPS_REG_A2,
        'UC_MIPS_REG_A3': UC_MIPS_REG_A3,
        'UC_MIPS_REG_AT': UC_MIPS_REG_AT,
        'UC_MIPS_REG_PC': UC_MIPS_REG_PC,
        'UC_MIPS_REG_RA': UC_MIPS_REG_RA,
        'UC_MIPS_REG_S5': UC_MIPS_REG_S5,
        'UC_MIPS_REG_S7': UC_MIPS_REG_S7,
        'UC_MIPS_REG_SP': UC_MIPS_REG_SP,
        'UC_MIPS_REG_T0': UC_MIPS_REG_T0,
        'UC_MIPS_REG_T1': UC_MIPS_REG_T1,
        'UC_MIPS_REG_T2': UC_MIPS_REG_T2,
        'UC_MIPS_REG_T3': UC_MIPS_REG_T3,
        'UC_MIPS_REG_T4': UC_MIPS_REG_T4,
        'UC_MIPS_REG_T5': UC_MIPS_REG_T5,
        'UC_MIPS_REG_T6': UC_MIPS_REG_T6,
        'UC_MIPS_REG_T7': UC_MIPS_REG_T7,
        'UC_MIPS_REG_T8': UC_MIPS_REG_T8,
        'UC_MIPS_REG_T9': UC_MIPS_REG_T9,
        'UC_MIPS_REG_V0': UC_MIPS_REG_V0,
        'UC_MIPS_REG_V1': UC_MIPS_REG_V1,
    }


class Machine:
    def __init__(self, uc_mod, overlay, blob, extra_stubs=None):
        self.u = uc_mod
        self.uc = uc_mod['Uc'](
            uc_mod['UC_ARCH_MIPS'],
            uc_mod['UC_MODE_MIPS32'] + uc_mod['UC_MODE_LITTLE_ENDIAN'],
        )
        self.uc.mem_map(0, RAM_SIZE)
        self.put(OVERLAY_BASE, overlay)
        self.put(BLOB_BASE, blob)
        self.calls = []
        self.extra_stubs = dict(extra_stubs) if extra_stubs else {}
        all_stubs = {**STUBS, **self.extra_stubs}
        for address in all_stubs:
            self.put(address, struct.pack('<II', 0x03E00008, 0))  # jr $ra; nop
        self.uc.hook_add(uc_mod['UC_HOOK_CODE'], self._on_stub, begin=min(all_stubs), end=max(all_stubs))
        self.put(STAGE_OBJECT, struct.pack('<I', STAGE_KIND))
        self.put(STAGE_KIND + 0xA4, struct.pack('<I', STAGE_CLIP_TABLE))
        self.put(
            STAGE_CLIP_TABLE,
            b''.join(struct.pack('<I', 0x80110000 + 16 * k) for k in range(64)),
        )

    def _clobber_caller_saved(self, uc):
        for key in CLOBBER_REG_KEYS:
            uc.reg_write(self.u[key], CLOBBER_VALUE)

    def _on_stub(self, uc, address, size, user):
        address &= 0xFFFFFFFF
        name = STUBS.get(address)
        if name is not None:
            a0 = uc.reg_read(self.u['UC_MIPS_REG_A0']) & 0xFFFFFFFF
            a1 = uc.reg_read(self.u['UC_MIPS_REG_A1']) & 0xFFFFFFFF
            self.calls.append((name, a0, a1)[:1 + STUB_ARGS[name]])
            if name == 'Xa_Play':
                uc.mem_write(XA_TRACK & 0x1FFFFFFF, struct.pack('<h', a0 & 0xFF))
            uc.reg_write(self.u['UC_MIPS_REG_V0'], 0)
            return

        name = self.extra_stubs.get(address)
        if name is None:
            return
        a0 = uc.reg_read(self.u['UC_MIPS_REG_A0']) & 0xFFFFFFFF
        a1 = uc.reg_read(self.u['UC_MIPS_REG_A1']) & 0xFFFFFFFF
        a2 = uc.reg_read(self.u['UC_MIPS_REG_A2']) & 0xFFFFFFFF

        if name == 'SquareRoot0':
            self.calls.append((name, a0))
            crc = zlib.crc32(struct.pack('<I', a0)) & 0xFFFFFFFF
            ret = crc & 0xFFFF
        elif name == 'ratan2':
            self.calls.append((name, a0, a1))
            crc = zlib.crc32(struct.pack('<II', a0, a1)) & 0xFFFFFFFF
            ret = ((crc & 0xFFF) - 0x800) & 0xFFFFFFFF
        elif name == 'Camera_Reset':
            self.calls.append((name,))
            ret = 0
        elif name == 'Matrix_FromAngles':
            angles = self.get(a0, 6)
            self.calls.append((name, angles))
            crc = zlib.crc32(angles) & 0xFFFFFFFF
            out = (struct.pack('<I', crc) * 5)[:18] + (b'\x00' * 14)
            self.put(a1, out)
            ret = 0
        elif name == 'ApplyMatrixSV':
            mat = self.get(a0, 32)
            vec = self.get(a1, 6)
            self.calls.append((name, mat, vec))
            payload = mat + vec
            crc1 = zlib.crc32(payload) & 0xFFFFFFFF
            crc2 = zlib.crc32(payload, crc1) & 0xFFFFFFFF
            self.put(a2, struct.pack('<IH', crc1, crc2 & 0xFFFF))
            ret = 0
        else:
            return

        uc.reg_write(self.u['UC_MIPS_REG_V0'], ret)
        self._clobber_caller_saved(uc)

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

    def call(self, entry, until=RETURN, regs=None):
        self.uc.reg_write(self.u['UC_MIPS_REG_SP'], STACK_TOP)
        self.uc.reg_write(self.u['UC_MIPS_REG_RA'], RETURN)
        if regs:
            for reg_key, val in regs.items():
                self.uc.reg_write(self.u[reg_key], val & 0xFFFFFFFF)

        if isinstance(until, int):
            self.uc.emu_start(entry, until, count=MAX_STEPS)
            pc = self.uc.reg_read(self.u['UC_MIPS_REG_PC']) & 0xFFFFFFFF
            if pc != until:
                target = f'RETURN (0x{RETURN:08X})' if until == RETURN else f'0x{until:08X}'
                raise RuntimeError(
                    f'execution from 0x{entry:08X} stopped at 0x{pc:08X} instead of {target}'
                )
        else:
            stops = set(until)

            def _on_stop(uc, address, size, user):
                if (address & 0xFFFFFFFF) in stops:
                    uc.emu_stop()

            handle = self.uc.hook_add(
                self.u['UC_HOOK_CODE'], _on_stop, begin=min(stops), end=max(stops),
            )
            try:
                self.uc.emu_start(entry, 0, count=MAX_STEPS)
            finally:
                self.uc.hook_del(handle)
            pc = self.uc.reg_read(self.u['UC_MIPS_REG_PC']) & 0xFFFFFFFF
            if pc not in stops:
                expected = ', '.join(f'0x{addr:08X}' for addr in sorted(stops))
                raise RuntimeError(
                    f'execution from 0x{entry:08X} stopped at 0x{pc:08X} instead of {{{expected}}}'
                )

        return self.uc.reg_read(self.u['UC_MIPS_REG_V0']) & 0xFFFFFFFF

    def snapshot(self):
        return self.get(RAM, STACK_LO - RAM)


def compare_phase(phase, retail_m, c_m, ranges=None):
    errors = []
    if retail_m.calls != c_m.calls:
        errors.append(f'{phase} call log mismatch: retail={retail_m.calls} c={c_m.calls}')
    if ranges is None:
        retail_mem = retail_m.snapshot()
        c_mem = c_m.snapshot()
        if retail_mem != c_mem:
            diffs = [(RAM + i, rb, cb) for i, (rb, cb) in enumerate(zip(retail_mem, c_mem)) if rb != cb]
            sample = ', '.join(f'0x{addr:08X}: retail=0x{rb:02X} c=0x{cb:02X}' for addr, rb, cb in diffs[:8])
            more = f' (+{len(diffs) - 8} more)' if len(diffs) > 8 else ''
            errors.append(f'{phase} RAM mismatch ({len(diffs)} bytes): {sample}{more}')
    else:
        diffs = []
        for start, stop in ranges:
            retail_mem = retail_m.get(start, stop - start)
            c_mem = c_m.get(start, stop - start)
            if retail_mem != c_mem:
                diffs.extend(
                    (start + i, rb, cb)
                    for i, (rb, cb) in enumerate(zip(retail_mem, c_mem))
                    if rb != cb
                )
        if diffs:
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


def _rand_bits(rng, bits):
    mask = 0
    for bit in bits:
        if rng.getrandbits(1):
            mask |= bit
    return mask


def _rand_pitch(rng):
    if rng.getrandbits(1):
        return rng.choice(PITCH_LIMITS) + rng.randint(-40, 40)
    return rng.randint(-0x400, 0x400)


def _rand_distance(rng, stage_kind, zoom_max, zoom_min):
    if rng.getrandbits(1):
        val = rng.choice((zoom_max[stage_kind], zoom_min[stage_kind])) + rng.randint(-300, 300)
        return max(-0x8000, min(0x7FFF, val))
    return rng.randint(500, 8000)


def _rand_char(rng):
    if rng.getrandbits(1):
        return rng.choice(SPECIAL_CHARS)
    return rng.randrange(20)


def _overlay_zoom_limits(overlay):
    max_off = DV_ZOOM_MAX - OVERLAY_BASE
    min_off = DV_ZOOM_MIN - OVERLAY_BASE
    zoom_max = struct.unpack_from('<12h', overlay, max_off)
    zoom_min = struct.unpack_from('<12h', overlay, min_off)
    return zoom_max, zoom_min


def run_clip_available_group(uc_mod, overlay, blob, c_addr, rng):
    name = 'DanceView_ClipAvailable'
    retail_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    c_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    end_tbl = bytes(rng.randint(0, 8) for _ in range(20))
    solo_tbl = bytes(rng.randint(0, 8) for _ in range(20))
    fever_tbl = bytes(rng.randint(0, 8) for _ in range(20))
    for machine in (retail_m, c_m):
        machine.put(END_POSE_COUNT, end_tbl)
        machine.put(SOLO_CLIP_COUNT, solo_tbl)
        machine.put(FEVER_CLIP_COUNT, fever_tbl)

    total = 20 * 0x80
    passed = 0
    failures = []
    for char in range(20):
        for clip in range(0x80):
            retail_m.calls.clear()
            c_m.calls.clear()
            regs = {'UC_MIPS_REG_A0': char, 'UC_MIPS_REG_A1': clip}
            try:
                rv_retail = retail_m.call(RETAIL_CLIP_AVAILABLE, regs=regs)
                rv_c = c_m.call(c_addr, regs=regs)
            except Exception as exc:
                if len(failures) < MAX_GROUP_FAILURES:
                    failures.append((f'char={char} clip=0x{clip:02X}', [f'execution error: {exc}']))
                continue
            errs = []
            if rv_retail != rv_c:
                errs.append(f'v0 mismatch: retail=0x{rv_retail:08X} c=0x{rv_c:08X}')
            if retail_m.calls != c_m.calls:
                errs.append(f'call log mismatch: retail={retail_m.calls} c={c_m.calls}')
            if errs:
                if len(failures) < MAX_GROUP_FAILURES:
                    failures.append((f'char={char} clip=0x{clip:02X}', errs))
            else:
                passed += 1

    retail_m.calls.clear()
    c_m.calls.clear()
    full_errs = compare_phase(f'{name} (full RAM)', retail_m, c_m)
    if full_errs and len(failures) < MAX_GROUP_FAILURES:
        failures.append(('end-of-group full snapshot', full_errs))
    return name, passed, total, failures, bool(full_errs)


def run_aim_camera_group(uc_mod, overlay, blob, c_addr, rng, count=500):
    name = 'DanceView_AimCamera'
    retail_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    c_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    passed = 0
    failures = []
    for idx in range(count):
        target = tuple(rng.randint(-20000, 20000) for _ in range(3))
        eye = tuple(rng.randint(-20000, 20000) for _ in range(3))
        target_bytes = struct.pack('<3i', *target)
        eye_bytes = struct.pack('<3i', *eye)
        for machine in (retail_m, c_m):
            machine.calls.clear()
            machine.put(AIM_TARGET_ADDR, target_bytes)
            machine.put(CAMERA_POS, eye_bytes)

        regs = {'UC_MIPS_REG_A0': AIM_TARGET_ADDR}
        try:
            retail_m.call(RETAIL_AIM_CAMERA, regs=regs)
            c_m.call(c_addr, regs=regs)
        except Exception as exc:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((f'case={idx} target={target} eye={eye}', [f'execution error: {exc}']))
            continue

        errs = compare_phase(name, retail_m, c_m, ranges=CAMERA_CHECK_RANGES)
        if errs:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((f'case={idx} target={target} eye={eye}', errs))
        else:
            passed += 1

    retail_m.calls.clear()
    c_m.calls.clear()
    full_errs = compare_phase(f'{name} (full RAM)', retail_m, c_m)
    if full_errs and len(failures) < MAX_GROUP_FAILURES:
        failures.append(('end-of-group full snapshot', full_errs))
    return name, passed, count, failures, bool(full_errs)


def run_free_camera_pad_group(uc_mod, overlay, blob, c_addr, rng, count=2000):
    name = 'DanceView_FreeCameraPad'
    zoom_max, zoom_min = _overlay_zoom_limits(overlay)
    retail_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    c_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    passed = 0
    failures = []
    for idx in range(count):
        side = rng.randrange(2)
        held = _rand_bits(rng, PAD_HELD_BITS)
        pressed = _rand_bits(rng, PAD_PRESSED_BITS)
        frame_step = rng.randint(0, 4)
        paused = 1 if rng.random() < 0.1 else 0
        stage_kind = rng.randrange(12)
        yaw = rng.randint(-0x8000, 0x7FFF)
        pitch = _rand_pitch(rng)
        dist = _rand_distance(rng, stage_kind, zoom_max, zoom_min)
        display = rng.randrange(2)
        cam_no = rng.randrange(4)

        pad_bytes = struct.pack('<HH', held, pressed)
        step_bytes = struct.pack('<i', frame_step)
        cam_no_bytes = struct.pack('<i', cam_no)
        state_bytes = struct.pack('<Bhhh', 1, yaw, pitch, dist)
        for machine in (retail_m, c_m):
            machine.calls.clear()
            machine.put(ACTIVE_SIDE, bytes((side,)))
            machine.put(PAD_BASE + 8 * side, pad_bytes)
            machine.put(FRAME_STEP, step_bytes)
            machine.put(PAUSE_MENU_OPEN, bytes((paused,)))
            machine.put(STAGE_KIND, bytes((stage_kind,)))
            machine.put(DV_CAMERA_MODE, state_bytes)
            machine.put(DV_DISPLAY, bytes((display,)))
            machine.put(DV_CAMERA_NO, cam_no_bytes)

        desc = (
            f'case={idx} side={side} held=0x{held:04X} pressed=0x{pressed:04X} '
            f'step={frame_step} pause={paused} stage={stage_kind} '
            f'yaw={yaw} pitch={pitch} dist={dist} disp={display} cam={cam_no}'
        )
        try:
            retail_m.call(
                RETAIL_FREE_CAMERA_PAD,
                until=RETAIL_FREE_CAMERA_PAD_STOPS,
                regs={'UC_MIPS_REG_S5': 0x80060000, 'UC_MIPS_REG_S7': 0x80090000},
            )
            c_m.call(c_addr)
        except Exception as exc:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((desc, [f'execution error: {exc}']))
            continue

        errs = compare_phase(name, retail_m, c_m, ranges=CAMERA_CHECK_RANGES)
        if errs:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((desc, errs))
        else:
            passed += 1

    retail_m.calls.clear()
    c_m.calls.clear()
    full_errs = compare_phase(f'{name} (full RAM)', retail_m, c_m)
    if full_errs and len(failures) < MAX_GROUP_FAILURES:
        failures.append(('end-of-group full snapshot', full_errs))
    return name, passed, count, failures, bool(full_errs)


def run_free_camera_place_group(uc_mod, overlay, blob, c_addr, rng, count=1000):
    name = 'DanceView_FreeCameraPlace'
    zoom_max, zoom_min = _overlay_zoom_limits(overlay)
    retail_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    c_m = Machine(uc_mod, overlay, blob, extra_stubs=CAMERA_STUBS)
    dancer_ptrs = struct.pack('<4I', *DANCER_OBJS)
    for machine in (retail_m, c_m):
        machine.put(ACTOR_DATA, dancer_ptrs)

    dancer_addr = DANCER_OBJS[0]
    retail_sp = STACK_TOP - 0x98
    passed = 0
    failures = []
    for idx in range(count):
        side = rng.randrange(2)
        stage_kind = rng.randrange(12)
        mode = 0 if rng.random() < 0.1 else 1
        yaw = rng.randint(-0x8000, 0x7FFF)
        pitch = _rand_pitch(rng)
        dist = _rand_distance(rng, stage_kind, zoom_max, zoom_min)
        target = tuple(rng.randint(-20000, 20000) for _ in range(3))
        eye = tuple(rng.randint(-20000, 20000) for _ in range(3))
        dancers = [
            (_rand_char(rng), rng.randint(-20000, 20000), rng.randint(-20000, 20000), rng.randint(-20000, 20000))
            for _ in DANCER_OBJS
        ]

        state_bytes = struct.pack('<Bhhh', mode, yaw, pitch, dist)
        target_bytes = struct.pack('<3i', *target)
        eye_bytes = struct.pack('<3i', *eye)
        for machine in (retail_m, c_m):
            machine.calls.clear()
            machine.put(ACTIVE_SIDE, bytes((side,)))
            machine.put(STAGE_KIND, bytes((stage_kind,)))
            machine.put(DV_CAMERA_MODE, state_bytes)
            machine.put(CAMERA_TARGET, target_bytes)
            machine.put(CAMERA_POS, eye_bytes)
            for base, (ch, x, z, y) in zip(DANCER_OBJS, dancers):
                machine.put(base + 4, bytes((ch,)))
                machine.put(base + 0x1524, struct.pack('<i', x))
                machine.put(base + 0x152C, struct.pack('<i', z))
                machine.put(base + 0x1538, struct.pack('<i', y))
        retail_m.put(retail_sp + 0x68, struct.pack('<I', dancer_addr))

        desc = (
            f'case={idx} side={side} mode={mode} char0={dancers[0][0]} '
            f'yaw={yaw} pitch={pitch} dist={dist}'
        )
        try:
            retail_m.call(
                RETAIL_FREE_CAMERA_PLACE,
                until=RETAIL_FREE_CAMERA_PLACE_STOP,
                regs={'UC_MIPS_REG_SP': retail_sp},
            )
            c_m.call(c_addr, regs={'UC_MIPS_REG_A0': dancer_addr})
        except Exception as exc:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((desc, [f'execution error: {exc}']))
            continue

        errs = compare_phase(name, retail_m, c_m, ranges=CAMERA_CHECK_RANGES)
        if errs:
            if len(failures) < MAX_GROUP_FAILURES:
                failures.append((desc, errs))
        else:
            passed += 1

    retail_m.calls.clear()
    c_m.calls.clear()
    full_errs = compare_phase(f'{name} (full RAM)', retail_m, c_m)
    if full_errs and len(failures) < MAX_GROUP_FAILURES:
        failures.append(('end-of-group full snapshot', full_errs))
    return name, passed, count, failures, bool(full_errs)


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
    blob, symbols = build_retail_blob(Path(args.source))
    c_init = symbols['DanceView_Init']
    c_start = symbols['DanceView_Start']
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

    rng = random.Random(CAMERA_SEED)
    groups = (
        run_clip_available_group(uc_mod, overlay, blob, symbols['DanceView_ClipAvailable'], rng),
        run_aim_camera_group(uc_mod, overlay, blob, symbols['DanceView_AimCamera'], rng),
        run_free_camera_pad_group(uc_mod, overlay, blob, symbols['DanceView_FreeCameraPad'], rng),
        run_free_camera_place_group(uc_mod, overlay, blob, symbols['DanceView_FreeCameraPlace'], rng),
    )
    for name, group_passed, group_total, failures, full_failed in groups:
        if group_passed == group_total and not full_failed:
            passed += 1
            print(f'PASS  {name} {group_passed}/{group_total}')
        else:
            failed += 1
            print(f'FAIL  {name} {group_passed}/{group_total}')
            for desc, errs in failures:
                print(f'      {desc}')
                for err in errs:
                    print(f'        {err}')

    total = len(cases) + len(groups)
    print(f'Summary: {passed}/{total} passed, {failed} failed')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
