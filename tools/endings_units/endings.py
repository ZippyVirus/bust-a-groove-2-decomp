"""overlay_diff units for the endings overlay (src/endings_retail)."""
import struct
from pathlib import Path

import main_exe_diff as m
import overlay_diff
import overlay_units

ROOT = Path(__file__).resolve().parents[2]
# main_exe_diff's default stack (801B0000..801CC400) covers g_CreditShotPlan (801C98A8) and g_CreditShotCue (801C9E88)
# as well as ending_flow.c's globals (801C9D68..801C9EA8), so keep the stack below them for this overlay.
m.SP = 0x801C8000
m.STACK = (0x801B0000, m.SP + 0x400)
FLOW_SOURCE = ROOT / 'src/endings_retail/ending_flow.c'
CREDITS_SOURCE = ROOT / 'src/endings_retail/ending_credits_camera.c'
DIRECTOR_SOURCE = ROOT / 'src/endings_retail/ending_director_command.c'
LEDGER = overlay_units.ledger(ROOT / 'decomp/endings/retail_ledger.csv')
FLOW_PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', FLOW_SOURCE])
# ending_credits_camera.c puts its addresses on definitions, not declarations.
PROTOS = {
    **FLOW_PROTOS,
    **overlay_units.prototypes([DIRECTOR_SOURCE]),
    'Ending_PlanCreditShots': (0x80094328, (), 0),
    'Ending_PickShot': (0x80094808, (32, 16, 32, 16), 32),
    'Ending_ShufflePool': (0x800948D4, (32, 16), 0),
}
IMAGE = overlay_diff.overlay_image(overlay_diff.COMPONENTS['endings'])
STEPS = [int.from_bytes(IMAGE[a & 0x1FFFFF:(a & 0x1FFFFF) + 4], 'little') for a in range(0x80099AA8, 0x80099AB8, 4)]
SHOT_TABLE = 0x8009980C
SHOTS_INFO = [struct.unpack_from('<i3xb', IMAGE, (SHOT_TABLE + 8 * i) & 0x1FFFFF) for i in range(29)]
SHOT_PATHS = sorted({path for path, _ in SHOTS_INFO})
STATE = 0x80158000
POOL = 0x80158100
SHOTS = 0x80158120
ACTORS = [0x80150000 + 0x1800 * i for i in range(4)]


def shot_allowed(shot, last_path, last_wide, pander):
    path, wide = SHOTS_INFO[shot]
    return (not pander or path != 19) and path != last_path and (not last_wide or wide != last_wide)


def credits_state(name):
    def make(rng):
        r, pick = rng.randint, rng.choice
        clobber = [rng.getrandbits(32) for _ in m.SCRATCH]
        if name == 'Ending_PlanCreditShots':
            mem = [(0x8005FBB8, pick([0, 1]), 1),
                   (0x8005FB90, pick([6, r(0, 17)]), 4),
                   (0x8005FB94, pick([6, r(0, 17)]), 4),
                   (0x801C9E88, rng.getrandbits(32), 4)]
            return dict(mem=mem, bytes=[(0x801C98A8, rng.randbytes(0x80))], args=[],
                        rets={'Ending_PickShot': [r(0, 28) for _ in range(16)]}, clobber=clobber)
        count = r(2, 4)
        if name == 'Ending_ShufflePool':
            shots = [r(0, 28) for _ in range(count)]
            data = struct.pack(f'<{count}h', *shots)
            return dict(mem=[], bytes=[(SHOTS, data)], args=[SHOTS, count],
                        rets={'rand': [r(0, 32767) for _ in range(4)]}, clobber=clobber)
        last_wide = pick([0, 1])
        pander = pick([0, 1])
        last_path = pick(SHOT_PATHS + [-1])
        last = r(-1, count - 1)
        bars = pick([2, 4, 8, 14, 16, r(0, 20)])
        while True:
            shots = [pick([8, 9, 13, 14, 25, 26, r(0, 28)]) for _ in range(count)]
            if any(shot_allowed(s, last_path, last_wide, pander) for s in shots):
                break
        pool_bytes = struct.pack('<Ihhh', SHOTS, count, last, bars)
        shots_bytes = struct.pack(f'<{count}h', *shots)
        return dict(mem=[], bytes=[(POOL, pool_bytes), (SHOTS, shots_bytes)],
                    args=[last_path, last_wide, POOL, pander], rets={}, clobber=clobber)
    return make


def director_state(rng):
    """Every command 0..25, some numbers past the table, and a winner with and without a companion."""
    actors = [rng.randbytes(0x1510) for _ in ACTORS]
    pointers = [ACTORS[0], rng.choice([0, ACTORS[1]]), ACTORS[2], ACTORS[3]]
    return dict(mem=[(0x80060E30 + 4 * i, p, 4) for i, p in enumerate(pointers)] + [(0x800998FC, rng.getrandbits(16), 2)],
                bytes=[(0x80000000, b'\xA5'),    # a write through a missing companion must show
                       *zip(ACTORS, actors), (0x80060CC8, rng.randbytes(4 * 0x4C)),
                       (0x801C9E88, rng.randbytes(0x801C9EA8 - 0x801C9E88))],
                args=[rng.choice([rng.randint(0, 25)] * 9 + [rng.choice([26, 27, 255, 0xFFFFFFFF])])],
                rets={'EndingBank_Prepare': [0] * rng.randint(0, 3) + [1] * 4},
                clobber=[rng.getrandbits(32) for _ in m.SCRATCH])


def state_for(name):
    if name == 'Ending_DirectorCommand':
        return director_state
    if name in ('Ending_PlanCreditShots', 'Ending_PickShot', 'Ending_ShufflePool'):
        return credits_state(name)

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
                    rets={n: [r(0, 3) for _ in range(4)] for n in list(FLOW_PROTOS) + [f'step_{i}' for i in range(4)]},
                    clobber=[rng.getrandbits(32) for _ in m.SCRATCH])
    return make


UNITS = []
# overlay_units.defined misses ending_credits_camera.c because /* 80xxxxxx */ sits between ')' and '{'.
_DEFINED = {
    **overlay_units.defined([FLOW_SOURCE], LEDGER),
    'Ending_PlanCreditShots': CREDITS_SOURCE,
    'Ending_PickShot': CREDITS_SOURCE,
    'Ending_ShufflePool': CREDITS_SOURCE,
    'Ending_DirectorCommand': DIRECTOR_SOURCE,
}
for _name, _source in _DEFINED.items():
    _stubs = overlay_units.callees(IMAGE, LEDGER, PROTOS, _name)
    if _name == 'Ending_RunOutro':             # calls through the step table at 80099AA8
        for _i, _address in enumerate(STEPS):
            _stubs[f'step_{_i}'] = (_address, ())
    UNITS.append(dict(name=_name, entry=LEDGER[_name][0], source=_source, state=state_for(_name), stubs=_stubs,
                      ret=PROTOS[_name][2], cflags=overlay_units.CFLAGS))
