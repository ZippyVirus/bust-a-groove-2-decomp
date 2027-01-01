"""Behaviour proof of the main executable's C (src/main_executable_retail/) against the retail bytes.

Each unit (tools/main_exe_units/*.py, a UNITS list) names a routine, the C that reconstructs it, a randomized state
and the callees to stub. The C is compiled on its own (psn00bsdk gcc, no runtime) and placed at BLOB, a free RAM
range; its externs resolve to the address written in the comment of their declaration
(`extern int g_X; /* 8006EE98 */`, `void F(...); /* 8003BD5C */`). It then runs in unicorn beside the USA executable
(extracted/USA/SLUS_011.59), both starting from the same RAM (executable, Game Flow overlay, the state).

Compared: every RAM byte outside the stack, BLOB and the stub return slots; v0 (masked to the routine's return
width); the callee-saved registers; the ordered calls to stubbed routines with their arguments (masked to each
argument's width). A stub returns the next value of a per-state scripted sequence (identical on both sides).

GTE. Unicorn has no COP2. A unit with `gte=dict(ref=[(lo, hi)], native=[(lo, hi)])` gets tools/gte_model.py hooked
on every COP2 instruction of those retail ranges (the reference) and of BLOB (the C); 'native' ranges are callees
that run as they are on both sides. The state's 'gte_c' / 'gte_d' register words and 'scratch' bytes start both, and
every GTE command with its register file, the final registers and the 1 KB scratchpad are compared
(compare_gte=False: memory and return value only).

Long waits. `patches=[(address, old word, new word)]` changes the retail side before it runs, so that a wait of
millions of tries fits a test; the unit compiles its C with the same short count (`cflags`).

`nested=[address]` names functions that are nested in the routine (GNU C). They take their parent's frame in v0, so they have no entry of
their own to call; they run, and are compared, as part of the parent. It is a record for the reader and the ledger test only.

This shows equal behaviour on the generated states. It says nothing about matching bytes (decomp/main_executable/
byte_match.csv records that).

    python tools/main_exe_diff.py [--units Sfx_Play,...] [--states N]
"""
import argparse
import gc
import importlib.util
import random
import struct
import subprocess
import re
import sys
import tempfile
from pathlib import Path

import numpy as np
from unicorn import Uc, UcError, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN, UC_HOOK_CODE
import unicorn.mips_const as R

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import gte_model  # noqa: E402
from bag2_decomp import project_file, toolchain  # noqa: E402
from bust2inv import bpe, table  # noqa: E402

ROOT = TOOLS_DIR.parent
SRC = ROOT / 'src/main_executable_retail'
UNIT_DIR = TOOLS_DIR / 'main_exe_units'
BLOB = 0x801A0000
BLOB_END = 0x801B0000
SLOTS = 0x80171000              # stub return words
# The stack lives below the character overlay windows (P1 801CC510.., P2 801D3B64..801DB1B8). A stack above them,
# with that whole range excluded from the comparison, would hide a routine's writes into an overlay window.
# 801B0000..801CC400 holds frames up to 0x1C000 bytes (TimTable_DecompressUpload takes 0x15058) and touches no code
# or data of the image.
SP = 0x801CC000
STACK = (0x801B0000, SP + 0x400)
RET = 0x80000300                # return sentinel (never executed)
GF_BASE = 0x8008F6C0
SCRATCHPAD = 0x1F800000
SAVED = [R.UC_MIPS_REG_S0, R.UC_MIPS_REG_S1, R.UC_MIPS_REG_S2, R.UC_MIPS_REG_S3, R.UC_MIPS_REG_S4,
         R.UC_MIPS_REG_S5, R.UC_MIPS_REG_S6, R.UC_MIPS_REG_S7, R.UC_MIPS_REG_S8]
ARGS = [R.UC_MIPS_REG_A0, R.UC_MIPS_REG_A1, R.UC_MIPS_REG_A2, R.UC_MIPS_REG_A3]
SCRATCH = [R.UC_MIPS_REG_V1, R.UC_MIPS_REG_T0, R.UC_MIPS_REG_T1, R.UC_MIPS_REG_T2, R.UC_MIPS_REG_T3,
           R.UC_MIPS_REG_T4, R.UC_MIPS_REG_T5, R.UC_MIPS_REG_T6, R.UC_MIPS_REG_T7, R.UC_MIPS_REG_T8,
           R.UC_MIPS_REG_T9, R.UC_MIPS_REG_AT]


# ---- compile ---------------------------------------------------------------------------------------------------
def addresses(src_text, ovl_base=None):
    """{name: address} from declarations with an address comment in the source; `/* ovl+0x11F0 */` is relative to
    the overlay copy's base (character overlays: one C for the P1 and P2 copies)."""
    out = {}
    for line in src_text.splitlines():
        mo = re.search(r'/\*[^*]*?\bovl\+0x([0-9A-Fa-f]+)', line)
        if mo and ovl_base is not None:
            names = [n for n in re.findall(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:\(|;|,|\[)', line.split('/*')[0])
                     if n not in ('extern', 'const', 'void', 'int', 'static', 'struct')]
            if names:
                out.setdefault(names[0], ovl_base + int(mo[1], 16))
            continue
        m = re.search(r'/\*[^*]*?\b(?:0x)?(80[0-9A-Fa-f]{6})\b', line)
        if not m or '(' not in line.split('/*')[0] and 'extern' not in line:
            continue
        names = re.findall(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:\(|;|,|\[)', line.split('/*')[0])
        for n in names:
            if n not in ('extern', 'const', 'void', 'int', 'u8', 'u16', 'u32', 's8', 's16', 's32', 'char', 'short',
                         'unsigned', 'signed', 'static', 'volatile', 'struct'):
                out.setdefault(n, int(m[1], 16))
                break
    return out


def source_text(src):
    """The source and the local headers it includes (their declarations carry addresses too)."""
    src = Path(src)
    text = src.read_text(encoding='utf-8')
    for name in re.findall(r'^#include "([^"]+)"', text, re.M):
        for folder in (src.parent, ROOT / 'include'):
            if (folder / name).exists():
                text += '\n' + source_text(folder / name)
                break
    return text


def compile_unit(src, work, cflags=(), ovl_base=None):
    """(blob bytes, {symbol: address}) for `src` linked at BLOB."""
    work.mkdir(parents=True, exist_ok=True)
    obj, elf, ld = work / 'u.o', work / 'u.elf', work / 'u.ld'
    tools = toolchain()
    subprocess.run([str(tools['gcc']), '-O2', '-fwrapv', '-G0', '-march=r3000', '-mabi=32', '-EL', '-msoft-float',
                    '-mno-abicalls', '-fno-pic', '-ffreestanding',
                    *([] if ovl_base is None else [f'-DOVL_BASE=0x{ovl_base:08X}u']), '-fno-builtin', '-nostdlib', '-std=gnu99', '-w',
                    '-fno-zero-initialized-in-bss', '-mno-check-zero-division', '-I', str(ROOT / 'include'), *cflags,
                    '-c', str(src), '-o', str(obj)], check=True)
    undef = [l.split()[-1] for l in subprocess.run([str(tools['nm']), '-u', str(obj)], capture_output=True, text=True,
                                                    check=True).stdout.splitlines() if l.strip()]
    table_ = addresses(source_text(src), ovl_base)
    missing = [u for u in undef if u not in table_]
    if missing:
        raise SystemExit(f'{src}: no address for {missing} (add an address comment to the declaration)')
    ld.write_text('OUTPUT_ARCH(mips)\n' + ''.join(f'{u} = 0x{table_[u]:08X};\n' for u in undef) +
                  f'SECTIONS {{ . = 0x{BLOB:08X}; .text : {{ *(.text*) }} .rodata : {{ *(.rodata*) }} '
                  '.data : { *(.data*) *(.sdata*) } .bss : { *(.bss*) *(.sbss*) *(COMMON) } '
                  '/DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes .mdebug*) } }\n')
    subprocess.run([str(tools['ld']), '-T', str(ld), '-o', str(elf), str(obj)], check=True)
    subprocess.run([str(tools['objcopy']), '-O', 'binary', str(elf), str(work / 'u.bin')], check=True)
    syms = {}
    for line in subprocess.run([str(tools['nm']), str(elf)], capture_output=True, text=True,
                               check=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            syms[p[2]] = int(p[0], 16) & 0xFFFFFFFF
    blob = (work / 'u.bin').read_bytes()
    assert BLOB + len(blob) <= BLOB_END, 'unit too large for BLOB'
    return blob, syms


# ---- machine ---------------------------------------------------------------------------------------------------
class Machine:
    """One side: RAM image, an entry, stubs {address: (name, widths[, model])}; widths = bit width of each argument.
    gte = dict(ranges=[(lo, hi)], compare_gte=bool) installs the GTE model and the scratchpad."""

    def __init__(self, image, entry, stubs, gte=None):
        self.entry, self.stubs, self.cfg = entry, stubs, gte
        self.uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(0, 0x200000)
        self.uc.mem_map(SCRATCHPAD, 0x1000)       # the 1 KB of fast RAM several routines work in
        ram = bytearray(image)
        self.slot = {}
        for i, a in enumerate(sorted(stubs)):
            s = SLOTS + 4 * i
            self.slot[a] = s
            struct.pack_into('<III', ram, a & 0x1FFFFF, 0x3C020000 | (s >> 16), 0x03E00008, 0x8C420000 | (s & 0xFFFF))
        self.image = bytes(ram)
        for a in stubs:
            self.uc.hook_add(UC_HOOK_CODE, self.on_stub, begin=a, end=a)
        self.uc.hook_add(UC_HOOK_CODE, self.on_ret, begin=RET, end=RET)
        if gte:
            self.gte = gte_model.GTE()
            delay = set()
            for lo, hi in gte['ranges']:
                sites = gte_model.cop2_sites(self.image, 0x80000000, lo, hi, delay)
                self.gte.attach(self.uc, lo, hi, sites=sites, delay_slots=delay)

    def on_ret(self, uc, a, size, _):
        self.done = True
        uc.emu_stop()

    def on_stub(self, uc, a, size, _):
        key = a | 0x80000000 if (a | 0x80000000) in self.stubs else a
        name, widths, *model = self.stubs[key]
        regs = [uc.reg_read(r) for r in ARGS]
        sp = uc.reg_read(R.UC_MIPS_REG_SP)
        args = []
        for i, w in enumerate(widths):
            v = regs[i] if i < 4 else int.from_bytes(uc.mem_read((sp + 4 * i) & 0x1FFFFFFF, 4), 'little')
            if isinstance(w, tuple):              # ('mem', n): the n bytes the pointer argument points at
                args.append(bytes(uc.mem_read(v & 0x1FFFFFFF, w[1])))
            elif w == 'str':                      # the NUL-terminated string it points at (up to 64 bytes)
                args.append(bytes(uc.mem_read(v & 0x1FFFFFFF, 64)).split(b'\0')[0])
            elif w == 32 and STACK[0] <= v < STACK[1]:
                args.append('stack')              # frame layouts differ between implementations
            else:
                args.append(v & ((1 << w) - 1))
        if model:                                 # a BIOS / library call with a modelled result (e.g. strlen)
            value = model[0](uc, regs)
        else:
            seq = self.rets.get(name) or [0]
            n = self.ret_i.get(name, 0)
            self.ret_i[name] = n + 1
            value = seq[n % len(seq)]
        uc.mem_write(self.slot[key] & 0x1FFFFFFF, struct.pack('<I', value & 0xFFFFFFFF))
        for r, v in zip(SCRATCH, self.clobber):    # a real callee leaves caller-saved registers undefined
            uc.reg_write(r, v)
        if not name.startswith('_'):              # '_name': a library call one compiler expands in place, not compared
            self.calls.append((name, *args))

    def run(self, state):
        uc = self.uc
        uc.mem_write(0, self.image)
        uc.mem_write(SCRATCHPAD, bytes(state.get('scratch', b'')).ljust(0x400, b'\0')[:0x400])
        for a, v, n in state['mem']:
            uc.mem_write(a & 0x1FFFFFFF, (v & ((1 << 8 * n) - 1)).to_bytes(n, 'little'))
        for a, data in state.get('bytes', ()):
            uc.mem_write(a & 0x1FFFFFFF, bytes(data))
        self.calls, self.rets, self.ret_i = [], state.get('rets', {}), {}
        self.clobber = state.get('clobber', [0x0BADF00D] * len(SCRATCH))
        for r in SCRATCH + [R.UC_MIPS_REG_V0]:
            uc.reg_write(r, 0x0BADF00D)
        for i, r in enumerate(SAVED):
            uc.reg_write(r, 0x5A5A0000 + i)
        for name, v in state.get('regs', {}).items():  # e.g. a caller-left register a retail routine reads
            uc.reg_write(getattr(R, f'UC_MIPS_REG_{name.upper()}'), v & 0xFFFFFFFF)
        args = state.get('args', [])
        for i, v in enumerate(args[:4]):
            uc.reg_write(ARGS[i], v & 0xFFFFFFFF)
        for i, v in enumerate(args[4:]):
            uc.mem_write((SP + 16 + 4 * i) & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))
        uc.reg_write(R.UC_MIPS_REG_SP, SP)
        uc.reg_write(R.UC_MIPS_REG_RA, RET)
        if self.cfg:
            g = self.gte
            g.__init__()
            g.trace = self.cfg.get('compare_gte', True)
            for r, w in state.get('gte_c', ()):
                g.ctc2(r, w)
            for r, w in state.get('gte_d', ()):
                g.mtc2(r, w)
        self.done = False
        try:
            uc.emu_start(self.entry, RET, count=2_000_000)
        except UcError as e:
            if not self.done:
                raise RuntimeError(f'{e} at pc {uc.reg_read(R.UC_MIPS_REG_PC):08X} '
                                   f'ra {uc.reg_read(R.UC_MIPS_REG_RA):08X}')
        if not self.done and uc.reg_read(R.UC_MIPS_REG_PC) != RET:
            raise RuntimeError(f'did not return: pc {uc.reg_read(R.UC_MIPS_REG_PC):08X}')
        if self.cfg:
            if g.trace:
                self.calls.append(('GTE', tuple(g.log), g.state()))
            self.calls.append(('scratchpad', bytes(uc.mem_read(SCRATCHPAD, 0x400))))
        if state.get('caller_args'):              # hand-written routines read these; they must be left intact
            self.calls.append(('caller_args', bytes(uc.mem_read((SP + 0x10) & 0x1FFFFFFF, state['caller_args']))))
        ram = np.frombuffer(bytes(uc.mem_read(0, 0x200000)), dtype=np.uint8)
        return dict(ram=ram, calls=self.calls, v0=uc.reg_read(R.UC_MIPS_REG_V0),
                    saved=tuple(uc.reg_read(r) for r in SAVED), sp=uc.reg_read(R.UC_MIPS_REG_SP))


def compare(a, b, unit, states, seed):
    """None when reference `a` and candidate `b` agree on every state, else what differed first."""
    mask = np.ones(0x200000, dtype=bool)
    for lo, hi in (STACK, (SLOTS, SLOTS + 0x400), (BLOB, BLOB_END)):
        mask[lo & 0x1FFFFF:hi & 0x1FFFFF] = False
    for addr in {*a.stubs, *b.stubs}:     # the stub code itself (its slot numbering differs between the sides)
        mask[addr & 0x1FFFFF:(addr & 0x1FFFFF) + 12] = False
    rng = random.Random(seed)
    rmask = (1 << unit.get('ret', 32)) - 1
    for i in range(states):
        st = unit['state'](rng)
        try:
            x = a.run(st)
        except RuntimeError as exc:
            return f'state {i}: reference: {exc}'
        try:
            y = b.run(st)
        except RuntimeError as exc:
            return f'state {i}: C: {exc}'
        if x['calls'] != y['calls']:
            k = next((k for k, (p, q) in enumerate(zip(x['calls'], y['calls'])) if p != q),
                     min(len(x['calls']), len(y['calls'])))
            return f'state {i}: calls differ at {k}\n reference {x["calls"][k:k + 3]}\n C         {y["calls"][k:k + 3]}'[:2000]
        if (x['v0'] & rmask) != (y['v0'] & rmask):
            return f'state {i}: v0 {x["v0"] & rmask:X} / {y["v0"] & rmask:X}'
        if x['saved'] != y['saved'] or x['sp'] != y['sp']:
            return f'state {i}: callee-saved registers or sp differ'
        diff = np.flatnonzero((x['ram'] != y['ram']) & mask)
        if len(diff):
            return f'state {i}: {len(diff)} bytes differ, first at ' + ', '.join(
                f'{0x80000000 | int(k):08X} ({x["ram"][k]:02X}/{y["ram"][k]:02X})' for k in diff[:6])
    return None


# ---- images and units --------------------------------------------------------------------------------------------
def executable():
    """The retail executable's loaded bytes (at 0x80010000)."""
    exe = project_file('extracted/USA/SLUS_011.59').read_bytes()
    return exe[0x800:0x800 + struct.unpack_from('<I', exe, 0x1C)[0]]


def base_image():
    """2 MB of RAM with the retail executable and the Game Flow overlay (BUST2.BIN entry 4) loaded."""
    archive = project_file('extracted/USA/BUST2.BIN').read_bytes()
    offset, size = table(archive)[4]
    overlay = archive[offset:offset + size]
    if overlay[:4] == b'BPE_':
        overlay = bpe.decompress(overlay)
    assert overlay[:4] == b'DBI_', 'BUST2.BIN entry 4 is not a code overlay'
    ram = bytearray(0x200000)
    exe = executable()
    ram[0x10000:0x10000 + len(exe)] = exe
    ram[GF_BASE & 0x1FFFFF:(GF_BASE & 0x1FFFFF) + len(overlay) - 12] = overlay[12:]
    return ram


def run_unit(unit, states, work, image=None):
    blob, syms = compile_unit(unit['source'], work / unit['name'], unit.get('cflags', ()), unit.get('ovl_base'))
    ram = bytearray(image or base_image())
    for address, old, new in unit.get('patches', ()):     # e.g. a wait of millions of tries made short for the test
        if struct.unpack_from('<I', ram, address & 0x1FFFFF)[0] != old:
            raise RuntimeError(f'patch at {address:08X}: the retail word is not {old:08X}')
        struct.pack_into('<I', ram, address & 0x1FFFFF, new)
    reference = bytes(ram)
    ram[BLOB & 0x1FFFFF:(BLOB & 0x1FFFFF) + len(blob)] = blob
    candidate = bytearray(ram)
    stubs = unit.get('stubs', {})                         # name: (retail address, widths[, model])
    sa = {v[0]: (n, *v[1:]) for n, v in stubs.items()}
    sb = {syms.get(n, v[0]): (n, *v[1:]) for n, v in stubs.items()}
    if unit['entry'] in sa:                               # both sides would run the stub: a test that tests nothing
        raise RuntimeError(f'{unit["name"]} is a stub in its own unit')
    ga = gb = None
    if 'gte' in unit:
        cfg = unit['gte']
        native = list(cfg.get('native', []))
        compare_gte = cfg.get('compare_gte', True)
        ga = dict(ranges=list(cfg['ref']) + native, compare_gte=compare_gte)
        gb = dict(ranges=[(BLOB, BLOB_END)] + native, compare_gte=compare_gte)
    a = Machine(reference, unit['entry'], sa, ga)
    for addr, n in unit.get('gte', {}).get('same_bytes', ()):   # a reference stub the C does not call (it has its own)
        candidate[addr & 0x1FFFFF:(addr & 0x1FFFFF) + n] = a.image[addr & 0x1FFFFF:(addr & 0x1FFFFF) + n]
    b = Machine(bytes(candidate), syms[unit.get('symbol', unit['name'])], sb, gb)
    return compare(a, b, unit, states, 20261126 ^ unit['entry'])


def load_units():
    """Units of every tools/main_exe_units/*.py not starting with '_' (those are shared helpers)."""
    sys.path.insert(0, str(UNIT_DIR))
    out = []
    for f in sorted(UNIT_DIR.glob('[!_]*.py')):
        spec = importlib.util.spec_from_file_location(f'main_exe_units_{f.stem}', f)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        out += mod.UNITS
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--states', type=int, default=300)
    ap.add_argument('--units', default='', help='comma-separated unit names (default: all)')
    a = ap.parse_args()
    if a.states <= 0:
        ap.error('--states must be positive')
    units = load_units()
    only = set(filter(None, a.units.split(',')))
    unknown = only - {u['name'] for u in units}
    if unknown:
        ap.error(f'unknown units: {", ".join(sorted(unknown))}')
    units = [u for u in units if not only or u['name'] in only]
    if not units:
        ap.error('no units found')
    image, failed = base_image(), 0
    with tempfile.TemporaryDirectory(prefix='main_exe_diff_') as work:
        for u in units:
            try:
                problem = run_unit(u, a.states, Path(work), image)
            except (RuntimeError, SystemExit, subprocess.CalledProcessError) as ex:
                problem = f'error: {ex}'
            failed += problem is not None
            gc.collect()    # a Machine is a reference cycle (its hooks) and each one holds unicorn's code cache
            print(f'{u["name"]:28} {u["entry"]:08X} {"pass" if problem is None else "FAIL " + problem[:300]}',
                  flush=True)
    print(f'{len(units) - failed} of {len(units)} units passed, {a.states} states each')
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
