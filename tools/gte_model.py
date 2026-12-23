"""A small PS1 GTE (COP2) model for differential tests in unicorn (2026-11-16, extended 2026-11-27).

Unicorn has no GTE. `GTE.attach(target, lo, hi)` adds a code hook over [lo, hi) that executes every mfc2/cfc2/mtc2/
ctc2, lwc2/swc2 and GTE command found there on this model and skips the instruction; with `sites` (see cop2_sites())
only those instruction addresses are hooked, which keeps a long-running routine fast. `target` is a test Machine
(m.u unicorn, m.reg, m.r, m.w) or a unicorn Uc. Commands not modelled raise, so a test never passes by ignoring one.

Modelled (psx-spx "GTE Registers" / "GTE Coordinate Calculation Commands" / "GTE General Purpose Calculation
Commands" / "GTE Color Calculation Commands"):
  - the register file's packing: 16-bit pairs, sign extension of VZ/IR/R33/L33/LB3/H/DQA/ZSF3/ZSF4, the 16-bit
    SZ0..3 and OTZ, the SXY FIFO (SXYP write pushes, read = SXY2), the SZ FIFO, the colour FIFO RGB0..2, IRGB/ORGB,
    LZCS/LZCR;
  - RTPS, RTPT (UNR divide), NCLIP, OP, MVMVA (rotation/light/colour matrix; TR/BK/none; V0..V2/IR), SQR, GPF, GPL,
    AVSZ3, AVSZ4, NCS, NCT, NCCS, NCCT, NCDS, NCDT, CC, CDP, DPCS, DPCT, DCPL, INTPL, with their sf/lm bits, IR
    saturation and the colour FIFO push.
  Not modelled (raise): MVMVA with mx = 3 or the buggy cv = 2 (FC) form, and any other command number.
  FLAG is not modelled (reads as 0; nothing proven reads it); MAC1..3 keep the low 32 bits of the product sums.
Exactness against hardware matters less than determinism and faithful register packing: retail and new code run on
the same model, so a different command, operand or register access shows up. `trace = True` records each command
word with the whole register file as it was when the command ran (self.log), for tests that compare operands.
"""
import struct

S16 = lambda v: ((v & 0xFFFF) ^ 0x8000) - 0x8000
S32 = lambda v: ((v & 0xFFFFFFFF) ^ 0x80000000) - 0x80000000
U32 = lambda v: v & 0xFFFFFFFF
PAIRS_D = {0: (0, 1), 2: (2, 3), 4: (4, 5)}         # VXY0..2 -> their halves in self.v
PAIRS_C = (0, 1, 2, 3)                              # R11R12, R13R21, R22R23, R31R32
UNR = [max(0, (0x40000 // (i + 0x100) + 1) // 2 - 0x101) for i in range(0x101)]   # the GTE's divide table (psx-spx)
SIGNED_C = (4, 12, 20, 26, 27, 29, 30)              # control registers that read back sign-extended from 16 bits
NAMES = {0x01: 'RTPS', 0x06: 'NCLIP', 0x0C: 'OP', 0x10: 'DPCS', 0x11: 'INTPL', 0x12: 'MVMVA', 0x13: 'NCDS',
         0x14: 'CDP', 0x16: 'NCDT', 0x1B: 'NCCS', 0x1C: 'CC', 0x1E: 'NCS', 0x20: 'NCT', 0x28: 'SQR', 0x29: 'DCPL',
         0x2A: 'DPCT', 0x2D: 'AVSZ3', 0x2E: 'AVSZ4', 0x30: 'RTPT', 0x3D: 'GPF', 0x3E: 'GPL', 0x3F: 'NCCT'}


def sat(x, lo, hi):
    return max(lo, min(hi, x))


class GTE:
    def __init__(self, seed_words=None):
        self.d = [0] * 32       # data registers as read back (32-bit unsigned views where raw)
        self.c = [0] * 32
        self.v = [0] * 6        # VX0 VY0 VX1 VY1 VX2 VY2 (s16)
        self.vz = [0] * 3       # VZ0..2 (s16)
        self.ir = [0] * 4       # IR0..3 (s16)
        self.mac = [0] * 4      # MAC0..3 (s32)
        self.lzcs = 0
        self.rot = [0] * 9      # R11 R12 R13 R21 R22 R23 R31 R32 R33 (s16)
        self.rgb = [0, 0, 0]    # colour FIFO RGB0..2 (raw words)
        self.ops = []           # executed commands (name, sf, lm) for tests
        self.trace = False
        self.log = []           # with trace: (command word, register file before it)
        if seed_words:
            for r, w in seed_words.items():
                self.mtc2(r, w)

    # ---- register file
    def mtc2(self, r, w):
        w = U32(w)
        if r in (0, 2, 4):
            i = r
            self.v[i], self.v[i + 1] = S16(w), S16(w >> 16)
        elif r in (1, 3, 5):
            self.vz[r // 2] = S16(w)
        elif 8 <= r <= 11:
            self.ir[r - 8] = S16(w)
        elif r == 15:           # SXYP: push onto the SXY FIFO
            self.d[12:15] = self.d[13:15] + [w]
        elif r in (7, 16, 17, 18, 19):
            self.d[r] = w & 0xFFFF
        elif 20 <= r <= 22:
            self.rgb[r - 20] = w
        elif 24 <= r <= 27:
            self.mac[r - 24] = S32(w)
        elif r == 28:           # IRGB: 5-bit colours to IR1..3
            self.ir[1:4] = [(w & 0x1F) << 7, (w >> 5 & 0x1F) << 7, (w >> 10 & 0x1F) << 7]
        elif r == 30:
            self.lzcs = S32(w)
        elif r in (29, 31):
            pass                # read-only
        else:
            self.d[r] = w

    def mfc2(self, r):
        if r in (0, 2, 4):
            return U32((self.v[r + 1] << 16) | (self.v[r] & 0xFFFF))
        if r in (1, 3, 5):
            return U32(self.vz[r // 2])
        if 8 <= r <= 11:
            return U32(self.ir[r - 8])
        if r == 15:
            return self.d[14]
        if 24 <= r <= 27:
            return U32(self.mac[r - 24])
        if r in (28, 29):       # IRGB / ORGB read back the saturated IR1..3 / 80h
            c = [sat(x >> 7, 0, 0x1F) for x in self.ir[1:4]]
            return c[0] | c[1] << 5 | c[2] << 10
        if r == 30:
            return U32(self.lzcs)
        if r == 31:
            x = U32(self.lzcs)
            if x & 0x80000000:
                x = ~x & 0xFFFFFFFF
            n = 0
            while n < 32 and not (x & (0x80000000 >> n)):
                n += 1
            return n
        if 20 <= r <= 22:
            return self.rgb[r - 20]
        return self.d[r]

    def ctc2(self, r, w):
        w = U32(w)
        if r < 4:
            self.rot[2 * r], self.rot[2 * r + 1] = S16(w), S16(w >> 16)
        elif r == 4:
            self.rot[8] = S16(w)
        elif r == 31:
            self.c[31] = w & 0x7FFFF000
        else:
            self.c[r] = w

    def cfc2(self, r):
        if r < 4:
            return U32((self.rot[2 * r + 1] << 16) | (self.rot[2 * r] & 0xFFFF))
        if r == 4:
            return U32(self.rot[8])
        if r in SIGNED_C:
            return U32(S16(self.c[r]))
        return self.c[r]

    # ---- helpers
    def _matrix(self, mx):
        """mx 0 rotation, 1 light, 2 light colour: 9 s16 in row order."""
        if mx == 0:
            return list(self.rot)
        base = (8, 16)[mx - 1]
        out = []
        for k in range(4):
            w = self.c[base + k]
            out += [S16(w), S16(w >> 16)]
        return out + [S16(self.c[base + 4])]

    def _vec(self, n):
        if n == 3:
            return self.ir[1:4]
        return [self.v[2 * n], self.v[2 * n + 1], self.vz[n]]

    def _set(self, macs, sf, lm):
        lo = 0 if lm else -0x8000
        for i, m in enumerate(macs, 1):
            m >>= 12 * sf
            self.mac[i] = S32(m)
            self.ir[i] = max(lo, min(0x7FFF, m))

    def _push_colour(self):
        code = (self.d[6] >> 24) & 0xFF
        c = [max(0, min(255, self.mac[i] >> 4)) for i in (1, 2, 3)]
        self.rgb = self.rgb[1:] + [c[0] | c[1] << 8 | c[2] << 16 | code << 24]

    def _mv(self, m, v, t, sf, lm):
        """IR/MAC = (t << 12 + m * v) >> sf*12 with IR saturation."""
        self._set([(t[i] << 12) + m[3 * i] * v[0] + m[3 * i + 1] * v[1] + m[3 * i + 2] * v[2] for i in range(3)],
                  sf, lm)

    def _bk(self):
        return [S32(self.c[13]), S32(self.c[14]), S32(self.c[15])]

    def _fc(self):
        return [S32(self.c[21]), S32(self.c[22]), S32(self.c[23])]

    def _rgbc(self):
        w = self.d[6]
        return [w & 0xFF, w >> 8 & 0xFF, w >> 16 & 0xFF]

    def _colour_end(self, macs, sf, lm, depth_cue):
        """psx-spx colour tail: optional MAC + (FC - MAC) * IR0, then SAR sf*12, colour FIFO, IR = MAC."""
        if depth_cue:
            fc = self._fc()
            ir = [sat(((fc[i] << 12) - macs[i]) >> (12 * sf), -0x8000, 0x7FFF) for i in range(3)]
            macs = [ir[i] * self.ir[0] + macs[i] for i in range(3)]
        self._set(macs, sf, lm)
        self._push_colour()

    def _light(self, n, sf, lm):
        self._mv(self._matrix(1), self._vec(n), [0, 0, 0], sf, lm)

    def _bk_colour(self, sf, lm):
        self._mv(self._matrix(2), self.ir[1:4], self._bk(), sf, lm)

    def _rtp(self, n, sf, lm):
        v, r = self._vec(n), self.rot
        tr = [S32(self.c[5]), S32(self.c[6]), S32(self.c[7])]
        self._set([(tr[i] << 12) + r[3 * i] * v[0] + r[3 * i + 1] * v[1] + r[3 * i + 2] * v[2] for i in range(3)],
                  sf, lm)
        sz = max(0, min(0xFFFF, self.mac[3] if sf else self.mac[3] >> 12))
        self.d[16:20] = self.d[17:20] + [sz]
        h = self.c[26] & 0xFFFF
        if h < sz * 2:
            z = 16 - sz.bit_length()
            num, d = h << z, sz << z
            u = UNR[(d - 0x7FC0) >> 7] + 0x101
            d = (0x2000080 - d * u) >> 8
            d = (0x0000080 + d * u) >> 8
            q = min(0x1FFFF, (num * d + 0x8000) >> 16)
        else:
            q = 0x1FFFF
        sx = sat((q * self.ir[1] + S32(self.c[24])) >> 16, -0x400, 0x3FF)
        sy = sat((q * self.ir[2] + S32(self.c[25])) >> 16, -0x400, 0x3FF)
        self.d[12:15] = self.d[13:15] + [U32((sy << 16) | (sx & 0xFFFF))]
        self.mac[0] = S32(q * S16(self.c[27]) + S32(self.c[28]))
        self.ir[0] = sat(self.mac[0] >> 12, 0, 0x1000)

    # ---- commands
    def command(self, word):
        op, sf, lm = word & 0x3F, (word >> 19) & 1, (word >> 10) & 1
        if self.trace:
            self.log.append((word & 0x1FFFFFF, self.state()))
        ir0, ir1, ir2, ir3 = self.ir
        name = NAMES.get(op)
        if op == 0x3D:                                       # GPF
            self._set([ir0 * ir1, ir0 * ir2, ir0 * ir3], sf, lm)
            self._push_colour()
        elif op == 0x3E:                                     # GPL
            self._set([(self.mac[i] << (12 * sf)) + ir0 * x for i, x in ((1, ir1), (2, ir2), (3, ir3))], sf, lm)
            self._push_colour()
        elif op == 0x0C:                                     # OP (cross product with the rotation diagonal)
            d1, d2, d3 = self.rot[0], self.rot[4], self.rot[8]
            self._set([ir3 * d2 - ir2 * d3, ir1 * d3 - ir3 * d1, ir2 * d1 - ir1 * d2], sf, lm)
        elif op == 0x28:                                     # SQR
            self._set([ir1 * ir1, ir2 * ir2, ir3 * ir3], sf, lm)
        elif op == 0x01:                                     # RTPS (2026-11-18; psx-spx, UNR divide, FLAG not modelled)
            self._rtp(0, sf, lm)
        elif op == 0x30:                                     # RTPT: RTPS on V0, V1, V2 (IR0/MAC0 from V2)
            for n in range(3):
                self._rtp(n, sf, lm)
        elif op == 0x06:                                     # NCLIP
            p = [(S16(w), S16(w >> 16)) for w in self.d[12:15]]
            self.mac[0] = S32(p[0][0] * p[1][1] + p[1][0] * p[2][1] + p[2][0] * p[0][1]
                              - p[0][0] * p[2][1] - p[1][0] * p[0][1] - p[2][0] * p[1][1])
        elif op == 0x12:                                     # MVMVA
            mx, vn, cv = (word >> 17) & 3, (word >> 15) & 3, (word >> 13) & 3
            if mx == 3 or cv == 2:
                raise NotImplementedError(f'GTE MVMVA {word:08X} (garbage matrix / FC bug form) not modelled')
            t = ([S32(self.c[5]), S32(self.c[6]), S32(self.c[7])], self._bk(), None, [0, 0, 0])[cv]
            self._mv(self._matrix(mx), self._vec(vn), t, sf, lm)
        elif op in (0x2D, 0x2E):                             # AVSZ3 / AVSZ4
            sz = self.d[16:20]
            if op == 0x2D:
                self.mac[0] = S32(S16(self.c[29]) * (sz[1] + sz[2] + sz[3]))
            else:
                self.mac[0] = S32(S16(self.c[30]) * (sz[0] + sz[1] + sz[2] + sz[3]))
            self.d[7] = sat(self.mac[0] >> 12, 0, 0xFFFF)
        elif op in (0x1E, 0x20):                             # NCS / NCT
            for n in range(1 if op == 0x1E else 3):
                self._light(n, sf, lm)
                self._bk_colour(sf, lm)
                self._push_colour()
        elif op in (0x1B, 0x3F, 0x13, 0x16):                 # NCCS / NCCT / NCDS / NCDT
            for n in range(3 if op in (0x3F, 0x16) else 1):
                self._light(n, sf, lm)
                self._bk_colour(sf, lm)
                rgb = self._rgbc()
                self._colour_end([(rgb[i] * self.ir[i + 1]) << 4 for i in range(3)], sf, lm, op in (0x13, 0x16))
        elif op in (0x1C, 0x14):                             # CC / CDP
            self._bk_colour(sf, lm)
            rgb = self._rgbc()
            self._colour_end([(rgb[i] * self.ir[i + 1]) << 4 for i in range(3)], sf, lm, op == 0x14)
        elif op == 0x29:                                     # DCPL
            rgb = self._rgbc()
            self._colour_end([(rgb[i] * self.ir[i + 1]) << 4 for i in range(3)], sf, lm, True)
        elif op == 0x10:                                     # DPCS
            rgb = self._rgbc()
            self._colour_end([rgb[i] << 16 for i in range(3)], sf, lm, True)
        elif op == 0x2A:                                     # DPCT: DPCS on RGB0 three times
            for _ in range(3):
                w = self.rgb[0]
                self._colour_end([(w >> (8 * i) & 0xFF) << 16 for i in range(3)], sf, lm, True)
        elif op == 0x11:                                     # INTPL
            self._colour_end([self.ir[i + 1] << 12 for i in range(3)], sf, lm, True)
        else:
            raise NotImplementedError(f'GTE command {word:08X} not modelled')
        self.ops.append((name, sf, lm))

    def state(self):
        return (tuple(self.v), tuple(self.vz), tuple(self.ir), tuple(self.mac), self.lzcs, tuple(self.rot),
                tuple(self.rgb), tuple(self.d), tuple(self.c))

    # ---- unicorn
    def attach(self, m, lo, hi, sites=None, delay_slots=()):
        """m: a test Machine (m.u unicorn, m.reg, m.r, m.w) or a unicorn Uc. Executes COP2 instructions in [lo, hi)
        (or only at `sites`, the addresses of the COP2 instructions there; see cop2_sites). A COP2 instruction in
        `delay_slots` runs from a hook on its branch (2026-11-27): the branch condition is read first (from the
        registers before the slot, as the R3000 does), then the slot's COP2 instruction, then the PC goes to the
        target (taken) or past the slot; jal / jalr / bltzal / bgezal write the link register. Branch-likely forms
        run the slot only when taken."""
        from unicorn import UC_HOOK_CODE
        import unicorn.mips_const as R
        names = ('ZERO AT V0 V1 A0 A1 A2 A3 T0 T1 T2 T3 T4 T5 T6 T7 S0 S1 S2 S3 S4 S5 S6 S7 T8 T9 K0 K1 GP SP FP RA'
                 .split())
        if hasattr(m, 'u'):
            uc, rd, wr = m.u, m.r, m.w
            reg = m.reg
        else:
            uc = m
            rd = lambda a, n: bytes(uc.mem_read(a & 0x1FFFFFFF if a >= 0x80000000 else a, n))
            wr = lambda a, b: uc.mem_write(a & 0x1FFFFFFF if a >= 0x80000000 else a, bytes(b))

            def reg(name, v=None):
                r = getattr(R, f'UC_MIPS_REG_{name}')
                if v is None:
                    return uc.reg_read(r)
                uc.reg_write(r, v & 0xFFFFFFFF)

        def gpr(i, v=None):
            if v is None:
                return 0 if i == 0 else reg(names[i])
            if i:
                reg(names[i], v)

        def run(w, address):
            """Execute COP2 word w (at address); False if it is not a COP2 instruction."""
            op = w >> 26
            if op == 0x12:
                rs, rt, rd_ = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
                if rs & 0x10:
                    self.command(w & 0x1FFFFFF)
                elif rs == 0:
                    gpr(rt, self.mfc2(rd_))
                elif rs == 2:
                    gpr(rt, self.cfc2(rd_))
                elif rs == 4:
                    self.mtc2(rd_, gpr(rt))
                elif rs == 6:
                    self.ctc2(rd_, gpr(rt))
                else:
                    raise NotImplementedError(f'{address:08X}: cop2 {w:08X}')
            elif op in (0x32, 0x3A):
                rs, rt = (w >> 21) & 31, (w >> 16) & 31
                a = U32(gpr(rs) + S16(w))
                if op == 0x32:
                    self.mtc2(rt, struct.unpack('<I', rd(a, 4))[0])
                else:
                    wr(a, struct.pack('<I', self.mfc2(rt)))
            else:
                return False
            return True

        def hook(u, address, size, _):
            # A listed delay slot runs from its branch's hook, which then moves the PC past it. Reaching it here
            # means control jumped to it: the word after a branch is also the first instruction of the next
            # routine (libgte's SetGeomScreen at 8004609C starts with ctc2 after the previous `jr ra`), so run it.
            if run(struct.unpack('<I', rd(address, 4))[0], address):
                u.reg_write(R.UC_MIPS_REG_PC, address + 4)

        def branch(u, b, size, _):
            w = struct.unpack('<I', rd(b, 4))[0]
            op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            x, y = S32(gpr(rs)), S32(gpr(rt))
            rel = U32(b + 4 + (S16(w) << 2))
            link, likely = None, False
            if op == 0 and (w & 0x3F) in (8, 9):                       # jr / jalr
                taken, target = True, gpr(rs)
                link = (w >> 11) & 31 if w & 0x3F == 9 else None
            elif op in (2, 3):                                          # j / jal
                taken, target = True, ((b + 4) & 0xF0000000) | (w & 0x3FFFFFF) << 2
                link = 31 if op == 3 else None
            elif op in (4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):           # beq bne blez bgtz (+ likely)
                likely, k = op >= 0x14, op & 3
                taken = (x == y, x != y, x <= 0, x > 0)[k]
                target = rel
            elif op == 1:                                               # REGIMM: bltz bgez bltzal bgezal (+ likely)
                k = rt & 0x1F
                if k not in (0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13):
                    raise NotImplementedError(f'{b:08X}: branch {w:08X} before a COP2 delay slot')
                taken = (x < 0) if not k & 1 else (x >= 0)
                likely, target = bool(k & 2), rel
                link = 31 if k & 0x10 else None
            else:
                raise NotImplementedError(f'{b:08X}: {w:08X} before a COP2 delay slot is not a branch')
            if not likely or taken:
                if not run(struct.unpack('<I', rd(b + 4, 4))[0], b + 4):
                    raise NotImplementedError(f'{b + 4:08X}: listed delay slot holds no COP2 instruction')
            if link is not None:
                gpr(link, b + 8)
            u.reg_write(R.UC_MIPS_REG_PC, U32(target) if taken else b + 8)
        for d in delay_slots:
            if lo <= d < hi or sites is None:
                uc.hook_add(UC_HOOK_CODE, branch, begin=d - 4, end=d - 4)
        if sites is None:
            uc.hook_add(UC_HOOK_CODE, hook, begin=lo, end=hi - 1)
        else:
            for a in sites:
                if lo <= a < hi:
                    uc.hook_add(UC_HOOK_CODE, hook, begin=a, end=a)


def is_cop2(w):
    return w >> 26 in (0x12, 0x32, 0x3A)


def cop2_sites(image, base, lo, hi, delay_slots=None):
    """Addresses of the COP2 instructions in [lo, hi) of `image` (bytes loaded at `base`). One that follows a branch
    or jump word goes into `delay_slots` (a set) when given (data words may look like either), else raises."""
    out = []
    prev = 0
    for a in range(lo, hi, 4):
        w = struct.unpack_from('<I', image, a - base)[0]
        if is_cop2(w):
            op = prev >> 26
            branch = op in (1, 2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or (op == 0 and (prev & 0x3F) in (8, 9))
            if branch and delay_slots is not None:
                delay_slots.add(a)
            elif branch:
                raise NotImplementedError(f'{a:08X}: COP2 instruction {w:08X} in a branch delay slot')
            out.append(a)
        prev = w
    return out
