"""main_exe_diff units: an actor's running effect (src/main_executable_retail/actor_effect.c).

Retail reconstruction of Actor_UpdateEffect 80019BA4 and Actor_ClearEffect 80019D18. The effect routines are stubs; the order of the
calls shows which ones an id runs.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/actor_effect.c'
ACTOR = 0x80100000
STUBS = {name: (address, (32,)) for name, address in (
    ('Effect_UpdateHitA', 0x8001A8AC), ('Effect_UpdateHitB', 0x80019E0C), ('Effect_UpdateBurst10', 0x8001C4F4),
    ('Effect_UpdateBurst11', 0x8001C568), ('Effect_UpdateBurst12', 0x8001C630), ('Effect_UpdateBurst13', 0x8001C6EC),
    ('Effect_UpdateBurst14', 0x8001C820), ('Effect_UpdateBurst15', 0x8001CAAC), ('Effect_UpdateBurst16', 0x8001CBC8),
    ('Effect_UpdateBurst17', 0x8001CCE4), ('Effect_UpdateBurst18', 0x8001CE00), ('Effect_UpdateBurst19', 0x8001CF0C),
    ('Effect_DrawBurstFan', 0x8001D028), ('Effect_UpdateCounterRing', 0x80018DD8))}


def comp_matrix(uc, regs):
    a, b = (bytes(uc.mem_read(r & 0x1FFFFFFF, 32)) for r in regs[:2])
    uc.mem_write(regs[2] & 0x1FFFFFFF, bytes((x + 3 * y + i) & 0xFF for i, (x, y) in enumerate(zip(a, b))))
    return regs[2]


STUBS.update({'Sound_UpdateVoiceSlots': (0x8002CFCC, ()), 'CompMatrix': (0x8004572C, (32, 32, 32), comp_matrix),
              'SetRotMatrix': (0x80045F4C, (('mem', 32),)), 'SetTransMatrix': (0x80045FDC, (('mem', 32),))})


def state(rng):
    effect = rng.choice([*range(23), *range(23), -1, 0x7FFF, -0x8000, rng.randrange(-0x8000, 0x8000)])
    return dict(mem=[(ACTOR + 0x1724, effect & 0xFFFF, 2)], args=[ACTOR],
                bytes=[(ACTOR + 0x14C4, rng.randbytes(32)), (0x8005E4D0, rng.randbytes(32))])


UNITS = [dict(name='Actor_UpdateEffect', entry=0x80019BA4, source=SRC, ret=0, state=state, stubs=STUBS),
         dict(name='Actor_ClearEffect', entry=0x80019D18, source=SRC, ret=0, state=state)]
