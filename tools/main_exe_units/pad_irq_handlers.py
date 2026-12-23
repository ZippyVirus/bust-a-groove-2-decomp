"""main_exe_diff units: the LIBAPI interrupt handler pair (src/main_executable_retail/pad_irq_handlers.c).

The two LIBAPI hardware pointers are aimed at plain RAM (the serial port and I_STAT / I_MASK as words with random
bits; sometimes both at one block), so the JOY_CTRL store and the two flag reads are compared.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/pad_irq_handlers.c'
PAD_PORT_PTR, IRQ_REGS_PTR, FAKE_REGS = 0x8005E204, 0x8005E208, 0x80170000


def pad_irq_state(rng):
    mem = []
    for k in range(2):
        mem.append((FAKE_REGS + 0x40 + 4 * k, rng.choice([0, 1, 3, 0xFFFFFFFE, rng.randrange(1 << 32)]), 4))
    port = rng.choice([FAKE_REGS, FAKE_REGS + 0x10])
    mem.append((PAD_PORT_PTR, port, 4))
    mem.append((IRQ_REGS_PTR, rng.choice([FAKE_REGS + 0x40, FAKE_REGS + 0x40, port]), 4))
    return dict(mem=mem, bytes=[(FAKE_REGS, rng.randbytes(0x40))], args=[],
                clobber=[rng.randrange(1 << 32) for _ in range(12)])


UNITS = [
    dict(name='PadIrq_ResetJoyCtrl', entry=0x8004BD90, source=SRC, ret=32, state=pad_irq_state),
    dict(name='PadIrq_VblankPending', entry=0x8004BDF8, source=SRC, ret=32, state=pad_irq_state),
]
