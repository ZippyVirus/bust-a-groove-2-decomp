"""main_exe_diff units: PsyQ_InstallHandlerPair (src/main_executable_retail/hamm_stage_cull.c).
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'

# ---- state helpers ----------------------------------------------------------------------------------------------------
class St:
    def __init__(self, rng):
        self.rng, self.mem, self.bytes_ = rng, [], []

    def m(self, a, v, n):
        self.mem.append((a, v & ((1 << 8 * n) - 1), n))

    def b(self, a, data):
        self.bytes_.append((a, bytes(data)))

    def done(self, args, **kw):
        return dict(mem=self.mem, bytes=self.bytes_, args=args, **kw)

# ---- 8004BD18: PsyQ_InstallHandlerPair ------------------------------------------------------
HANDLER_PAIR_SRC = READABLE / 'hamm_stage_cull.c'


def handler_pair_state(rng):
    st = St(rng)
    st.b(0x8008F400, rng.randbytes(0x20))
    return st.done([], clobber=[rng.randrange(1 << 32) for _ in range(12)])


HANDLER_PAIR_STUBS = {'EnterCriticalSection': (0x8004B6DC, ()), 'ExitCriticalSection': (0x8004B6EC, ()),
                      'FUN_8004BE7C': (0x8004BE7C, (32, 32)), 'FUN_8004BE6C': (0x8004BE6C, (32, 32))}

UNITS = [
    dict(name='Exe_8004BD18', entry=0x8004BD18, source=HANDLER_PAIR_SRC, ret=32, state=handler_pair_state,
         stubs=HANDLER_PAIR_STUBS),
]
