"""Differential harness: the retail C of the ranking screen (src/title_retail/ranking.c) against BUST2.BIN row 2.

The C is compiled with the retail compiler and linked at 80180000 (its own copies of the 19 routines; every other
name keeps its retail address), and the untouched retail overlay runs beside it in a second Unicorn machine. Resident
routines are stubs that log their arguments; the libgpu ones also write what the real ones write, so the finished GPU
packets are compared as bytes. After each case the call logs and all RAM below the stack must be equal.

Usage: python tools/ranking_diff.py        (needs `python tools/bag2_decomp.py report title_retail` inputs: a split)
"""
import random
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import bag2_decomp as D  # noqa: E402

BASE, BLOB, STACK_LO, STACK, RETURN = 0x8008F6C0, 0x80180000, 0x801FF000, 0x801FFE00, 0x80000100
SAVE, WORK, PRIMS, OT = 0x8004F650, 0x801919F8, 0x80120000, 0x80110000


def addresses():
    """name -> retail address, from the split."""
    found = {}
    for name in ('symbol_addrs.txt', *D.EXTERNAL_FILES):
        text = (D.work('title_retail') / name).read_text(encoding='utf-8')
        for m in re.finditer(r'^(\w+) = (0x[0-9A-Fa-f]+);', text, re.M):
            found.setdefault(m.group(1), int(m.group(2), 16))
    return found


def build(symbols):
    """(blob, {routine: address in the blob})"""
    tools = D.toolchain()
    with tempfile.TemporaryDirectory(prefix='ranking_diff_') as tmp:
        tmp = Path(tmp)
        obj, elf, image, script = tmp / 'r.o', tmp / 'r.elf', tmp / 'r.bin', tmp / 'r.ld'
        D.compile_psyq(ROOT / 'src/title_retail/ranking.c', obj, [ROOT / 'include', ROOT / 'src/title_retail'], [],
                     function_sections=True)
        listing = subprocess.run([str(tools['nm']), '--defined-only', str(obj)], capture_output=True, text=True,
                                 check=True).stdout
        own = {line.split()[-1] for line in listing.splitlines()}
        script.write_text('\n'.join(f'{n} = 0x{a:X};' for n, a in symbols.items() if n not in own) +
                          f'\nSECTIONS {{ .all 0x{BLOB:X} : {{ *(.text .text.* .rodata .rodata.* .data .bss) }} '
                          '/DISCARD/ : { *(*) } }\n', encoding='utf-8')
        subprocess.run([str(tools['ld']), '-EL', '-nostdlib', '-T', str(script), str(obj), '-o', str(elf)], check=True)
        subprocess.run([str(tools['objcopy']), '-O', 'binary', str(elf), str(image)], check=True)
        listing = subprocess.run([str(tools['nm']), str(elf)], capture_output=True, text=True, check=True).stdout
        placed = {p[2]: int(p[0], 16) & 0xFFFFFFFF for p in map(str.split, listing.splitlines()) if len(p) == 3}
        return image.read_bytes(), {n: placed[n] for n in own if n in placed and n in symbols}


# routine -> number of logged arguments (the first four in registers, the rest on the stack)
STUBS = {'Archive_LoadEntry': 2, 'Archive_Valid': 1, 'Archive_GetChild': 2, 'Sound_OpenBank': 2, 'Sound_CloseBank': 1,
         'Tim_UploadTable': 3, 'Frame_Begin': 0, 'Frame_End': 0, 'Sound_Reset': 0, 'Sfx_StopAll': 0,
         'Sound_SetReverbDepth': 2, 'Sound_SetMix': 3, 'Display_Reset': 0, 'Display_SetSize': 2, 'Sfx_Play': 4,
         'strlen': 1, 'SetSprt': 1, 'SetSemiTrans': 2, 'SetDrawTPage': 4}


class Machine:
    def __init__(self, overlay, blob, symbols):
        import unicorn as U
        import unicorn.mips_const as M
        self.M = M
        self.uc = U.Uc(U.UC_ARCH_MIPS, U.UC_MODE_MIPS32 + U.UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(0, 0x200000)
        self.put(BASE, overlay)
        self.put(BLOB, blob)
        self.log, self.stubs = [], {symbols[n]: (n, k) for n, k in STUBS.items()}
        for address in self.stubs:
            self.put(address, struct.pack('<II', 0x03E00008, 0))
            self.uc.hook_add(U.UC_HOOK_CODE, self.stub, begin=address, end=address)

    def put(self, address, data):
        self.uc.mem_write(address & 0x1FFFFFFF, bytes(data))

    def get(self, address, size):
        return bytes(self.uc.mem_read(address & 0x1FFFFFFF, size))

    def stub(self, uc, address, _size, _user):
        M, (name, count) = self.M, self.stubs[address]
        a = [uc.reg_read(r) & 0xFFFFFFFF for r in (M.UC_MIPS_REG_A0, M.UC_MIPS_REG_A1, M.UC_MIPS_REG_A2,
                                                   M.UC_MIPS_REG_A3)]
        result = 0
        if name == 'strlen':
            text = self.get(a[0], 16).split(b'\0')[0]
            result = len(text)
            a[0] = text                                   # a stack buffer: its place may differ, its text may not
        elif name == 'Archive_Valid':
            self.tries -= 1
            result = int(self.tries <= 0)
        elif name == 'Archive_GetChild':
            self.put(a[2], struct.pack('<I', 0x800B1234))
        elif name == 'Sound_OpenBank':
            result = 5
        elif name == 'SetSprt':
            self.put(a[0] + 3, b'\4')
            self.put(a[0] + 7, b'\x64')
        elif name == 'SetSemiTrans':
            code = self.get(a[0] + 7, 1)[0]
            self.put(a[0] + 7, bytes([code | 2 if a[1] else code & ~2]))
        elif name == 'SetDrawTPage':
            self.put(a[0] + 3, b'\1')
            self.put(a[0] + 4, struct.pack('<I', 0xE1000000 | (a[1] and 0x400) | (a[2] and 0x200) | a[3] & 0x9FF))
        self.log.append((name, *a[:count]))
        uc.reg_write(M.UC_MIPS_REG_V0, result)

    def call(self, address, args):
        M = self.M
        self.put(STACK_LO, b'\xCC' * 0x1000)
        for r, v in zip((M.UC_MIPS_REG_A0, M.UC_MIPS_REG_A1, M.UC_MIPS_REG_A2, M.UC_MIPS_REG_A3), args):
            self.uc.reg_write(r, v & 0xFFFFFFFF)
        for k, v in enumerate(args[4:]):
            self.put(STACK + 16 + 4 * k, struct.pack('<I', v & 0xFFFFFFFF))
        self.uc.reg_write(M.UC_MIPS_REG_SP, STACK)
        self.uc.reg_write(M.UC_MIPS_REG_RA, RETURN)
        self.uc.reg_write(M.UC_MIPS_REG_V0, 0)
        self.uc.emu_start(address, RETURN, count=400000)
        if self.uc.reg_read(M.UC_MIPS_REG_PC) & 0xFFFFFFFF != RETURN:
            raise RuntimeError('did not return')
        return self.uc.reg_read(M.UC_MIPS_REG_V0) & 0xFFFFFFFF


def state(rng, symbols):
    """One random but legal state of the screen: [(address, bytes)]"""
    out = []
    put = lambda name, fmt, *v: out.append((symbols[name], struct.pack('<' + fmt, *v)))
    letters = b'ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]   '
    for base in (SAVE, WORK):
        block = bytearray(rng.randbytes(0x84))
        scores = sorted((rng.choice((0, 7, 10, rng.randrange(9999999))) for _ in range(6)), reverse=True)
        for i in range(6):
            block[0x38 + 12 * i:0x44 + 12 * i] = bytes(rng.choice(letters) for _ in range(3)) + b'   ' + \
                bytes((rng.randrange(18), rng.randrange(3))) + struct.pack('<I', scores[i])
        out.append((base, bytes(block)))
    for i in range(6):                                    # what Tim_UploadTable leaves in the sprite records
        record = symbols['g_RankingSprites'] + 48 * i
        out.append((record + 14, struct.pack('<BBHHHH', rng.randrange(0, 60, 2), rng.randrange(60), rng.randrange(256),
                                             rng.randrange(256), rng.randrange(0x7000), rng.randrange(0x200))))
    put('g_RankingPhase', 'B', rng.randrange(6))
    put('g_RankingStep', 'B', rng.randrange(6))
    put('g_EntryColumn', 'h', rng.randrange(3))
    put('g_EntryLetter', 'h', rng.choice((0, 5, 28, 29, 30)))
    put('g_RankingTimer', 'H', rng.choice((0, 1, 2, 3, 4, rng.randrange(2000))))
    put('g_RankingSlide', 'h', rng.randrange(-20, 0x141))
    put('g_RankingBounce', 'h', rng.randrange(-24, 14))
    put('g_EntryRank', 'h', rng.randrange(6))
    put('g_RankingHold', 'h', rng.randrange(-3, 500))
    put('g_EntryBlink', 'h', rng.choice((0, 29, 30, 60)))
    put('g_EntryDone', 'B', rng.randrange(3))
    put('g_EntryFade', 'h', rng.choice((0, 0x400, 0x7C0, 0x800)))
    put('g_EntryRepeat', 'ii', rng.randrange(12), rng.randrange(12))
    put('g_RankingBank', 'B', 9)
    side = rng.randrange(2)
    put('g_ActiveSide', 'b', side)
    pads = [rng.choice((0, 0x10, 0x40, 0x800, 0x2000, 0x8000, rng.randrange(65536))) for _ in range(4)]
    put('g_Pad', '8H', pads[0], pads[1], 0, 0, pads[2], pads[3], 0, 0)
    put('g_PlayerCharacter', 'ii', rng.randrange(18), rng.randrange(18))
    put('g_PlayerCommandMode', 'BB', rng.randrange(3), rng.randrange(3))
    put('g_TotalScore', 'I', rng.choice((0, 50, rng.randrange(9999999))))
    put('g_FrameStep', 'i', rng.randrange(1, 5))
    put('g_PrimNext', 'I', PRIMS)
    put('g_OrderingTableTop', 'I', OT)
    put('g_OrderingTable', 'I', OT + 0x100)
    out.append((OT, struct.pack('<I', 0x03ABCDEF)))
    out.append((OT + 0x100, struct.pack('<I', 0x00123456)))
    out.append((STACK_LO - 0x100, rng.choice((b'ABC', b'A Z', b'ae ', b'[\\]e', b'')) + b'\0\0'))
    return out


def arguments(name, rng):
    colour = [rng.randrange(256) for _ in range(3)]
    s16 = lambda: rng.randrange(-300, 600)
    return {'Ranking_DrawTable': [rng.choice((99, *range(6))), rng.choice((0, 0x61, 0x65)), rng.randrange(2)],
            'Ranking_SlideIn': [rng.randrange(2)], 'Ranking_SlideBounce': [rng.randrange(2)],
            'Ranking_SlideStep': [*rng.choice(((0x140, 0x6B), (0xB0, 0))), rng.randrange(2)],
            'Ranking_DrawHeading': [s16(), s16(), s16(), s16()],
            'NameEntry_LetterAt': [rng.randrange(31)], 'NameEntry_IndexOf': [rng.randrange(256)],
            'NameEntry_PickEnd': [STACK_LO - 0x40],
            'Ranking_DrawText': [*colour, s16(), s16(), 0, rng.randrange(3), 0, STACK_LO - 0x100],
            'Ranking_DrawNumber': [*colour, s16(), s16(), 0, rng.randrange(3), 0, rng.choice((0, 9, 10, 1234567,
                                                                                         rng.randrange(9999999)))],
            }.get(name, [])


# routines whose result is used: (mask)
RESULTS = {'NameEntry_InsertRecord': 0xFFFFFFFF, 'NameEntry_LetterAt': 0xFF, 'NameEntry_IndexOf': 0xFF,
           'Ranking_DrawText': 0xFFFFFFFF}


def main(cases=200):
    symbols = addresses()
    overlay = (D.work('title_retail') / 'baserom.bin').read_bytes()
    blob, ours = build(symbols)
    if BLOB + len(blob) > WORK:
        raise SystemExit('the C blob reaches the overlay BSS')
    exe = D.project_file('extracted/USA/SLUS_011.59').read_bytes()[0x800:]
    failed = 0
    for name in sorted(ours, key=symbols.get):
        rng, bad, ran, reached = random.Random(name), None, 0, set()
        for case in range(cases):
            setup, args, tries = state(rng, symbols), arguments(name, rng), rng.randrange(1, 4)
            seen = []
            for address in (symbols[name], ours[name]):
                m = Machine(overlay, blob, symbols)
                m.tries = tries
                m.put(symbols['g_SinTable'], exe[symbols['g_SinTable'] - 0x80010000:][:0x2000])
                for at, data in setup:
                    m.put(at, data)
                value = m.call(address, args)
                # the C lives in the blob's range in both machines, so all RAM below the stack is comparable
                seen.append((value & RESULTS.get(name, 0), m.log, m.get(0x80000000, STACK_LO - 0x80000000)))
            ran += 1
            reached.add(len(seen[0][1]))
            if seen[0] != seen[1]:
                at = next((i for i, (x, y) in enumerate(zip(seen[0][2], seen[1][2])) if x != y), None)
                calls = next(((x, y) for x, y in zip(seen[0][1], seen[1][1]) if x != y), None)
                bad = f'case {case} args {args}: result {seen[0][0]:X}/{seen[1][0]:X}, ' \
                      f'RAM {at and hex(0x80000000 + at)}, call {calls}, {len(seen[0][1])}/{len(seen[1][1])} calls'
                break
        failed += bad is not None
        print(f'{"FAIL" if bad else "PASS"}  {name:24} {ran} cases, {len(reached)} different call counts'
              + (f'\n      {bad}' if bad else ''), flush=True)
    print(f'{len(ours) - failed}/{len(ours)} routines equal to retail')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(*map(int, sys.argv[1:2])))
