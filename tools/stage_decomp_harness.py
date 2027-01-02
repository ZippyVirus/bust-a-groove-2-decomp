"""Differential harness for stage code: untouched USA retail bytes against compiled readable C (NEW 2026-12-09,
notes/shorty_stage_decomp_20261209/HANDOFF.md).

Both sides run in unicorn on one RAM image, with tools/gte_flag_model.py executing every COP2 instruction of the
executable, of the stage overlay and of the compiled C. The image is a real scene, not a fabricated one:

  1. the USA executable (extracted/USA/SLUS_011.59, sha256 pinned) at 80010000;
  2. the stage package (BUST2.BIN entry 242 for Shorty) at the scene buffer 800DDF98;
  3. the RETAIL Stage_Install 800326F8 runs on it (overlay to 801DB1B8, stage record and model into the stage heap
     8009F3C0); the sound banks, the TIM upload and the BIOS cache flush are stubs (hardware);
  4. the RETAIL Stage_RunInit 80031DE0 runs (Stage_ResetObjects, the object matrices, the overlay's INIT);
  5. a camera (Camera_BuildView 80017A50, retail) and the frame globals are set, and the RETAIL stage callbacks run
     frame after frame (g_StageUpdate, g_StagePreDraw, Exe_FrameUpdateB, g_StagePostDraw), so every snapshot is a
     state the game itself produced. Tests then vary the control variables (state bytes, timers, game type).

A unit runs the retail routine and the compiled C (linked at BLOB, its externs resolved from the address comments
of the source, as tools/prove_exe.py does) from the same RAM and GTE state. They must agree on every RAM byte outside
the stack, BLOB and the stub slots, on the scratchpad, on the ordered calls to stubbed routines with their arguments,
on v0, on the callee-saved registers and sp, and on the whole GTE register file.

The only stubs are routines with hardware effects (Sfx_Play: recorded call; the stage install's banks and uploads);
every other callee (libgte, libgpu packet setters, the billboard and light routines, rand) runs natively on both sides.
"""
import os
import hashlib
import re
import struct
import subprocess
from pathlib import Path

import numpy as np
from unicorn import Uc, UcError, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN, UC_HOOK_CODE, UC_HOOK_MEM_INVALID
import unicorn.mips_const as R

import gte_model
from gte_flag_model import GTEFlag
from bag2_decomp import project_file, toolchain
from bust2inv import bpe, table
from main_exe_diff import addresses, executable

ROOT = Path(__file__).resolve().parents[1]
GCC, NM, OBJCOPY, LD = (toolchain()[n] for n in ('gcc', 'nm', 'objcopy', 'ld'))
EXE_SHA256 = '9b30dfd0b3a9c1caf30397d83ea718b2638931004dd12c1518aeaea68a5d22ab'
BUST_SHA256 = 'e2d32cf59ea7b911d18ec945000f58378b01852ba89b90745dab34aeb1be0cf5'

EXE_BASE, EXE_END = 0x80010000, 0x8005E800
STAGE_BASE = 0x801DB1B8
SCENE_BUF = 0x800DDF98                 # g_SceneBufP1 (8008A310): every package read lands here
STAGE_HEAP = 0x8009F3C0                # g_StageHeapBase (8008A304)
OT, OT_LEN = 0x80160000, 0x1000        # ordering table (4096 entries; stage code links up to entry 0xFFF)
PRIMS, PRIMS_END = 0x80164000, 0x80180000
SLOTS = 0x80180000                     # stub return words
BLOB, BLOB_END = 0x80181000, 0x801CC000
SP = 0x801FFF00
STACK = (0x801F0000, 0x80200000)       # above the largest stage overlay's BSS (Kelly's ends below 801E8400)
RET = 0x80000300                       # return sentinel (never executed)
BIOS_A0 = 0xA0                         # the executable's BIOS stubs (memset, rand, ...) jump here
SCRATCH = 0x1F800000
SAVED = [getattr(R, f'UC_MIPS_REG_S{i}') for i in range(8)] + [R.UC_MIPS_REG_FP]
ARGS = [R.UC_MIPS_REG_A0, R.UC_MIPS_REG_A1, R.UC_MIPS_REG_A2, R.UC_MIPS_REG_A3]
CLOBBER = [R.UC_MIPS_REG_V1, R.UC_MIPS_REG_AT] + [getattr(R, f'UC_MIPS_REG_T{i}') for i in range(10)]

# retail globals the scene sets (names from decomp/main_executable/annotations.json)
G_STAGE_OBJECT = 0x8008A2C8
G_ARENA_END = 0x8008A2CC
G_SCENE_STAGE = 0x8008A308
G_STAGE_HEAP_BASE = 0x8008A304
G_GAME_TYPE = 0x8005E6A4
G_FRAME_STEP = 0x8006EE8C
G_OT = 0x8006EE88
G_PRIM_NEXT = 0x80052E10
G_DISPLAY_BUFFER = 0x8006EE90
G_GEOM_SCREEN_H = 0x8006EE84
G_CAMERA_VIEW = 0x8005E4D0


def resolve(data, path):
    """The entry of BUST2.BIN at `path` (row, child, ...), decompressed."""
    for index in path:
        if data[:4] == b'BPE_':
            data = bpe.decompress(data)
        offset, size = table(data)[index]
        data = data[offset:offset + size]
    return bpe.decompress(data) if data[:4] == b'BPE_' else data


def dbi_code(data):
    assert data[:4] == b'DBI_', 'not a code overlay'
    return data[12:]


def exe_text():
    b = project_file('extracted/USA/SLUS_011.59').read_bytes()
    assert hashlib.sha256(b).hexdigest() == EXE_SHA256, 'not the pinned retail executable'
    return executable()


_BUST = None


def bust():
    global _BUST
    if _BUST is None:
        b = project_file('extracted/USA/BUST2.BIN').read_bytes()
        assert hashlib.sha256(b).hexdigest() == BUST_SHA256, 'not the pinned retail BUST2.BIN'
        _BUST = b
    return _BUST


def ram_image():
    ram = bytearray(0x200000)
    t = exe_text()
    ram[EXE_BASE & 0x1FFFFF:(EXE_BASE & 0x1FFFFF) + len(t)] = t
    return ram


def u32(ram, a):
    return struct.unpack_from('<I', ram, a & 0x1FFFFF)[0]


def p32(ram, a, v):
    struct.pack_into('<I', ram, a & 0x1FFFFF, v & 0xFFFFFFFF)


class GTEStage(GTEFlag):
    """GTEFlag plus MVMVA on the IR vector (v = 3), which the PsyQ matrix helpers (MulMatrix, ApplyMatrix...) issue;
    the arithmetic is GTEFlag's own MVMVA with IR1..3 as the vector (psx-spx)."""

    def command(self, word):
        if word & 0x3F == 0x12 and (word >> 15) & 3 == 3 and (word >> 17) & 3 < 3 and (word >> 13) & 3 != 2:
            sf, lm, mx, cv = (word >> 19) & 1, (word >> 10) & 1, (word >> 17) & 3, (word >> 13) & 3
            self.flag = 0
            m = self._mat({0: 0, 1: 8, 2: 16}[mx])
            vec = list(self.ir[1:4])
            tr = [0, 0, 0] if cv == 3 else [gte_model.S32(self.c[{0: 5, 1: 13}[cv] + i]) for i in range(3)]
            self._macir([(tr[i] << 12) + sum(m[i][j] * vec[j] for j in range(3)) for i in range(3)], sf, lm)
            self.ops.append(('MVMVA', sf, lm))
            return
        super().command(word)


# ---- compile ---------------------------------------------------------------------------------------------------
def compile_c(src, work, defines=(), extra_symbols=None, base=BLOB, end=BLOB_END):
    """(blob bytes, {symbol: address}) for the C source `src` linked at `base`; undefined symbols resolve to the
    address in the comment of their declaration (prove_exe.addresses)."""
    work = Path(work)
    work.mkdir(parents=True, exist_ok=True)
    obj, elf, ld = work / 'u.o', work / 'u.elf', work / 'u.ld'
    subprocess.run([str(GCC), '-O2', '-G0', '-march=r3000', '-mabi=32', '-EL', '-msoft-float', '-mno-abicalls',
                    '-fno-pic', '-ffreestanding', '-fno-builtin', '-nostdlib', '-std=gnu99', '-w',
                    '-fno-zero-initialized-in-bss', '-mno-check-zero-division', f'-I{Path(src).parent}', f'-I{ROOT / "include"}',
                    *defines, '-c', str(src), '-o', str(obj)], check=True)
    undef = [l.split()[-1] for l in subprocess.run([str(NM), '-u', str(obj)], capture_output=True, text=True,
                                                    check=True).stdout.splitlines() if l.strip()]
    text = Path(src).read_text(encoding='utf-8')
    for inc in re.findall(r'#include\s+"([^"]+)"', text):
        text += '\n' + next(d / inc for d in (Path(src).parent, ROOT / 'include') if (d / inc).exists()).read_text(encoding='utf-8')
    table = {**(extra_symbols or {}), **addresses(text)}
    missing = [u for u in undef if u not in table]
    if missing:
        raise SystemExit(f'{src}: no address for {missing} (add an address comment to the declaration)')
    ld.write_text('OUTPUT_ARCH(mips)\n' + ''.join(f'{u} = 0x{table[u]:08X};\n' for u in undef) +
                  f'SECTIONS {{ . = 0x{base:08X}; .text : {{ *(.text*) }} .rodata : {{ *(.rodata*) }} '
                  '.data : { *(.data*) *(.sdata*) } .bss : { *(.bss*) *(.sbss*) *(COMMON) } '
                  '/DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note* .gnu.attributes .mdebug*) } }\n')
    subprocess.run([str(LD), '-T', str(ld), '-o', str(elf), str(obj)], check=True)
    subprocess.run([str(OBJCOPY), '-O', 'binary', str(elf), str(work / 'u.bin')], check=True)
    syms = {}
    for line in subprocess.run([str(NM), str(elf)], capture_output=True, text=True, check=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            syms[p[2]] = int(p[0], 16) & 0xFFFFFFFF
    blob = (work / 'u.bin').read_bytes()
    assert base + len(blob) <= end, f'{src}: compiled code too large ({len(blob):#x} bytes)'
    return blob, syms


# ---- machine ---------------------------------------------------------------------------------------------------
class Machine:
    """One side: a RAM image, the GTE model on every COP2 instruction of `code_ranges`, stubs {address: name}."""

    def __init__(self, image, code_ranges, stubs=None):
        self.stubs = dict(stubs or {})
        ram = bytearray(image)
        self.slot = {}
        for i, a in enumerate(sorted(self.stubs)):
            s = SLOTS + 4 * i
            self.slot[a] = s
            struct.pack_into('<III', ram, a & 0x1FFFFF, 0x3C020000 | (s >> 16), 0x03E00008, 0x8C420000 | (s & 0xFFFF))
        self.image = bytes(ram)
        self.uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(0, 0x200000)
        self.uc.mem_map(SCRATCH, 0x1000)
        self.gte = GTEStage()
        for lo, hi in code_ranges:
            delay = set()
            sites = gte_model.cop2_sites(self.image, 0x80000000, lo, hi, delay)
            self.gte.attach(self.uc, lo, hi, sites=sites, delay_slots=delay)
        for a in self.stubs:
            self.uc.hook_add(UC_HOOK_CODE, self._on_stub, begin=a, end=a)
        self.uc.hook_add(UC_HOOK_CODE, self._on_ret, begin=RET, end=RET)

    def _on_ret(self, uc, a, size, _):
        self.done = True
        uc.emu_stop()

    def _on_stub(self, uc, a, size, _):
        name = self.stubs[a]
        regs = [uc.reg_read(r) for r in ARGS]
        sp = uc.reg_read(R.UC_MIPS_REG_SP)
        spec = STUB_ARGS.get(name, ('v', 'v', 'v', 'v'))
        args = []
        for i, k in enumerate(spec):            # 'v' = the value, n = the n bytes a pointer argument points at
            v = regs[i] if i < 4 else int.from_bytes(uc.mem_read((sp + 4 * i) & 0x1FFFFFFF, 4), 'little')
            args.append(v if k == 'v' else bytes(uc.mem_read(v & 0x1FFFFFFF, k)))
        seq = self.rets.get(name, [0])
        n = self.ret_i.get(name, 0)
        self.ret_i[name] = n + 1
        value = seq[n % len(seq)] if not callable(seq) else seq(uc, regs)
        uc.mem_write(self.slot[a] & 0x1FFFFFFF, struct.pack('<I', value & 0xFFFFFFFF))
        for r in CLOBBER:
            uc.reg_write(r, 0x0BADF00D)
        self.calls.append((name, *args))

    def run(self, ram, entry, args=(), gte=None, rets=None, limit=20_000_000):
        """Run `entry` from RAM `ram` (bytes, 2 MB) and the GTE state `gte` (GTEFlag.__dict__ copy)."""
        uc = self.uc
        img = bytearray(ram)
        for a in self.stubs:                                # the stub words override the image
            img[a & 0x1FFFFF:(a & 0x1FFFFF) + 12] = self.image[a & 0x1FFFFF:(a & 0x1FFFFF) + 12]
        uc.mem_write(0, bytes(img[:0x200000]))
        if len(ram) > 0x200000:
            uc.mem_write(SCRATCH, bytes(ram[0x200000:0x201000]))
        else:
            uc.mem_write(SCRATCH, bytes(0x1000))
        if gte is not None:
            set_gte(self.gte, gte)
        self.calls, self.rets, self.ret_i = [], dict(rets or {}), {}
        for r in CLOBBER + [R.UC_MIPS_REG_V0]:
            uc.reg_write(r, 0x0BADF00D)
        for i, r in enumerate(SAVED):
            uc.reg_write(r, 0x5A5A0000 + i)
        for i, v in enumerate(args[:4]):
            uc.reg_write(ARGS[i], v & 0xFFFFFFFF)
        for i, v in enumerate(args[4:]):
            uc.mem_write((SP + 16 + 4 * i) & 0x1FFFFFFF, struct.pack('<I', v & 0xFFFFFFFF))
        uc.reg_write(R.UC_MIPS_REG_SP, SP)
        uc.reg_write(R.UC_MIPS_REG_RA, RET)
        self.done = False
        try:
            uc.emu_start(entry, RET, count=limit)
        except UcError as e:
            if not self.done:
                raise RuntimeError(f'{e} at pc {uc.reg_read(R.UC_MIPS_REG_PC):08X} ra {uc.reg_read(R.UC_MIPS_REG_RA):08X}')
        if not self.done and uc.reg_read(R.UC_MIPS_REG_PC) != RET:
            raise RuntimeError(f'did not return: pc {uc.reg_read(R.UC_MIPS_REG_PC):08X}')
        out = bytes(uc.mem_read(0, 0x200000)) + bytes(uc.mem_read(SCRATCH, 0x1000))
        return dict(ram=out, calls=self.calls, v0=uc.reg_read(R.UC_MIPS_REG_V0),
                    saved=tuple(uc.reg_read(r) for r in SAVED), sp=uc.reg_read(R.UC_MIPS_REG_SP),
                    gte=get_gte(self.gte))


def get_gte(g):
    return {k: (list(v) if isinstance(v, list) else v) for k, v in vars(g).items() if k not in ('log', 'ops')}


def set_gte(g, state):
    for k, v in state.items():
        setattr(g, k, list(v) if isinstance(v, list) else v)
    g.log, g.ops = [], []


# ---- the scene -------------------------------------------------------------------------------------------------
class RandSeq:
    """rand() for the stub: the PsyQ/BIOS generator's shape (next = next * 1103515245 + 12345, (next >> 16) & 0x7FFF),
    from a seed; a fresh object per run gives both sides the same values."""

    def __init__(self, seed):
        self.x = seed & 0xFFFFFFFF

    def __call__(self, uc=None, regs=None):
        self.x = (self.x * 1103515245 + 12345) & 0xFFFFFFFF
        return (self.x >> 16) & 0x7FFF


INSTALL_STUBS = {0x8002CDF4: 'Sound_OpenBankGroup', 0x800302CC: 'TimTable_DecompressUpload',
                 0x8004B60C: 'FlushCache', 0x8004010C: 'VSync', 0x80047F88: 'DrawSync',
                 0x8004B6DC: 'EnterCriticalSection', 0x8004B6EC: 'ExitCriticalSection', 0x8004B5DC: 'rand'}
# the stubs of every frame and unit run: the sound call, rand (a BIOS call, A(2Fh): a scripted sequence) and the
# VRAM copy MoveImage (libgpu: queues a GPU transfer; recorded with the RECT it copies)
FRAME_STUBS = {0x8002D230: 'Sfx_Play', 0x8004B5DC: 'rand', 0x800482F4: 'MoveImage'}
STUB_ARGS = {'rand': (), 'Sfx_Play': ('v', 'v', 'v', 'v'), 'MoveImage': (8, 'v', 'v'), 'VSync': (), 'DrawSync': ('v',),
             'FlushCache': (), 'EnterCriticalSection': (), 'ExitCriticalSection': (),
             'Sound_OpenBankGroup': ('v', 'v'), 'Light_Update': (), 'TimTable_DecompressUpload': ('v', 'v', 'v')}


class Scene:
    """A retail stage, installed and initialised by the retail code, then run frame by frame."""

    def __init__(self, entry=242, kind=5, model_child=10, bios=b''):
        """`bios`: code for the BIOS vector 000000A0, for a stage that calls a BIOS routine which is not a stub."""
        self.kind = kind
        ram = ram_image()
        ram[BIOS_A0:BIOS_A0 + len(bios)] = bios
        pkg = resolve(bust(), [entry])
        ram[SCENE_BUF & 0x1FFFFF:(SCENE_BUF & 0x1FFFFF) + len(pkg)] = pkg
        ram[G_SCENE_STAGE & 0x1FFFFF] = kind
        p32(ram, G_STAGE_HEAP_BASE, STAGE_HEAP)
        struct.pack_into('<h', ram, G_GAME_TYPE & 0x1FFFFF, 3)        # Practice: no dancer name-call banks
        ram += bytes(0x1000)                                            # scratchpad
        self.overlay = dbi_code(resolve(bust(), [entry, 0]))
        m = Machine(ram, [(EXE_BASE, EXE_END)], INSTALL_STUBS)
        r = m.run(ram, 0x800326F8, (SCENE_BUF,), rets={'Sound_OpenBankGroup': [2], 'rand': [0],
                                                       'TimTable_DecompressUpload': [model_child]})
        ram = bytearray(r['ram'])
        so = u32(ram, G_STAGE_OBJECT)
        assert ram[so & 0x1FFFFF] == kind, 'stage record not built'
        assert ram[STAGE_BASE & 0x1FFFFF:(STAGE_BASE & 0x1FFFFF) + len(self.overlay)] == self.overlay
        struct.pack_into('<h', ram, G_GAME_TYPE & 0x1FFFFF, 0)          # an ordinary 1P match from here
        self.code_ranges = [(EXE_BASE, EXE_END), (STAGE_BASE, STAGE_BASE + len(self.overlay) & ~3)]
        self.machine = Machine(ram, self.code_ranges, FRAME_STUBS)
        self.rand = RandSeq(20261209)
        g = GTEStage()
        r = self.machine.run(ram, 0x80031DE0, (u32(ram, G_ARENA_END),), gte=get_gte(g),
                             rets={'rand': self.rand})                                  # Stage_RunInit
        self.ram = bytearray(r['ram'])
        self.gte = r['gte']
        self.init_calls = r['calls']
        self.frame_setup()

    def frame_setup(self, step=2):
        """The per-frame globals a match sets before the stage runs (Frame_Begin's share, fixed values)."""
        ram = self.ram
        p32(ram, G_OT, OT)
        p32(ram, G_PRIM_NEXT, PRIMS)
        p32(ram, G_FRAME_STEP, step)
        p32(ram, G_DISPLAY_BUFFER, 0)
        p32(ram, G_GEOM_SCREEN_H, 0x180)
        for i in range(OT_LEN):                                       # an empty OT: each entry links the previous
            p32(ram, OT + 4 * i, 0x00FFFFFF if i == 0 else (OT + 4 * (i - 1)) & 0xFFFFFF)
        g = self.gte
        g['c'][26] = 0x180                                            # H
        g['c'][24], g['c'][25] = 0x100 << 16, 0x78 << 16              # OFX, OFY
        g['c'][27], g['c'][28] = 0xFFF0, 0x1000000 & 0xFFFFFFFF       # DQA, DQB (values of the frame setup)
        g['c'][29], g['c'][30] = 0x155, 0x100                         # ZSF3, ZSF4: InitGeom's, for the average depths

    def camera(self, pos=(0, -900, 0), angles=(0x60, 0, 0), dist=0x1400, roll=0):
        """Run the retail Camera_BuildView 80017A50 for a camera pose; g_CameraView follows."""
        ram = self.ram
        struct.pack_into('<3i', ram, 0x8005E538 & 0x1FFFFF, *pos)
        struct.pack_into('<4h', ram, 0x8005E530 & 0x1FFFFF, *angles, 0)
        struct.pack_into('<h', ram, 0x8005E548 & 0x1FFFFF, dist)
        p32(ram, 0x8005E560, roll)
        r = self.machine.run(ram, 0x80017A50, gte=self.gte)
        self.ram, self.gte = bytearray(r['ram']), r['gte']

    def call(self, entry, args=()):
        r = self.machine.run(self.ram, entry, args, gte=self.gte, rets={'rand': self.rand})
        self.ram, self.gte = bytearray(r['ram']), r['gte']
        return r

    def frame(self):
        """One stage frame as Game Flow runs it: update, then Exe_FrameUpdateB (pre-draw, objects, post-draw)."""
        self.frame_setup(u32(self.ram, G_FRAME_STEP))
        self.call(0x8002F1A8)                                         # Stage_RunUpdate
        self.call(0x8002F1EC)                                         # Exe_FrameUpdateB
        return self


# ---- comparison ------------------------------------------------------------------------------------------------
def mask_for(blob_len):
    m = np.ones(0x201000, dtype=bool)
    for lo, hi in (STACK, (BLOB, BLOB + max(blob_len, 0x1000)), (SLOTS, SLOTS + 0x400)):
        m[lo & 0x1FFFFF:(lo & 0x1FFFFF) + (hi - lo)] = False
    return m


def compare(x, y, mask, ret_bits=32):
    """None when the two runs agree, else a description of the first difference. ret_bits: the routine's return
    width (0 for a void routine, whose v0 is whatever its last callee left)."""
    if x['calls'] != y['calls']:
        for k, (p, q) in enumerate(zip(x['calls'], y['calls'])):
            if p != q:
                return f'call {k} differs: retail {p} / C {q}'
        return f'call count {len(x["calls"])} / {len(y["calls"])}'
    vm = (1 << ret_bits) - 1
    if x['v0'] & vm != y['v0'] & vm:
        return f'v0 {x["v0"] & vm:08X} / {y["v0"] & vm:08X}'
    if x['saved'] != y['saved'] or x['sp'] != y['sp']:
        return 'callee-saved registers or sp differ'
    a = np.frombuffer(x['ram'], dtype=np.uint8)
    b = np.frombuffer(y['ram'], dtype=np.uint8)
    diff = np.nonzero((a != b) & mask)[0]
    if len(diff):
        def name(k):
            return f'{0x80000000 | int(k):08X}' if k < 0x200000 else f'{SCRATCH + int(k) - 0x200000:08X}'
        return f'{len(diff)} bytes differ, first at ' + ', '.join(
            f'{name(k)} ({a[k]:02X}/{b[k]:02X})' for k in diff[:8])
    for k in x['gte']:
        if x['gte'][k] != y['gte'][k]:
            return f'GTE {k} differs: {x["gte"][k]} / {y["gte"][k]}'
    return None
