"""GTE model with the FLAG register for perspective transforms (2026-11-25, vanilla render decompilation).

Extends tools/gte_model.py (whose behaviour is unchanged) with what the stage-render path reads:
  RTPS / RTPT  with FLAG bits 30..12 per psx-spx (MAC1-3 44-bit overflow, IR1-3 saturation, SZ3 saturation, divide
               overflow, MAC0 overflow, SX2/SY2 saturation, IR0 saturation) and bit 31 = OR of bits 30..23, 18..13;
               the SXY/SZ FIFOs (SXYP mirrors SXY2), IR0 from DQA/DQB after the last vertex only.
  NCLIP        MAC0 = SX0*SY1 + SX1*SY2 + SX2*SY0 - SX0*SY2 - SX1*SY0 - SX2*SY1 (FLAG 16/15).
  cfc2 31      returns FLAG.
Both retail bytes and the Python reconstruction run on this one model, so the comparison is exact by construction;
its agreement with hardware is checked separately against the live GTE in the retail DuckStation run (TRACE.md).
"""
from gte_model import GTE, S16, S32, U32, UNR

E_MASK = 0x7F87E000          # bits 30..23 and 18..13 feed FLAG bit 31


def unr_divide(h, sz):
    """H/SZ as the GTE computes it (17-bit result); returns (q, overflow)."""
    if h < sz * 2:
        z = 16 - sz.bit_length()
        n, d = h << z, sz << z
        u = UNR[(d - 0x7FC0) >> 7] + 0x101
        d = (0x2000080 - d * u) >> 8
        d = (0x0000080 + d * u) >> 8
        q = (n * d + 0x8000) >> 16
        return (0x1FFFF, True) if q > 0x1FFFF else (q, False)
    return 0x1FFFF, True


class GTEFlag(GTE):
    def __init__(self, seed_words=None):
        self.flag = 0
        super().__init__(seed_words)

    def cfc2(self, r):
        if r == 31:
            f = self.flag & 0x7FFFF000
            return U32(f | (0x80000000 if f & E_MASK else 0))
        return super().cfc2(r)

    def ctc2(self, r, w):
        if r == 31:
            self.flag = U32(w) & 0x7FFFF000
            return
        super().ctc2(r, w)

    def mfc2(self, r):
        if r == 15:
            return self.d[14]
        return super().mfc2(r)

    def mtc2(self, r, w):
        if r == 15:                      # SXYP write pushes the FIFO
            self.d[12:15] = self.d[13:15] + [U32(w)]
            return
        super().mtc2(r, w)

    # ---- one perspective transform (vertex k of RTPT, or RTPS)
    def _rtp(self, vx, vy, vz, sf, lm, last):
        r = self.rot
        tr = [S32(self.c[5]), S32(self.c[6]), S32(self.c[7])]
        lo = 0 if lm else -0x8000
        macs = []
        for i in range(3):
            m = (tr[i] << 12) + r[3 * i] * vx + r[3 * i + 1] * vy + r[3 * i + 2] * vz
            if m > 0x7FFFFFFFFFF:
                self.flag |= 1 << (30 - i)
            elif m < -0x80000000000:
                self.flag |= 1 << (27 - i)
            macs.append(m)
        for i in range(3):
            v = macs[i] >> (12 * sf)
            self.mac[i + 1] = S32(v)
            ir = max(lo, min(0x7FFF, v))
            if i < 2:
                if ir != v:
                    self.flag |= 1 << (24 - i)
            else:
                # IR3 flag quirk: with sf=0 the flag tests MAC3 >> 12, the saturation uses MAC3 (psx-spx)
                t = v if sf else macs[2] >> 12
                if not (-0x8000 <= t <= 0x7FFF):
                    self.flag |= 1 << 22
            self.ir[i + 1] = ir
        z = macs[2] >> 12
        sz = max(0, min(0xFFFF, z))
        if sz != z:
            self.flag |= 1 << 18
        self.d[16:20] = self.d[17:20] + [sz]
        h = self.c[26] & 0xFFFF
        q, ovf = unr_divide(h, sz)
        if ovf:
            self.flag |= 1 << 17

        def mac0(v):
            if v > 0x7FFFFFFF:
                self.flag |= 1 << 16
            elif v < -0x80000000:
                self.flag |= 1 << 15
            return v
        # SX2/SY2 come from the FULL-width product, not the 32-bit MAC0 (DuckStation gte.cpp RTPS: s64 Sx, then
        # Sx >> 16 saturated). Matters only when MAC0 overflows (origins behind / very near the camera): a 32-bit
        # truncation flips the clamp sign. Found by the live retail trace (frames 60/90 of run1). Real hardware not
        # checked for this case.
        sx = mac0(q * self.ir[1] + S32(self.c[24])) >> 16
        sy = mac0(q * self.ir[2] + S32(self.c[25])) >> 16
        if not -0x400 <= sx <= 0x3FF:
            self.flag |= 1 << 14
            sx = max(-0x400, min(0x3FF, sx))
        if not -0x400 <= sy <= 0x3FF:
            self.flag |= 1 << 13
            sy = max(-0x400, min(0x3FF, sy))
        self.d[12:15] = self.d[13:15] + [U32((sy << 16) | (sx & 0xFFFF))]
        if last:
            self.mac[0] = S32(mac0(q * S16(self.c[27]) + S32(self.c[28])))
            ir0 = self.mac[0] >> 12
            self.ir[0] = max(0, min(0x1000, ir0))
            if self.ir[0] != ir0:
                self.flag |= 1 << 12

    # ---- lighting (2026-11-26, Mesh_LightNormals): NCDS/NCDT, MVMVA, SQR, CDP per psx-spx, FLAG bits for IR/colour
    def _mat(self, base):
        if base == 0:
            r = self.rot
            return [r[0:3], r[3:6], r[6:9]]
        w = [U32(self.c[base + i]) for i in range(5)]
        v = [S16(w[0]), S16(w[0] >> 16), S16(w[1]), S16(w[1] >> 16), S16(w[2]), S16(w[2] >> 16), S16(w[3]),
             S16(w[3] >> 16), S16(w[4])]
        return [v[0:3], v[3:6], v[6:9]]

    def _macir(self, vals, sf, lm):
        lo = 0 if lm else -0x8000
        for i, m in enumerate(vals, 1):
            m >>= 12 * sf
            self.mac[i] = S32(m)
            ir = max(lo, min(0x7FFF, m))
            if ir != m:
                self.flag |= 1 << (25 - i)
            self.ir[i] = ir

    def _light_colour(self, sf, lm, depth_cue):
        """BK + LCM*IR, then the material colour, then (depth_cue) the far-colour blend by IR0; push the FIFO."""
        bk = [S32(self.c[13]), S32(self.c[14]), S32(self.c[15])]
        lcm = self._mat(16)
        ir = self.ir[1:4]
        self._macir([(bk[i] << 12) + sum(lcm[i][j] * ir[j] for j in range(3)) for i in range(3)], sf, lm)
        rgbc = U32(self.d[6])
        col = [rgbc & 0xFF, (rgbc >> 8) & 0xFF, (rgbc >> 16) & 0xFF]
        macs = [(col[i] * self.ir[i + 1]) << 4 for i in range(3)]
        if depth_cue:
            fc = [S32(self.c[21]), S32(self.c[22]), S32(self.c[23])]
            ir_t = []
            for i in range(3):
                t = ((fc[i] << 12) - macs[i]) >> (12 * sf)
                ir_t.append(max(-0x8000, min(0x7FFF, t)))
            macs = [ir_t[i] * self.ir[0] + macs[i] for i in range(3)]
        self._macir(macs, sf, lm)
        code = (rgbc >> 24) & 0xFF
        c = []
        for i in (1, 2, 3):
            v = self.mac[i] >> 4
            if not 0 <= v <= 255:
                self.flag |= 1 << (22 - i)
            c.append(max(0, min(255, v)))
        self.rgb = self.rgb[1:] + [c[0] | c[1] << 8 | c[2] << 16 | code << 24]

    def _ncd(self, k, sf, lm):
        llm = self._mat(8)
        v = (self.v[2 * k], self.v[2 * k + 1], self.vz[k])
        self._macir([sum(llm[i][j] * v[j] for j in range(3)) for i in range(3)], sf, lm)
        self._light_colour(sf, lm, True)

    def command(self, word):
        op, sf, lm = word & 0x3F, (word >> 19) & 1, (word >> 10) & 1
        if op in (0x13, 0x16, 0x12, 0x28, 0x14):
            self.flag = 0
            if op == 0x13:
                self._ncd(0, sf, lm); name = 'NCDS'
            elif op == 0x16:
                for k in range(3):
                    self._ncd(k, sf, lm)
                name = 'NCDT'
            elif op == 0x12:
                mx, vv, cv = (word >> 17) & 3, (word >> 15) & 3, (word >> 13) & 3
                m = self._mat({0: 0, 1: 8, 2: 16}[mx]) if mx < 3 else None
                if m is None or vv == 3 or cv == 2:
                    raise NotImplementedError(f'MVMVA {word:08X} not modelled')
                vec = (self.v[2 * vv], self.v[2 * vv + 1], self.vz[vv])
                tr = [0, 0, 0] if cv == 3 else [S32(self.c[{0: 5, 1: 13}[cv] + i]) for i in range(3)]
                self._macir([(tr[i] << 12) + sum(m[i][j] * vec[j] for j in range(3)) for i in range(3)], sf, lm)
                name = 'MVMVA'
            elif op == 0x28:
                self._macir([self.ir[i] * self.ir[i] for i in (1, 2, 3)], sf, lm); name = 'SQR'
            else:
                self._light_colour(sf, lm, True); name = 'CDP'
            self.ops.append((name, sf, lm))
            return
        if op == 0x01:
            self.flag = 0
            self._rtp(self.v[0], self.v[1], self.vz[0], sf, lm, True)
            self.ops.append(('RTPS', sf, lm))
        elif op == 0x30:
            self.flag = 0
            for k in range(3):
                self._rtp(self.v[2 * k], self.v[2 * k + 1], self.vz[k], sf, lm, k == 2)
            self.ops.append(('RTPT', sf, lm))
        elif op == 0x06:
            self.flag = 0
            xy = [(S16(w), S16(w >> 16)) for w in self.d[12:15]]
            (x0, y0), (x1, y1), (x2, y2) = xy
            v = x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1
            if v > 0x7FFFFFFF:
                self.flag |= 1 << 16
            elif v < -0x80000000:
                self.flag |= 1 << 15
            self.mac[0] = S32(v)
            self.ops.append(('NCLIP', sf, lm))
        else:
            self.flag = 0
            super().command(word)

    def rtps(self, vx, vy, vz):
        """Python-side RTPS for reconstruction models: returns (sx, sy, sz3, flag_word)."""
        self.v[0], self.v[1], self.vz[0] = S16(vx), S16(vy), S16(vz)
        self.command(0x4A180001)
        w = self.d[14]
        return S16(w), S16(w >> 16), self.d[19], self.cfc2(31)
