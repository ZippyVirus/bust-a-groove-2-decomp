"""main_exe_diff units: the stage's objects and the calls into its overlay (src/main_executable_retail/stage_objects.c).

Retail reconstruction of Stage_SetRigMatrix 8002F0BC, Stage_ResetObjectMatrices 8002F0E8, Stage_RunUpdate 8002F1A8, Stage_CopyClipLengths
800316EC, Stage_ResetObjects 80031C1C and Stage_RunInit 80031DE0. No stage overlay is loaded: every distinct address in the INIT and
UPDATE tables is a stub. RotMatrixZYX is a stub that writes a matrix made from the angles.
"""
import struct
from pathlib import Path

from bag2_decomp import project_file

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/stage_objects.c'
STAGE, NODES, MATS, OBJMATS, POS, NODE_A, NODE_B = (0x80100000 + 0x8000 * i for i in range(7))
CLIPS, CLIP_LIST, CLIP_LEN, IN_MATRIX = 0x80140000, 0x80141000, 0x80142000, 0x80143000
KINDS = 13
_EXE = project_file('extracted/USA/SLUS_011.59').read_bytes()[0x800:]
_table = lambda a: [struct.unpack_from('<I', _EXE, a - 0x80010000 + 4 * i)[0] for i in range(KINDS)]
UPDATE, INIT = _table(0x80052F10), _table(0x80055F98)


def rotate(uc, regs):
    r = bytes(uc.mem_read(regs[0] & 0x1FFFFFFF, 8))
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes((r[i % 6] * (i + 1)) & 0xFF for i in range(18)))
    return 0


RESET = {'RotMatrixZYX': (0x8001EEF8, (('mem', 8), 32), rotate), 'SetFarColor': (0x8004605C, (32, 32, 32)),
         'SetFogNearFar': (0x8004513C, (32, 32, 32)), 'StageEvent_Reset': (0x8002F528, ())}
RUN_UPDATE = {f'StageUpdate_{a:08X}': (a, (32,)) for a in sorted({a for a in UPDATE if a})}
RUN_INIT = {'Stage_ResetObjects': (0x80031C1C, ()), 'Stage_ResetObjectMatrices': (0x8002F0E8, (32,)),
            **{f'StageInit_{a:08X}': (a, (32,)) for a in sorted({a for a in INIT if a})}}


def state(rng, args, kinds=range(KINDS)):
    n, objects, clips = rng.choice([0, 1, 3, 20]), rng.choice([0, 1, 5]), rng.choice([0, 1, 7])
    mem = [(STAGE, rng.randrange(1 << (8 * 0xB8)), 0xB8), (NODES, rng.randrange(1 << (8 * 0xB0 * 20)), 0xB0 * 20),
           (STAGE, rng.choice(kinds), 1), (STAGE + 1, objects, 1), (STAGE + 2, n, 1)]
    mem += [(STAGE + o, a, 4) for o, a in ((0x10, NODE_A), (0x14, NODE_B), (0x20, NODES), (0x28, OBJMATS), (0x2C, POS), (0xA8, clips),
                                          (0xAC, CLIP_LIST), (0xB0, CLIP_LEN))]
    mem += [(NODES + 0xB0 * i + 0x28, MATS + 32 * i, 4) for i in range(20)]
    mem += [(CLIP_LIST + 4 * i, CLIPS + 8 * rng.randrange(16), 4) for i in range(8)]
    mem += [(a, rng.randrange(1 << 32), 4) for a in (0x8005E6B4, 0x8005FB70, 0x8008A300)] + [(0x8008A2C8, STAGE, 4)]
    data = [(MATS, rng.randbytes(32 * 20)), (OBJMATS, rng.randbytes(32 * 6)), (POS, rng.randbytes(16 * 6)), (NODE_A, rng.randbytes(44)),
            (NODE_B, rng.randbytes(24)), (CLIPS, rng.randbytes(8 * 16)), (CLIP_LEN, rng.randbytes(20)), (IN_MATRIX, rng.randbytes(32))]
    rets = {name: [rng.randrange(1 << 32)] for name in RUN_INIT if name.startswith('StageInit_')}
    return dict(mem=mem, bytes=data, args=[a(rng) if callable(a) else a for a in args], rets=rets)


def unit(name, entry, args=(), ret=0, stubs=None, kinds=range(KINDS)):
    return dict(name=name, entry=entry, source=SRC, ret=ret, state=lambda rng: state(rng, args, kinds), stubs=stubs or {})


UNITS = [unit('Stage_SetRigMatrix', 0x8002F0BC, [IN_MATRIX]),
         unit('Stage_ResetObjectMatrices', 0x8002F0E8, [STAGE]),
         unit('Stage_RunUpdate', 0x8002F1A8, stubs=RUN_UPDATE, kinds=[k for k, a in enumerate(UPDATE) if a]),
         unit('Stage_CopyClipLengths', 0x800316EC, [STAGE]),
         unit('Stage_ResetObjects', 0x80031C1C, stubs=RESET),
         unit('Stage_RunInit', 0x80031DE0, [lambda rng: rng.randrange(1 << 32)], 32, RUN_INIT, [k for k, a in enumerate(INIT) if a])]
