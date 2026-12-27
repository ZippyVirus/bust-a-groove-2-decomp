"""main_exe_diff units: the routines of src/main_executable_retail/vsync.c.

The two hardware pointers of VSync are aimed at RAM words, so the scan-line counter stands still. Interlaced video
(GPUSTAT bit 22) is left out: its last loop waits for a register that would never change here.
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/vsync.c'
STAT, LINE, VCOUNT = 0x80150000, 0x80150010, 0x80058790


def vsync_state(rng):
    line, count = rng.randrange(1 << 16), rng.randrange(1 << 20)
    mem = [(0x80057658, STAT, 4), (0x8005765C, LINE, 4), (STAT, rng.randrange(1 << 32) & ~0x400000, 4), (LINE, line, 4),
           (0x80057660, rng.choice([line, rng.randrange(1 << 16), rng.randrange(1 << 32)]), 4),
           (0x80057664, count - rng.randrange(5), 4), (VCOUNT, count, 4)]
    return dict(mem=mem, args=[rng.choice([0, 1, 2, 2, 3, 7, 0xFFFFFFFF, 0x80000000])])


def wait_state(rng):
    count = rng.randrange(1 << 20)
    late = rng.random() < 0.5
    return dict(mem=[(VCOUNT, count, 4)],
                args=[(count + 1 + rng.randrange(4)) if late else (count - rng.randrange(4)) & 0xFFFFFFFF,
                      rng.choice([0, 0, 0, 1])])


UNITS = [
    dict(name='VSync', entry=0x8004010C, source=SRC, ret=32, state=vsync_state, cflags=('-fno-inline', '-fno-ipa-cp'),
         stubs={'VSync_Wait': (0x80040284, (32, 32))}),
    dict(name='VSync_Wait', entry=0x80040284, source=SRC, ret=0, state=wait_state,
         stubs={'FUN_8004B534': (0x8004B534, (32,)), 'FUN_8004B76C': (0x8004B76C, (32,)),
                'FUN_8004B77C': (0x8004B77C, (32, 32))}),
]
