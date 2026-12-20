"""Differential test of the source-built retail Game Flow against the untouched USA bytes (NEW CE, 2026-11-25).

    python tools/game_flow_diff.py [NAME ...] [--cases 4] [--fuzz 8] [--record]

Two Unicorn machines start from the same captured state (tools/game_flow_capture.py: registers, 2 MB RAM and
scratchpad at a routine's entry in a cold-booted retail run):
  A  the retail USA executable + the retail Game Flow body (the reference),
  B  the same executable + the body built from src/game_flow_retail (python tools/bag2_decomp.py build
     game_flow_retail), the routine entered at its built address.
Each runs the routine to its return. Compared: v0/v1, every RAM byte outside the overlay's code and the stack
frames (8008F6C0..8009E920 holds code and jump tables whose layout may differ; pointers into it are translated by
symbol), the scratchpad, I/O writes, and the ordered calls into the resident executable with a0..a3 and four stack
arguments. Executable routines are not run: each call is recorded and returns a value from a seeded sequence
(identical for A and B), except the pure helpers in NATIVE, which run. A call into another overlay window or a
jalr target outside both is recorded and stubbed the same way. --fuzz adds variants of each capture with
randomized bytes in the overlay's data/BSS and the match globals the routine reads (same mutation for A and B).
--record writes the results to decomp/game_flow/retail_evidence.json (verification 'differential' when every
case agrees). tools/game_flow_directed.py reuses this machinery (prepare, run_case, add_cover) for forced states,
stack/register arguments and retail block coverage.
"""
import argparse
import os
import json
import random
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

from unicorn import Uc, UcError, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN, UC_HOOK_BLOCK, \
    UC_HOOK_MEM_WRITE, UC_HOOK_MEM_UNMAPPED, UC_HOOK_INSN_INVALID, UC_HOOK_INTR
import unicorn.mips_const as R

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import bag2_decomp as D  # noqa: E402

BASE, CODE_END, BODY = 0x8008F6C0, 0x8009E920, 0xF73B
EXE_LO, EXE_HI = 0x80010000, 0x8005E2E0         # retail exe text+data (BSS starts 8005E2E0)
RET = 0x8001000C                                  # sentinel return address (inside the exe header area, never run)
STACK_GUARD = 0x1000                              # bytes below the entry sp excluded from the RAM compare
REGS = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 's0', 's1',
        's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
UREG = [getattr(R, f'UC_MIPS_REG_{i}') for i in range(32)]
STACK_WORDS = 12                                  # outgoing stack words kept per call (only 4 are compared here)
# read-only input; another worktree may share it through GAME_FLOW_CAPTURES
CAPTURES = (Path(os.environ['GAME_FLOW_CAPTURES']) if os.environ.get('GAME_FLOW_CAPTURES')
            else ROOT / 'BAG2_build/decomp/game_flow_retail/captures')
EVIDENCE = ROOT / 'decomp/game_flow/retail_evidence.json'
# Executable routines run natively in both machines (pure: no hardware, deterministic from RAM).
NATIVE = {}                                       # rand() is a BIOS A0 call: stubbed like the rest


def project(rel):
    for f in (ROOT, *ROOT.parents, Path('C:/Bust a Groove 2 CE')):
        if (f / rel).exists():
            return f / rel
    raise SystemExit(f'{rel} not found')


def elf_symbols(elf):
    out = subprocess.run([str(D.toolchain()['objdump']), '-t', str(elf)], capture_output=True, text=True,
                         check=True).stdout
    syms = {}
    for line in out.splitlines():
        p = [x for x in line.split() if x != '.hidden']
        if len(p) >= 6 and re.match(r'^[0-9a-f]{8}$', p[0]) and re.match(r'^[0-9a-f]{8}$', p[-2]):
            syms[p[-1]] = (int(p[0], 16), int(p[-2], 16), 'F' in p[2:-3])
    return syms


class Image:
    """One side: executable + a Game Flow body and its symbol table (name -> (addr, size, is_func))."""
    def __init__(self, exe, body, syms):
        self.exe, self.body, self.syms = exe, body, syms
        self.code = sorted((a, a + s, n) for n, (a, s, f) in syms.items() if BASE <= a < CODE_END and s)

    def name_of(self, addr):
        for lo, hi, n in self.code:
            if lo <= addr < hi:
                return n, addr - lo
        return None


def load_retail():
    exe = project('extracted/USA/SLUS_011.59').read_bytes()
    out = D.work('game_flow_retail')
    retail = (out / 'baserom.bin').read_bytes()[:BODY]
    # Both sides load the retail image size: the built file carries one more (padding) byte, 8009EDFB, which
    # would otherwise overwrite a fuzzed RAM byte past the loaded image in B only.
    built = (out / 'game_flow.bin').read_bytes()[:BODY]
    elf = D.work('game_flow_retail') / 'game_flow_retail.elf'
    bsyms = elf_symbols(elf)
    # Retail symbol table: the split's names at their retail addresses (symbol_addrs) plus function sizes from
    # the retail ledger.
    return Image(exe, retail, retail_symbols()), Image(exe, built, bsyms)


def retail_symbols():
    """name -> (retail address, size, is_func) from the retail split itself: every routine's .s file (first and
    last instruction address) and the data labels of symbol_addrs.txt. Never from a built layout."""
    out = {}
    folder = D.work('game_flow_retail')
    for path in (folder / 'asm/nonmatchings').glob('*/*.s'):
        text = path.read_text(encoding='utf-8')
        body = text.split('glabel', 1)[-1] if 'glabel' in text else text
        addrs = [int(a, 16) for a in re.findall(r'/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/', body)]
        if addrs:
            out[path.stem] = (addrs[0], addrs[-1] + 4 - addrs[0], True)
    for line in (folder / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r'^(\w+) = 0x([0-9A-Fa-f]+);(.*)$', line)
        if m and m.group(1) not in out and 'dont_allocate' not in m.group(3):
            size = re.search(r'size:0x([0-9A-Fa-f]+)', m.group(3))
            out[m.group(1)] = (int(m.group(2), 16), int(size.group(1), 16) if size else 0, 'type:func' in m.group(3))
    for path in folder.glob('../../../src/game_flow_retail/*.c'):
        pass
    return out


class Machine:
    def __init__(self, img, ram, spad, regs, seed):
        self.img = img
        mu = self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 + UC_MODE_LITTLE_ENDIAN)
        mu.mem_map(0, 0x200000)                                   # kseg0/kuseg RAM (physical 0)
        mu.mem_map(0x1F800000 & 0x1FFFFFFF, 0x2000)               # scratchpad + I/O page
        ram = bytearray(ram)
        ram[BASE & 0x1FFFFF:(BASE & 0x1FFFFF) + len(img.body)] = img.body
        exe = img.exe
        load, size = struct.unpack_from('<I', exe, 0x18)[0], struct.unpack_from('<I', exe, 0x1C)[0]
        # A capture already holds the running retail executable: its code is byte-identical to the file, and its
        # data/BSS (save block, prim pointer, sprite table, g_FlowPhase, g_GameType, ...) is the captured state.
        # Reloading the file would reset that state (and its fuzz) to the file's initial values, so the file is
        # loaded only into a RAM image that does not hold the executable yet.
        lo = load & 0x1FFFFF
        if not any(ram[lo:lo + 0x1000]):
            ram[lo:lo + size] = exe[0x800:0x800 + size]
        mu.mem_write(0, bytes(ram))
        mu.mem_write(0x1F800000 & 0x1FFFFFFF, spad)
        for i, n in enumerate(REGS):
            if i:
                mu.reg_write(UREG[i], int(regs[n], 16) & 0xFFFFFFFF)
        mu.reg_write(R.UC_MIPS_REG_HI, int(regs.get('hi', '0'), 16))
        mu.reg_write(R.UC_MIPS_REG_LO, int(regs.get('lo', '0'), 16))
        mu.reg_write(R.UC_MIPS_REG_RA, RET)
        self.sp0 = int(regs['sp'], 16)
        self.calls, self.io, self.rng, self.prev = [], [], random.Random(seed), None
        self.callers = []                       # routine containing each call site (for indirect-call arity)
        self.argmem = []          # per call: argument registers that point into the routine's own frame -> 8 bytes
        self.local_args = []
        self.stack_words = []     # per call: the first STACK_WORDS outgoing stack words (game_flow_directed.py)
        self.fault = None
        # Only blocks outside the overlay's code need Python: every one of them is a call out (NATIVE is empty,
        # so the executable never runs). Overlay code runs at full Unicorn speed.
        mu.hook_add(UC_HOOK_BLOCK, self.on_block, begin=0x80000000, end=BASE - 1)
        mu.hook_add(UC_HOOK_BLOCK, self.on_block, begin=CODE_END, end=0x807FFFFF)
        mu.hook_add(UC_HOOK_BLOCK, self.on_block, begin=0x00000000, end=0x7FFFFFFF)
        mu.hook_add(UC_HOOK_MEM_WRITE, self.on_io, begin=0x1F801000, end=0x1F802FFF)

    def on_io(self, mu, access, addr, size, value, data):
        self.io.append((addr, size, value & 0xFFFFFFFF))

    def on_block(self, mu, addr, size, data):
        if addr == RET:
            mu.emu_stop()
            return
        outside = not (BASE <= addr < CODE_END)
        if outside and addr not in NATIVE:
            # a call from overlay code into the executable or another overlay window: record and stub it
            r = [mu.reg_read(UREG[i]) for i in (4, 5, 6, 7)]
            sp = mu.reg_read(R.UC_MIPS_REG_SP)
            stack = struct.unpack('<4I', mu.mem_read((sp + 0x10) & 0x1FFFFF, 16))
            self.calls.append((addr, *r, *stack))
            site = self.img.name_of((mu.reg_read(R.UC_MIPS_REG_RA) - 8) & 0xFFFFFFFF)
            self.callers.append(site[0] if site else None)
            self.argmem.append({j: bytes(mu.mem_read(v & 0x1FFFFF, 8)) for j, v in enumerate(r) if sp <= v < self.sp0})
            # arguments pointing into the routine's own stack frames (a local RECT or string buffer): their address
            # depends on the frame layout, and their contents often come from stubbed calls (sprintf), so only
            # "both point into their stack frames" is compared (the stack is outside the RAM compare as well)
            self.local_args.append({k for k, v in enumerate((*r, *stack)) if self.sp0 - STACK_GUARD <= v < self.sp0})
            self.stack_words.append(struct.unpack(f'<{STACK_WORDS}I', mu.mem_read((sp + 0x10) & 0x1FFFFF,
                                                                                  4 * STACK_WORDS)))
            ret = self.rng.getrandbits(16)
            mu.reg_write(R.UC_MIPS_REG_V0, ret)
            mu.reg_write(R.UC_MIPS_REG_V1, 0)
            mu.reg_write(R.UC_MIPS_REG_PC, mu.reg_read(R.UC_MIPS_REG_RA))
            return
        self.prev = addr

    def run(self, entry, limit=20_000_000):
        try:
            self.mu.emu_start(entry, RET, timeout=10_000_000)      # 10 s; `count` would hook every instruction
        except UcError as e:
            self.fault = f'{e} at {self.mu.reg_read(R.UC_MIPS_REG_PC):08X}'
        done = self.mu.reg_read(R.UC_MIPS_REG_PC) == RET
        if not done and self.fault is None:
            # stopped by the 10 s limit (a fuzzed loop bound such as a huge frame step): the two sides stop at
            # different points, so this counts as a fault, not as a result
            self.fault = 'timeout'
        return done


CALLEE_ARGS = {}
# Executable routines whose arguments were read from their own retail bytes (NEW 2026-11-26): they override the
# call-site scan where every retail caller spills a register into the outgoing-argument area before the jal.
# SetPolyGT4 (8004AEAC) only stores into a0+3/a0+7; both retail callers (PolyGT4_DrawGradientRect and its
# mirror) save their clut argument to 0x10($sp) in the jal delay slot, which is not an argument.
KNOWN_ARGS = {0x8004AEAC: (1, ())}


INDIRECT_ARGS = {}


def indirect_args(img):
    """routine name -> (argument registers, ()) for routines with jalr sites: the a0..a3 every retail jalr site of
    that routine sets in its block (the targets are handler tables, e.g. the 3-argument jitter handlers)."""
    body, out = img.body, {}
    words = [int.from_bytes(body[i:i + 4], 'little') for i in range(0, len(body) & ~3, 4)]
    for k, w in enumerate(words):
        if not (w >> 26 == 0 and w & 0x3F == 9):
            continue
        name = img.name_of(BASE + 4 * k)
        if not name:
            continue
        regs = set()
        for j in [k + 1] + list(range(k - 1, max(-1, k - 24), -1)):
            x = words[j] if j < len(words) else 0
            op, rt, rd = x >> 26, x >> 16 & 31, x >> 11 & 31
            if j < k and (op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and (x & 63) in (8, 9))):
                break
            dest = rd if op == 0 else rt if (op < 0x28 and op not in (1, 2, 3, 4, 5, 6, 7)) else None
            if dest is not None and 4 <= dest <= 7 and x:
                regs.add(dest - 4)
        out.setdefault(name[0], []).append(regs)
    result = {}
    for n, sites in out.items():
        common, count = set.intersection(*sites), 0
        while count in common:
            count += 1
        result[n] = (count, ())
    return result


def callee_args(body):
    """target -> (argument registers, stack argument slots) for every jal target in the retail body: the a0..a3
    and sp+0x10..0x1C stores a caller makes in the same block before the jal (and in its delay slot), merged over
    all call sites. Registers above the highest one set are leftovers in the callee, not arguments."""
    out = {}
    words = [int.from_bytes(body[i:i + 4], 'little') for i in range(0, len(body) & ~3, 4)]
    for k, w in enumerate(words):
        if w >> 26 != 3:
            continue
        target = ((BASE + 4 * k) & 0xF0000000) | (w & 0x3FFFFFF) << 2
        regs, slots = set(), set()
        scan = [k + 1] + list(range(k - 1, max(-1, k - 24), -1))
        for j in scan:
            x = words[j] if j < len(words) else 0
            op, rs, rt, rd = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31
            if j < k and (op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and (x & 63) in (8, 9))):
                break                                       # previous block ends
            dest = rd if op == 0 else rt if (op < 0x28 and op not in (1, 2, 3, 4, 5, 6, 7)) else None
            if dest is not None and 4 <= dest <= 7 and x:
                regs.add(dest - 4)
            if op == 0x2B and rs == 29 and 0x10 <= (x & 0xFFFF) <= 0x1C and not (16 <= rt <= 23 or rt in (30, 31)):
                slots.add(((x & 0xFFFF) - 0x10) // 4)
        out.setdefault(target, []).append((regs, slots))
    # an argument is what every call site sets (a value set at only some sites is a leftover in the others)
    result = {}
    for t, sites in out.items():
        regs = set.intersection(*(r for r, _s in sites))
        slots = set.intersection(*(s for _r, s in sites))
        n = 0
        while n in regs:
            n += 1
        result[t] = (n, tuple(sorted(slots)))
    return result


def compare(a, b, fault_ok=False, returns=True):
    problems = []
    if a.fault or b.fault:
        if (a.fault is None) != (b.fault is None):
            problems.append(f'fault A={a.fault} B={b.fault}')
        return problems + ([] if fault_ok else [f'both fault: {a.fault} / {b.fault}'] if a.fault and b.fault else [])
    for reg in ((R.UC_MIPS_REG_V0,) if returns else ()):          # no 64-bit returns in Game Flow: v1 is scratch
        va, vb = a.mu.reg_read(reg), b.mu.reg_read(reg)
        if va != vb and not same_pointer(a, b, va, vb):
            problems.append(f'return {va:08X} vs {vb:08X}')
    if len(a.calls) != len(b.calls) or any(x != y for x, y in zip(a.calls, b.calls)):
        for i, (x, y) in enumerate(zip(a.calls, b.calls)):
            nreg, slots = CALLEE_ARGS.get(x[0]) or INDIRECT_ARGS.get(a.callers[i] if i < len(a.callers) else None,
                                                                     (4, ()))
            used = [0] + [1 + r for r in range(nreg)] + [5 + s for s in slots]     # target, a0.., stack words
            # a pointer to a local of the routine's own frame (a RECT, a string buffer) may sit at another stack offset
            # in the built code: equal when the 8 bytes it points to are equal, or (contents filled by stubbed calls
            # such as sprintf) when both point into their own frames -- a known limitation of this comparison
            frame = lambda k: k <= 4 and a.argmem[i].get(k - 1) is not None and a.argmem[i].get(k - 1) == b.argmem[i].get(k - 1)
            la, lb = a.local_args[i], b.local_args[i]
            if x[0] != y[0] or not all(x[k] == y[k] or same_pointer(a, b, x[k], y[k]) or frame(k) or
                                       (k - 1 in la and k - 1 in lb) for k in used):
                problems.append(f'call {i}: {x[0]:08X}({", ".join(f"{v:X}" for v in x[1:])}) vs '
                                f'{y[0]:08X}({", ".join(f"{v:X}" for v in y[1:])})')
                break
        if len(a.calls) != len(b.calls):
            problems.append(f'{len(a.calls)} vs {len(b.calls)} calls')
    ra, rb = a.mu.mem_read(0, 0x200000), b.mu.mem_read(0, 0x200000)
    lo_stack = min(a.sp0, b.sp0) - STACK_GUARD
    skip = [(BASE & 0x1FFFFF, CODE_END & 0x1FFFFF), (lo_stack & 0x1FFFFF, (a.sp0 & 0x1FFFFF))]
    diffs = []
    blocks = [b for b in range(0, 0x200000, 0x1000) if ra[b:b + 0x1000] != rb[b:b + 0x1000]]
    for off in (o for b in blocks for o in range(b, b + 0x1000, 4)):
        if ra[off:off + 4] != rb[off:off + 4] and not any(s <= off < e for s, e in skip):
            wa, wb = struct.unpack_from('<I', ra, off)[0], struct.unpack_from('<I', rb, off)[0]
            if not same_pointer(a, b, wa, wb):
                diffs.append(f'{0x80000000 | off:08X}: {wa:08X} vs {wb:08X}')
    if diffs:
        problems.append(f'{len(diffs)} RAM words differ: ' + '; '.join(diffs[:6]))
    if a.mu.mem_read(0x1F800000, 0x400) != b.mu.mem_read(0x1F800000, 0x400):
        problems.append('scratchpad differs')
    if a.io != b.io:
        problems.append(f'I/O writes differ ({len(a.io)} vs {len(b.io)})')
    return problems


def same_pointer(a, b, va, vb):
    """Two words that point at the same routine/label in their own image (code and jump tables may move)."""
    if not (BASE <= va < CODE_END and BASE <= vb < CODE_END):
        return False
    na, nb = a.img.name_of(va), b.img.name_of(vb)
    return na is not None and na == nb


SYNTH = 0x801F8000                      # synthetic argument block (high RAM below the stack, unused by Game Flow code)
DONORS = ('Match_UpdateFrame', 'GameFlow_Update', 'Hud_DrawMatchOverlay')


def c_routines():
    text = '\n'.join(p.read_text(encoding='utf-8') for p in (ROOT / 'src/game_flow_retail').glob('*.c'))
    asm = set(re.findall(r'^INCLUDE_ASM\([^,]+,\s*"[^"]+",\s*(\w+)\)', text, re.M))
    # file-local (static) helpers a large routine is split into are tested through that routine
    helpers = set(re.findall(r'^static\s[^;{(]*?\b(\w+)\s*\([^;{}]*\)\s*\{', text, re.M))
    return set(D.source_order(text)) - asm - helpers


def void_callers(A):
    """Retail call sites of routines declared void whose caller reads v0 before writing it (would make the
    void declaration wrong). Scans the retail body after each jal and its delay slot, up to a branch."""
    bad = []
    body = A.body
    entries = {A.syms[n][0]: n for n in VOID if n in A.syms}
    for off in range(0, len(body) - 3, 4):
        w = int.from_bytes(body[off:off + 4], 'little')
        if w >> 26 != 3:
            continue
        target = ((BASE + off) & 0xF0000000) | (w & 0x3FFFFFF) << 2
        if target not in entries:
            continue
        for k in range(off + 8, min(len(body) - 3, off + 8 + 4 * 12), 4):
            x = int.from_bytes(body[k:k + 4], 'little')
            op, rs, rt, rd, fn = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, x & 63
            reads = {rs, rt} if op == 0 or op in (4, 5) or op >= 0x28 else {rs}
            if 2 in reads and x:
                bad.append(f'{BASE + off:08X} -> {entries[target]}: v0 read at {BASE + k:08X}')
                break
            writes = rd if op == 0 else rt if op not in (1, 2, 3, 4, 5, 6, 7) and op < 0x28 else None
            if writes == 2 or op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and fn in (8, 9)):
                break
    return bad


def void_routines():
    """Routines the source declares `void`: their v0/v1 at return are scratch, not compared. The static check
    void_callers_ok() makes sure no retail caller reads v0 after calling one of them."""
    text = '\n'.join(p.read_text(encoding='utf-8') for p in (ROOT / 'src/game_flow_retail').glob('*.c'))
    return set(re.findall(r'^(?:static\s+)?void\s+(\w+)\s*\(', text, re.M))


VOID = void_routines()


def entry_kind(pc, ra, word):
    """How a captured routine was entered, from its pc, ra and a word reader (address -> u32).

    'call': the instruction pair before ra is `jal pc`; 'jalr': an indirect call (state table, handler table);
    'tail': ra follows a `jal T` and T jumps (`j pc`) to the routine before its own `jr ra`; 'fall-through': none of
    these. DuckStation stops on an execute breakpoint at the address after a routine's `jr ra` delay slot when the
    next routine starts there, before control returns to the caller: such a 'capture' has the previous routine's
    registers (2026-11-26 audit: 87 of 749 retail captures), so its argument registers are not the routine's."""
    if not 0x80000008 <= ra < 0x80200000:
        return 'fall-through'
    w = word(ra - 8)
    if w >> 26 == 0 and (w & 63) == 9:
        return 'jalr'
    if w >> 26 != 3:
        return 'fall-through'
    target = 0x80000000 | ((w & 0x3FFFFFF) << 2)
    if target == pc:
        return 'call'
    for i in range(0x800):                                  # the called routine, up to its first `jr ra` + slot
        x = word(target + 4 * i)
        if x >> 26 == 2 and 0x80000000 | ((x & 0x3FFFFFF) << 2) == pc:
            return 'tail'
        if x == 0x03E00008:
            break
    return 'fall-through'


def captures(name, entries=('call', 'jalr', 'tail')):
    """Captured retail states of a routine, in capture order. Only genuine entries by default (entry_kind);
    GAME_FLOW_ALL_CAPTURES=1 keeps the fall-through stops as well."""
    folder = CAPTURES / name
    keep_all = os.environ.get('GAME_FLOW_ALL_CAPTURES') == '1'
    for meta in sorted(folder.glob('*.json'), key=lambda p: int(p.stem)):
        n = meta.stem
        ram = zlib.decompress((folder / f'{n}.ram.z').read_bytes())
        spad = (folder / f'{n}.spad').read_bytes()
        data = json.loads(meta.read_text(encoding='utf-8'))
        if not keep_all:
            regs = data['regs'].get('gpr', data['regs'])
            kind = entry_kind(int(data['pc'], 16), int(regs['ra'], 16),
                              lambda a: struct.unpack_from('<I', ram, a & 0x1FFFFF)[0])
            if kind not in entries:
                continue
        yield data, ram, spad


LOAD_WIDTH = {'lb': 1, 'lbu': 1, 'sb': 1, 'lh': 2, 'lhu': 2, 'sh': 2, 'lw': 4, 'sw': 4}


def symbol_addresses():
    out = {}
    for line in (D.work('game_flow_retail') / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r'^(\w+) = 0x([0-9A-Fa-f]+);', line)
        if m:
            out[m.group(1)] = int(m.group(2), 16)
    for name in ('undefined_syms_auto.txt',):
        for line in (D.work('game_flow_retail') / name).read_text(encoding='utf-8').splitlines():
            m = re.match(r'^(\w+) = 0x([0-9A-Fa-f]+);', line)
            if m:
                out.setdefault(m.group(1), int(m.group(2), 16))
    return out


SYMBOLS = None


def callees(name):
    """Game Flow routines the routine calls directly (jal by name in its retail assembly)."""
    path = D.work('game_flow_retail') / 'asm/nonmatchings/game_flow' / f'{name}.s'
    if not path.exists():
        return set()
    own = {p.stem for p in path.parent.glob('*.s')}
    return {c for c in re.findall(r'\bjal\s+(\w+)', path.read_text(encoding='utf-8')) if c in own}


def globals_read_deep(name, depth=2):
    """globals_read of the routine and of its Game Flow callees (depth levels): their reads steer its paths."""
    seen, todo, found = {name}, [name], set()
    for _ in range(depth + 1):
        nxt = []
        for n in todo:
            found |= set(globals_read(n))
            for c in callees(n) - seen:
                seen.add(c); nxt.append(c)
        todo = nxt
    return sorted(found)


def globals_read(name):
    """(address, width) of every global the routine's retail instructions load or store by %lo(symbol)."""
    global SYMBOLS
    SYMBOLS = SYMBOLS or symbol_addresses()
    path = D.work('game_flow_retail') / 'asm/nonmatchings/game_flow' / f'{name}.s'
    found = set()
    if path.exists():
        for op, sym, off in re.findall(r'\b(lbu?|lhu?|lw|sb|sh|sw)\s+\$\w+, %lo\((\w+)\)(?:\+0x([0-9A-F]+))?',
                                       path.read_text(encoding='utf-8')):
            if sym in SYMBOLS:
                found.add((SYMBOLS[sym] + int(off or '0', 16), LOAD_WIDTH[op]))
        # arrays and records reached through a base register (addiu rX, rX, %lo(sym)): fuzz their first 32 bytes
        for sym in re.findall(r'\baddiu\s+\$\w+, \$\w+, %lo\((\w+)\)', path.read_text(encoding='utf-8')):
            if sym in SYMBOLS:
                found.add((SYMBOLS[sym], -32))
    return sorted(found)


INTERESTING = [0, 1, 2, 3, 4, -1, -2, 0x7F, 0x80, 0xFF, 0x100, 0x7FFF, -0x8000]


def fuzz(ram, rng, count, targets=()):
    """Randomize the globals the routine reads (targets: boundary and random values at their widths), plus a few
    bytes of the overlay's data/BSS and the shared match globals. Same mutation for A and B."""
    ram = bytearray(ram)
    for address, width in targets:
        if width < 0:                                   # a block: a few random bytes inside it
            for _ in range(3):
                off = (address & 0x1FFFFF) + rng.randrange(-width)
                if (address & 0xFF000000) == 0x80000000 and off < len(ram):
                    ram[off] = rng.choice((0, 0xFF, rng.getrandbits(8)))
            continue
        if rng.random() < 0.6:
            value = rng.choice(INTERESTING) if rng.random() < 0.5 else rng.getrandbits(8 * width)
            off = address & 0x1FFFFF
            if off + width <= len(ram) and (address & 0xFF000000) == 0x80000000:
                ram[off:off + width] = (value & ((1 << 8 * width) - 1)).to_bytes(width, 'little')
    for _ in range(count):
        lo, hi = rng.choice([(0x9E920, 0x9F3BC), (0x5E2E0, 0x60800), (0x1CC4D0, 0x1CC50C)])
        off = rng.randrange(lo, hi)
        ram[off] = rng.getrandbits(8)
    return bytes(ram)


def add_cover(machine, name, cover):
    """Record into the set `cover` the address of every retail instruction of routine `name` the machine runs."""
    lo, size = machine.img.syms[name][:2]

    def hit(mu, addr, n, data):
        cover.update(range(addr, addr + n, 4))
    machine.mu.hook_add(UC_HOOK_BLOCK, hit, begin=lo, end=lo + size - 1)


def run_case(name, A, B, image, spad, regs, seed, setup=None, fault_ok=True, cover=None):
    """Run one prepared case (RAM image, scratchpad, registers) in both images and compare it (NEW 2026-11-26,
    for tools/game_flow_directed.py). setup(machine) runs on each machine before it starts (extra hooks, stubs);
    cover collects the retail instructions run (machine A). Returns (problems, machine A, machine B, timed_out):
    when both machines are still running at the time limit only the calls both made are compared."""
    ma, mb = Machine(A, image, spad, regs, seed), Machine(B, image, spad, regs, seed)
    if setup:
        setup(ma)
        setup(mb)
    if cover is not None:
        add_cover(ma, name, cover)
    ok_a, ok_b = ma.run(A.syms[name][0]), mb.run(B.syms[name][0])
    if not ok_a and not ok_b and not ma.fault and not mb.fault:
        n = min(len(ma.calls), len(mb.calls))
        ma.calls, mb.calls = ma.calls[:n], mb.calls[:n]
        problems = [p for p in compare(ma, mb, returns=False) if p.startswith('call')]
        return problems + ([] if n else ['timed out before any call']), ma, mb, True
    return compare(ma, mb, fault_ok=fault_ok, returns=name not in VOID), ma, mb, False


def prepare(A):
    """Argument arity tables the comparison needs (call once after load_retail)."""
    CALLEE_ARGS.update(callee_args(A.body))
    INDIRECT_ARGS.update(indirect_args(A))
    # the jitter handler table 8009EA9C holds (glyph, type, index) routines: HudPopup_JitterGlyph, HudPopup_JitterNone
    INDIRECT_ARGS['HudPopup_DrawGlyph'] = (3, ())
    CALLEE_ARGS.update(KNOWN_ARGS)


def test(name, A, B, cases, nfuzz, seed=1, cover=None):
    if name not in A.syms or name not in B.syms:
        return dict(name=name, result='no symbol')
    results, ran = [], 0
    targets = globals_read_deep(name)
    states, synthetic = list(captures(name))[:cases], False
    if not states:
        # No capture yet: a real Game Flow state (another routine's capture) with randomized arguments, a0..a3
        # being small integers or a pointer to SYNTH (0x400 random bytes, same for A and B).
        donor = next((d for d in DONORS if (CAPTURES / d).is_dir()), None)
        states, synthetic = (list(captures(donor))[:max(1, cases // 2)] if donor else []), True
    for meta, ram, spad in states:
        base_regs = dict(meta['regs']['gpr'] if 'gpr' in meta['regs'] else meta['regs'])
        rng = random.Random(seed)
        for v in range(nfuzz + 1):
            regs = dict(base_regs)
            image = ram if v == 0 else fuzz(ram, rng, 24, targets)
            if v and not synthetic:
                # integer arguments get boundary/random values too (pointers into RAM are kept)
                for r in ('a0', 'a1', 'a2', 'a3'):
                    cur = int(regs[r], 16)
                    if not (0x80000000 <= cur < 0x80200000) and rng.random() < 0.5:
                        regs[r] = f'{(rng.choice(INTERESTING) if rng.random() < 0.5 else rng.getrandbits(9)) & 0xFFFFFFFF:08X}'
            if synthetic:
                block = bytes(rng.getrandbits(8) for _ in range(0x400))
                image = image[:SYNTH & 0x1FFFFF] + block + image[(SYNTH & 0x1FFFFF) + 0x400:]
                for r in ('a0', 'a1', 'a2', 'a3'):
                    regs[r] = f'{rng.choice([SYNTH, SYNTH + 0x100, rng.choice(INTERESTING) & 0xFFFFFFFF, rng.getrandbits(16)]):08X}'
            # both still running at the time limit (a fuzzed loop count such as g_FrameStep ~ 2^31): the machines
            # stopped at different points, so run_case compares only the calls both made
            problems = run_case(name, A, B, image, spad, regs, seed + v, fault_ok=v > 0, cover=cover)[0]
            ran += 1
            if problems:
                results.append(dict(capture=meta.get('hit'), variant=v, problems=problems))
    return dict(name=name, cases=ran, failures=results, states='synthetic' if synthetic else 'captured',
                result='pass' if ran and not results else ('no captures' if not ran else 'FAIL'))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('names', nargs='*')
    ap.add_argument('--cases', type=int, default=4)
    ap.add_argument('--fuzz', type=int, default=8)
    ap.add_argument('--record', action='store_true')
    ap.add_argument('--all', action='store_true', help='full cases/fuzz for assembly routines too')
    a = ap.parse_args()
    A, B = load_retail()
    prepare(A)
    if not CAPTURES.is_dir():
        sys.exit(f'no retail captures at {CAPTURES}: record them from the running retail game first '
                 '(or point GAME_FLOW_CAPTURES at an existing set)')
    names = a.names or sorted({p.name for p in CAPTURES.iterdir() if p.is_dir()} | c_routines())
    bad = void_callers(A)
    for line in bad:
        print('VOID CALLER READS v0:', line)
    evidence = json.loads(EVIDENCE.read_text(encoding='utf-8')) if EVIDENCE.exists() else {}
    summary = {}
    converted = c_routines()
    for n in names:
        # converted C: every capture and fuzz variant; unchanged assembly (only relocated): one plain case
        r = test(n, A, B, a.cases, a.fuzz) if n in converted or a.all else test(n, A, B, 1, 0)
        summary[n] = r['result']
        print(n, r['result'], r.get('cases', 0), *(r.get('failures') or [])[:2], flush=True)
        if a.record and r['result'] in ('pass', 'FAIL'):
            e = evidence.setdefault(n, {})
            if n not in converted and not a.all:
                e['relocation_check'] = dict(result=r['result'], cases=r['cases'])
                continue
            e['differential'] = dict(result=r['result'], cases=r['cases'], fuzz=a.fuzz, states=r['states'],
                                     failures=r['failures'][:3])
    if a.record:
        EVIDENCE.write_text(json.dumps(evidence, indent=1, sort_keys=True) + '\n', encoding='utf-8', newline='\n')
    print({k: list(summary.values()).count(k) for k in set(summary.values())})


if __name__ == '__main__':
    main()
