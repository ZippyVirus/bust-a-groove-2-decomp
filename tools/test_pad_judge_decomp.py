"""Differential test: readable pad-judgement C against the retail MIPS.

Compiles src/main_executable_retail/pad_input.c with the bundled
psn00bsdk gcc, loads it next to the retail SLUS_011.59 in unicorn, and runs each
original routine (80011700..800120BC) and its readable counterpart on the same
randomized battle state. Return values and all RAM below the stack must match.

python tools/test_pad_judge_decomp.py
"""
import random, struct, subprocess, sys, tempfile, unittest
from pathlib import Path
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN
import unicorn.mips_const as R

from bag2_decomp import project_file, toolchain

ROOT = Path(__file__).resolve().parents[1]
EXE = project_file('extracted/USA/SLUS_011.59')
SRC = ROOT / 'src/main_executable_retail/pad_input.c'
TOOLS = toolchain()
BLOB = 0x80180000          # readable C, clear of retail text/data/BSS
RET = 0x80010000           # return sentinel (first word of the exe, never run)
SP = 0x801FF000
STACK_LO = 0x1F0000        # RAM compare stops here (frame layouts differ)

RETAIL = {
    'PadJudge_OpenWindow': 0x80011700,
    'PadJudge_CountCommandSteps': 0x80011758,
    'PadJudge_MatchBackward': 0x800118F4,
    'PadJudge_RecognizeCommand': 0x80011A04,
    'PadJudge_ReadBar': 0x80011C3C,
    'PadJudge_FinishBar': 0x80011F00,
    'PadJudge_ResetSides': 0x80012084,
}
BUTTONS = [0x1000, 0x2000, 0x4000, 0x8000, 0x10, 0x20, 0x40, 0x80, 0x08, 0x02, 0x04, 0x01]
ARROWS = BUTTONS[:4]
FACES = [0x10, 0x20, 0x40, 0x80]
HIST = 0x8005FDB8
ACTOR = 0x80150000
TABLES = 0x80151000
SEQS = 0x80158000


def build():
    with tempfile.TemporaryDirectory(prefix='padjudge_') as directory:
        out = Path(directory)
        elf = out / 'pad.elf'
        subprocess.run([str(TOOLS['gcc']), '-O2', '-G0', '-march=r3000', '-mabi=32', '-EL', '-msoft-float',
                        '-mno-abicalls', '-fno-pic', '-ffreestanding', '-fno-builtin', '-nostdlib',
                        '-std=gnu99', '-I', str(ROOT / 'include'), '-w', f'-Wl,-Ttext=0x{BLOB:08X}', '-Wl,-e,0', '-o', str(elf),
                        str(SRC)], check=True)
        subprocess.run([str(TOOLS['objcopy']), '-O', 'binary', '-j', '.text', str(elf), str(out / 'pad.bin')],
                       check=True)
        syms = {}
        for line in subprocess.run([str(TOOLS['nm']), str(elf)], check=True, capture_output=True,
                                   text=True).stdout.splitlines():
            parts = line.split()
            if len(parts) == 3:
                syms[parts[2]] = int(parts[0], 16) & 0xFFFFFFFF
        return (out / 'pad.bin').read_bytes(), syms


class PadJudgeDifferential(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.blob, cls.syms = build()
        for name in RETAIL:
            assert name in cls.syms, name
        exe = EXE.read_bytes()
        t_addr, t_size = struct.unpack_from('<II', exe, 0x18)
        assert t_addr == 0x80010000
        cls.exe = exe[0x800:0x800 + t_size]

    # ---- emulator helpers -------------------------------------------------
    def setUp(self):
        self.uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(0, 0x200000)
        self.write(0x80010000, self.exe)
        self.write(BLOB, self.blob)

    def write(self, a, data): self.uc.mem_write(a & 0x1FFFFFFF, bytes(data))
    def read(self, a, n): return bytes(self.uc.mem_read(a & 0x1FFFFFFF, n))
    def w32(self, a, v): self.write(a, struct.pack('<I', v & 0xFFFFFFFF))
    def w16(self, a, v): self.write(a, struct.pack('<H', v & 0xFFFF))
    def w8(self, a, v): self.write(a, bytes([v & 0xFF]))

    def call(self, addr, args):
        regs = [R.UC_MIPS_REG_A0, R.UC_MIPS_REG_A1, R.UC_MIPS_REG_A2, R.UC_MIPS_REG_A3]
        for i, v in enumerate(args[:4]):
            self.uc.reg_write(regs[i], v & 0xFFFFFFFF)
        for i, v in enumerate(args[4:]):
            self.w32(SP + 0x10 + i * 4, v)
        self.uc.reg_write(R.UC_MIPS_REG_SP, SP)
        self.uc.reg_write(R.UC_MIPS_REG_RA, RET)
        self.uc.emu_start(addr, RET, count=500000)
        return self.uc.reg_read(R.UC_MIPS_REG_V0)

    def compare(self, name, args, ret_mask=0xFFFFFFFF, what=''):
        """ret_mask 0 for void routines (v0 is then scratch)."""
        snap = self.read(0x80000000, 0x200000)
        r_ret = self.call(RETAIL[name], args) & ret_mask
        r_ram = self.read(0x80000000, STACK_LO)
        self.write(0x80000000, snap)
        c_ret = self.call(self.syms[name], args) & ret_mask
        c_ram = self.read(0x80000000, STACK_LO)
        self.assertEqual(r_ret, c_ret, f'{name} return {what}')
        if r_ram != c_ram:
            diff = [i for i in range(len(r_ram)) if r_ram[i] != c_ram[i]][:8]
            self.fail(f'{name} RAM differs at ' +
                      ', '.join(f'{0x80000000 + i:08X} retail {r_ram[i]:02X} C {c_ram[i]:02X}'
                                for i in diff) + f' {what}')

    # ---- random battle state ---------------------------------------------
    def sequence(self, rng):
        n = rng.randint(1, 7)
        final = rng.choice(FACES + ARROWS + [0x08, 0x02])
        return [final] + [rng.choice(ARROWS) for _ in range(n - 1)]   # stored final-first

    def state(self, rng):
        clock = rng.choice([rng.randint(300, 6000), rng.randint(32700, 40000)])
        self.w32(0x8008A354, clock)
        self.w32(0x8006EE8C, rng.randint(1, 4))                       # g_FrameStep
        index = rng.randrange(148)
        self.w32(0x800606F8, index)
        pool, addr = [], SEQS
        for _ in range(48):
            seq = self.sequence(rng)
            self.write(addr, b''.join(struct.pack('<H', b) for b in seq + [0]))
            pool.append((addr, seq))
            addr += 0x20
        for side in range(2):
            mode = rng.choice([0, 1, 2])
            self.w8(0x8005FBBC + side, mode)
            actor = ACTOR + side * 0x100
            self.w8(actor + 4, rng.randrange(3))
            self.w8(actor + 5, side if rng.random() < 0.8 else side ^ 1)
            self.w32(0x80060E30 + side * 8, actor)
            # history: noise plus, often, a command entered forward in time
            hist = bytearray(rng.getrandbits(8) for _ in range(148 * 8))
            for k in range(148):
                p = 0
                if rng.random() < 0.12:
                    p = rng.choice(BUTTONS)
                    if rng.random() < 0.15:
                        p |= rng.choice(BUTTONS)
                struct.pack_into('<H', hist, k * 8 + 2, p)
            if rng.random() < 0.7:
                _, seq = rng.choice(pool)
                k = (index - rng.randint(0, 40)) % 148
                for b in seq:                       # final first, then older arrows
                    struct.pack_into('<H', hist, k * 8 + 2, b)
                    k = (k - rng.randint(1, 12)) % 148
            self.write(HIST + side * 0x4A0, hist)
            # SideAnim and MatchSide: random bytes, then plausible key fields
            self.write(0x8005E2E8 + side * 0x24, bytes(rng.getrandbits(8) for _ in range(0x24)))
            self.w32(0x8005E2E8 + side * 0x24, clock - rng.randint(-5, 220))   # window open
            if rng.random() < 0.3:
                self.w16(0x8005E2E8 + side * 0x24 + 8, -1)                     # input_time
            self.w8(0x8005E2E8 + side * 0x24 + 0x10, rng.randint(-1, 7))       # steps_entered
            self.w8(0x8005FC18 + side * 0x32 + 8, rng.randint(0, 7))           # command_len
        for char in range(3):                    # per (char, mode, side) command tables
            for mode in range(3):
                for side in range(2):
                    off = char * 32 + mode * 8 + side * 4
                    short = TABLES + off * 0x40
                    long_ = short + 0xC0
                    self.w32(0x8004EDCC + off, short)
                    self.w32(0x8004F00C + off, long_)
                    for i in range(43):
                        self.w32(short + i * 4, rng.choice(pool)[0])
                    for i in range(31):
                        self.w32(long_ + i * 4, rng.choice(pool)[0])
        self.w16(0x8005FC0E, clock - rng.randint(0, 160))                      # g_BarStartFrame
        self.w16(0x8005F7CA, rng.randint(40, 130))                              # g_BarJudgeOffset
        self.w8(0x8005FB4B, rng.choice([1, 2, 5, 0xFF]))                       # perfect window
        return pool, index

    def command(self, rng):
        return rng.choice([rng.randint(1, 42), rng.randint(50, 80), 0, 43, 49, 81, 200])

    # ---- tests ------------------------------------------------------------
    def test_open_window_and_reset(self):
        rng = random.Random(1)
        for case in range(300):
            self.state(rng)
            self.compare('PadJudge_OpenWindow', [rng.randint(-8, 12)], 0, what=f'case {case}')
            self.state(rng)
            self.compare('PadJudge_ResetSides', [], 0, what=f'case {case}')

    def test_match_backward(self):
        rng = random.Random(2)
        for case in range(1500):
            pool, index = self.state(rng)
            side = rng.randrange(2)
            seq = rng.choice(pool)[0]
            args = [HIST + side * 0x4A0, rng.randrange(148), seq, rng.randint(0, 150),
                    rng.choice([0xFF, 0xFF, 0, 1, 2, 3]), side]
            self.compare('PadJudge_MatchBackward', args, what=f'case {case} {args}')

    def test_recognize_command(self):
        rng = random.Random(3)
        for case in range(1500):
            _, index = self.state(rng)
            side = rng.randrange(2)
            args = [HIST + side * 0x4A0, rng.randrange(148), rng.randint(0, 150),
                    self.command(rng), side]
            self.compare('PadJudge_RecognizeCommand', args, 0xFF, f'case {case} {args}')

    def test_count_command_steps(self):
        rng = random.Random(4)
        for case in range(1500):
            pool, index = self.state(rng)
            side = rng.randrange(2)
            clock = struct.unpack('<i', self.read(0x8008A354, 4))[0]
            args = [HIST + side * 0x4A0, rng.randrange(148), rng.choice(pool)[0],
                    rng.randint(1, 147), 2, side, clock - rng.randint(-20, 60),
                    clock - rng.randint(0, 150)]
            self.compare('PadJudge_CountCommandSteps', args, what=f'case {case}')

    def test_read_bar(self):
        rng = random.Random(5)
        for case in range(800):
            self.state(rng)
            clock = struct.unpack('<i', self.read(0x8008A354, 4))[0]
            args = [rng.randrange(2), self.command(rng), clock - rng.randint(-20, 60)]
            self.compare('PadJudge_ReadBar', args, 0, what=f'case {case} {args}')

    def test_finish_bar(self):
        rng = random.Random(6)
        for case in range(1500):
            self.state(rng)
            args = [rng.randrange(2), self.command(rng)]
            self.compare('PadJudge_FinishBar', args, 0, what=f'case {case} {args}')


U, R_, D, L = 0x1000, 0x2000, 0x4000, 0x8000
TRI, CIR, CRO, SQU, R1 = 0x10, 0x20, 0x40, 0x80, 0x08


class HeavyPreliminaries(PadJudgeDifferential):
    """NEW CE 2026-11-21 (combat rebalance amendment s5): a heavy attack (combat.c Combat_Intent) needs
    steps_entered >= command length - 1, and steps_entered is the RETAIL PadJudge_CountCommandSteps (80011758) count.
    Run on hand-made Mix-mode histories, the retail routine counts face-button preliminaries like arrows, strictly
    in order: a skipped or swapped face button stops the count (so the launch is a light), repeated inputs need
    one press each, and at most 2 wrong button bits between steps are forgiven. All presses here come before the
    4th-beat window (final_opens), where the heavy is decided."""

    def count(self, command_in_entry_order, presses, side=0):
        """steps the retail routine counts for presses (one sample each, oldest first) of a command given in entry
        order (final button last)."""
        stored = [command_in_entry_order[-1]] + command_in_entry_order[-2::-1]     # final first, then reversed
        self.write(SEQS, b''.join(struct.pack('<H', b) for b in stored + [0]))
        self.w8(0x8005FBBC + side, 1)                                              # Mix mode
        hist = bytearray(148 * 8)
        for k, p in enumerate(presses):
            struct.pack_into('<H', hist, k * 8 + 2, p)
        self.write(HIST + side * 0x4A0, hist)
        n = len(presses)
        r = self.call(RETAIL['PadJudge_CountCommandSteps'], [HIST + side * 0x4A0, n - 1, SEQS, n, 2, side, 10000, 0])
        return r - (1 << 32) if r & 0x80000000 else r

    def heavy(self, cmd, presses):
        return self.count(cmd, presses) >= len(cmd) - 1 and len(cmd) >= 3

    def test_face_button_preliminaries(self):
        robo = [R_, CIR, CIR, D, CRO]                  # Robo-Z Gold style: R O O D X
        capo = [TRI, CIR, TRI, CIR]                    # Capoeira style, face buttons only
        cases = [
            (robo, [R_, CIR, CIR, D, R1], True, 'every preliminary, then R1'),
            (robo, [R_, CIR, D, R1], False, 'one repeated Circle skipped'),
            (robo, [R_, D, R1], False, 'both Circles skipped'),
            (robo, [R_, CIR, CIR, R1], False, 'last arrow missing'),
            (robo, [CIR, R_, CIR, D, R1], False, 'order swapped at the start'),
            (capo, [TRI, CIR, TRI, R1], True, 'face-button-only command'),
            (capo, [TRI, TRI, R1], False, 'face-button-only, Circle skipped'),
            (capo, [TRI, CIR, R1], False, 'face-button-only, last step missing'),
            ([U, D, SQU], [U, D, R1], True, 'arrows only before the final'),
            ([U, SQU], [U, R1], False, 'two-button command: never heavy'),
            (robo, [R_, CRO, CIR, CIR, D, R1], True, 'one wrong button between steps is forgiven'),
            (robo, [R_, CRO, CRO, CRO, CIR, CIR, D, R1], False, 'a third wrong button fails the command'),
            (robo, [R_, CIR, 0, CIR, D, R1], True, 'gaps between presses are fine'),
        ]
        for cmd, presses, want, why in cases:
            self.assertEqual(self.heavy(cmd, presses), want, (why, self.count(cmd, presses)))

    def test_light_by_choice(self):
        """With two circles a player chooses a light by pressing R1 before finishing the preliminaries."""
        robo = [R_, CIR, CIR, D, CRO]
        for k in range(len(robo) - 1):
            self.assertFalse(self.heavy(robo, robo[:k] + [R1]), k)

    # the differential cases are inherited and need not run twice
    test_open_window_and_reset = test_match_backward = test_recognize_command = None
    test_count_command_steps = test_read_bar = test_finish_bar = None


if __name__ == '__main__':
    unittest.main(verbosity=2)
