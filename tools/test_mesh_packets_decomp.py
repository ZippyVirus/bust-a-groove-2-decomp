"""Differential test: readable Mesh_BuildPackets C against the retail MIPS.

Compiles src/main_executable_retail/mesh_packets.c with the bundled psn00bsdk gcc, loads it next to the retail
SLUS_011.59 in unicorn, and runs the original (8001FF34) and the readable routine on the same random meshes (every
primitive type, counts -1..3), with the retail libgpu setters running for real. The returned cursor and all RAM
below the stack must match.

python tools/test_mesh_packets_decomp.py
"""
import random, struct, subprocess, tempfile, unittest
from pathlib import Path
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_LITTLE_ENDIAN
import unicorn.mips_const as R

from bag2_decomp import project_file, toolchain

ROOT = Path(__file__).resolve().parents[1]
EXE = project_file('extracted/USA/SLUS_011.59')
SRC = ROOT / 'src/main_executable_retail/mesh_packets.c'
TOOLS = toolchain()
RETAIL = 0x8001FF34
BLOB = 0x80180000
RET = 0x80010000
SP = 0x801FF000
STACK_LO = 0x1F0000
CALLS = dict(SetPolyF3=0x8004ADCC, SetPolyFT3=0x8004ADEC, SetPolyG3=0x8004AE0C, SetPolyGT3=0x8004AE2C,
             SetPolyF4=0x8004AE4C, SetPolyFT4=0x8004AE6C, SetPolyG4=0x8004AE8C, SetPolyGT4=0x8004AEAC,
             SetSemiTrans=0x8004AD9C, AddPrim=0x8004AD5C, GetTPage=0x8004ACFC, SetDrawTPage=0x8004AF6C,
             Memcpy_Fast=0x8001F038)
MESH, LISTS, TEX, PKT = 0x80100000, 0x80110000, 0x80150000, 0x80160000


def build():
    with tempfile.TemporaryDirectory(prefix='meshpackets_') as directory:
        out = Path(directory)
        elf = out / 'm.elf'
        subprocess.run([str(TOOLS['gcc']), '-O2', '-G0', '-march=r3000', '-mabi=32', '-EL', '-msoft-float',
                        '-mno-abicalls', '-fno-pic', '-ffreestanding', '-fno-builtin', '-nostdlib', '-std=gnu99',
                        '-w', f'-Wl,-Ttext=0x{BLOB:08X}', '-Wl,-e,0',
                        *[f'-Wl,--defsym={name}=0x{address:08X}' for name, address in CALLS.items()],
                        '-o', str(elf), str(SRC)], check=True)
        subprocess.run([str(TOOLS['objcopy']), '-O', 'binary', '-j', '.text', str(elf), str(out / 'm.bin')], check=True)
        entry = next(int(line.split()[0], 16) & 0xFFFFFFFF for line in subprocess.run(
            [str(TOOLS['nm']), str(elf)], check=True, capture_output=True, text=True).stdout.splitlines()
            if line.endswith(' Mesh_BuildPackets'))
        return (out / 'm.bin').read_bytes(), entry


def state(rng):
    """(address, bytes) writes: one mesh with every primitive list, its texture slots and a dirty packet area."""
    noise = lambda n: rng.getrandbits(8 * n).to_bytes(n, 'little')
    mem = [(MESH, noise(0x120)), (TEX, noise(0x30 * 32)), (PKT - 64, noise(0x4000))]
    only = rng.randrange(32) if rng.random() < .25 else None
    for k in range(32):
        n = rng.choice([0, 0, 1, 1, 2, 3, 0xFFFF]) if only is None else (rng.randrange(1, 4) if k == only else 0)
        records = LISTS + 0x100 * k
        mem += [(MESH + 0xAC + 2 * k, struct.pack('<H', n)), (MESH + 0x14 + 4 * k, struct.pack('<I', records)),
                (records, noise(0x80))]
    return mem


class MeshPacketsDifferential(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.blob, cls.entry = build()
        exe = EXE.read_bytes()
        t_addr, t_size = struct.unpack_from('<II', exe, 0x18)
        assert t_addr == 0x80010000
        cls.exe = exe[0x800:0x800 + t_size]

    def run_one(self, entry, mem):
        uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        uc.mem_map(0, 0x200000)
        for address, data in [(0x80010000, self.exe), (BLOB, self.blob), *mem]:
            uc.mem_write(address & 0x1FFFFF, data)
        for register, value in zip((R.UC_MIPS_REG_A0, R.UC_MIPS_REG_A1, R.UC_MIPS_REG_A2, R.UC_MIPS_REG_SP,
                                    R.UC_MIPS_REG_RA), (MESH, TEX, PKT, SP, RET)):
            uc.reg_write(register, value)
        uc.emu_start(entry, RET, count=1_000_000)
        self.assertEqual(uc.reg_read(R.UC_MIPS_REG_PC), RET)
        ram = bytearray(uc.mem_read(0, STACK_LO))
        ram[BLOB & 0x1FFFFF:(BLOB & 0x1FFFFF) + len(self.blob)] = bytes(len(self.blob))
        return uc.reg_read(R.UC_MIPS_REG_V0), bytes(ram)

    def test_random_meshes(self):
        rng = random.Random(0x8001FF34)
        for case in range(1000):
            mem = state(rng)
            retail, readable = self.run_one(RETAIL, mem), self.run_one(self.entry, mem)
            self.assertEqual(retail[0], readable[0], f'case {case}: returned cursor')
            self.assertEqual(retail[1], readable[1], f'case {case}: memory')


if __name__ == '__main__':
    unittest.main()
