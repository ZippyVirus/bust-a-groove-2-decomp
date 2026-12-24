"""overlay_diff units for the endings overlay (src/endings_retail)."""
from pathlib import Path

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'src/endings_retail/ending_flow.c'
LEDGER = overlay_units.ledger(ROOT / 'decomp/endings/retail_ledger.csv')
PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', SOURCE])
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['endings'])
STEPS = [int.from_bytes(IMAGE[a & 0x1FFFFF:(a & 0x1FFFFF) + 4], 'little') for a in range(0x80099AA8, 0x80099AB8, 4)]
STATE = 0x80158000


def state_for(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        mem = [(0x8005FBB8, pick([0, 0, 1, 255]), 1), (0x8005FB90, pick([6, r(0, 17)]), 4),
               (0x8005FB94, pick([6, r(0, 17)]), 4), (0x8005FB58, r(0, 2), 1), (0x8005FB59, r(0, 2), 1),
               (0x8005FBA4, pick([0, 100, rng.getrandbits(32)]), 4),
               (0x8004F6CC, pick([0, 100, rng.getrandbits(32)]), 4)]
        args = []
        if name == 'Ending_RunOutro':
            args = [STATE]
            mem.append((STATE, r(0, 3), 4))
        return dict(mem=mem, bytes=[(0x801C9D68, rng.randbytes(0x801C9EA8 - 0x801C9D68))], args=args,
                    rets={n: [r(0, 3) for _ in range(4)] for n in list(PROTOS) + [f'step_{i}' for i in range(4)]},
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])
    return make


UNITS = []
for _name, _source in overlay_units.defined([SOURCE], LEDGER).items():
    _stubs = overlay_units.callees(IMAGE, LEDGER, PROTOS, _name)
    if _name == 'Ending_RunOutro':             # calls through the step table at 80099AA8
        for _i, _address in enumerate(STEPS):
            _stubs[f'step_{_i}'] = (_address, ())
    UNITS.append(dict(name=_name, entry=LEDGER[_name][0], source=_source, state=state_for(_name), stubs=_stubs,
                      ret=PROTOS[_name][2], cflags=overlay_units.CFLAGS))
