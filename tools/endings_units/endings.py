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
UPDATE_SOURCE = ROOT / 'src/endings_retail/ending_update.c'
LEDGER = overlay_units.ledger(ROOT / 'decomp/endings/retail_ledger.csv')
FLOW_PROTOS = overlay_units.prototypes([ROOT / 'include/bag2_select_externals.h', FLOW_SOURCE])
# ending_credits_camera.c puts its addresses on definitions, not declarations.
PROTOS = {
    **FLOW_PROTOS,
    **overlay_units.prototypes([DIRECTOR_SOURCE, UPDATE_SOURCE]),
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


# Ending_Update: where its lists, pictures, packets and stubs with an effect live in the generated states
U_LISTS, U_PICTURES, U_PIECES, U_SUBTITLES = 0x80158200, 0x80159800, 0x8015A000, 0x8015A800
U_STAGE, U_NODES, U_CAMERAS, U_SHARED = 0x8015B000, 0x8015B100, 0x8015B200, 0x8015B400
U_PRIMS, U_OT, U_HANDLER, U_OUTRO = 0x8015C000, 0x8015E000, 0x8015F000, 0x8015F100


def update_state(rng):
    """One frame with every list at a random place, and (half of the time) the staff roll's beat clock."""
    r, pick, half = rng.randint, rng.choice, lambda: rng.random() < 0.5
    clock = pick([0, r(0, 5000)])
    mem, data = [], []
    at = U_LISTS

    def script(pointer, record, most=3):
        """A list of up to `most` records that are due and one that is not (or only the end mark)."""
        nonlocal at
        times = sorted(r(0, clock) for _ in range(r(0, most))) + ([clock + r(1, 50)] if half() else [])
        blob = b''.join(record(t) for t in times) + b'\xFF' * 4
        mem.append((pointer, at, 4))
        data.append((at, blob))
        at += (len(blob) + 7) & ~7

    winner = pick([5, 6, 9, 10, 12, 14, 16, r(0, 17)])
    second = pick([0, 12, 10, 14, r(0, 17)])
    actors = [bytearray(rng.randbytes(0x1560)) for _ in ACTORS]
    actors[0][4] = winner
    actors[1][4] = second
    pointers = [ACTORS[0], pick([0, ACTORS[1], ACTORS[1]]), ACTORS[2], ACTORS[3]]
    controllers = bytearray(rng.randbytes(4 * 0x4C))
    for i, p in enumerate(pointers):
        struct.pack_into('<I', controllers, i * 0x4C, p)
    side = pick([0, 1])
    script(0x801C9E70, lambda t: struct.pack('<iBBH', t, r(0, 5), r(0, 255), rng.getrandbits(16)))
    script(0x801C9D88, lambda t: struct.pack('<ii', t, pick([31, r(0, 40)])), 1)
    script(0x801C9D90, lambda t: struct.pack('<ii', t, r(0, 2)))
    script(0x801C9D94, lambda t: struct.pack('<iBBBBi', t, r(0, 2), r(0, 31), r(0, 4), r(0, 255), r(0, 900)))
    script(0x801C9D98, lambda t: struct.pack('<ihhBBBBi', t, r(-99, 500), r(-99, 300), r(0, 8), r(0, 3), r(0, 4),
                                             r(0, 255), r(0, 300)))
    script(0x801C9E74, lambda t: struct.pack('<iBBH', t, r(0, 4), r(0, 255), rng.getrandbits(16)))
    script(0x801C9E6C, lambda t: struct.pack('<iBBBBHhhhhHi', t, r(0, 2), pick([0, 1]), r(0, 2), r(0, 255), r(0, 900),
                                             r(-3000, 3000), r(-3000, 3000), r(-3000, 3000), r(0, 3), 0, r(0, 900)), 4)
    beat = pick([0, 1, 2, r(0, 340)])
    ahead = max(0, beat + pick([0, 0, 1, -1]))
    times = [0]
    for _ in range(0x1AF):
        times.append(times[-1] + r(20, 40))
    song = pick([times[beat], times[ahead] - 4, times[ahead] - 5, times[beat] - 1, r(0, 9000)])
    if half():                                      # a first beat of a bar that begins in this frame
        ahead = beat = 4 * r(1, 84) - 1
        song = times[ahead] - r(0, 4)
    bar = (ahead + 1) >> 2
    data.append((0x8005F7E0, struct.pack('<432h', *times)))
    cast = [(r(0, 60), max(0, bar + r(-1, 1)), r(1, 4)), (r(0, 60), pick([-1, bar + 4]), 1)]
    data.append((0x80158100, b''.join(struct.pack('<Hbb', c, min(b, 127), n) for c, b, n in cast)))
    cues = [(pick([19, r(0, 28)]), bar + r(-1, 1)), (r(0, 28), pick([-1, bar + 4]))]
    data.append((0x80158180, b''.join(struct.pack('<hh', *c) for c in cues)))
    fade = pick([0, 0, 0xFF000, 0xFE000, 0xFEFFF, 0xFFF, 0x1000, r(0, 0xFF000)])
    slots = b''.join(struct.pack('<ihhBBBB', pick([-1, -1, clock, clock + r(-3, 3), clock + 100]), r(-99, 500), r(-99, 300),
                                 r(0, 8), r(0, 3), r(0, 4), r(0, 255)) for _ in range(16))
    pictures = rng.randbytes(16 * 0x30)
    pieces = b''.join(struct.pack('<IBBhhhhH', U_PICTURES + 0x30 * r(0, 15), r(0, 255), r(0, 255), *(r(-200, 500) for _ in range(4)),
                                  0) for _ in range(16))
    subtitles = b''.join(struct.pack('<Ii', U_PIECES + 16 * r(0, 8), r(-1, 4)) for _ in range(8))
    data += [*((a, bytes(b)) for a, b in zip(ACTORS, actors)), (0x80060CC8, bytes(controllers)),
             (0x801C99A8, b''.join(struct.pack('<BBBBHhhhhhi', pick([0, 1]), r(0, 2), r(0, 255), 0, r(0, 900),
                                               *(r(-3000, 3000) for _ in range(3)), r(0, 3), 0, r(0, 900))[:20]
                                   for _ in range(48))),
             (0x801C9DA8, slots), (U_PICTURES, pictures), (U_PIECES, pieces), (U_SUBTITLES, subtitles),
             (U_STAGE, rng.randbytes(0x100)), (U_CAMERAS, rng.randbytes(0x200)), (U_OT, rng.randbytes(0x40)),
             (0x8005FD60, rng.randbytes(8)), (0x8005FB40, rng.randbytes(0x18)), (0x8005FBF6, rng.randbytes(1)),
             (0x80099900, struct.pack('<18I', *[U_HANDLER] * 18)), (0x8009A1A0, struct.pack('<18I', *[U_SUBTITLES] * 18))]
    mem += [(0x80060E30 + 4 * i, p, 4) for i, p in enumerate(pointers)]
    mem += [(0x80099A98 + 4 * i, U_PICTURES + 0xC0 * i, 4) for i in range(4)] + [(0x801C9E68, U_PICTURES + 0x60, 4)]
    mem += [(0x801C9D68 + 4 * i, r(0, 15), 4) for i in range(3)]
    mem += [(0x801C9D78 + 4 * i, r(0, 15), 4) for i in range(3)]
    mem += [(U_STAGE + 0x10, U_NODES, 4), (U_STAGE + 0xA4, U_CAMERAS, 4),
            (U_SHARED + 4, U_CAMERAS + 0x80, 4), (0x8008A2C8, U_STAGE, 4), (0x8005E668, U_SHARED, 4),
            (0x80052E10, U_PRIMS, 4), (0x8006EE74, U_OT, 4), (0x8006EE8C, r(0, 4), 4), (0x801C9EA0, clock, 4),
            (0x8005E7B8, pick([0, 1, 2, 2, 2, 2, 2, 2, 3]), 4), (0x8005FBB8, side, 1),
            (0x8005FB90 + 4 * side, winner, 4), (0x801C9D84, pick([2, 2, r(0, 3)]), 1), (0x801C9D85, pick([2, 2, r(0, 3)]), 1),
            (0x801C9D8C, pick([0, 0, 1, 2, 3]), 4), (0x801C9E93, pick([31, 31, 31, r(-1, 40)]), 1),
            (0x8005F7C4, pick([0, 0, 0, 1]), 4), (0x8005F7D4, r(0, 9), 4), (0x8008A34C, r(0, 9), 4), (0x8008A358, r(0, 9), 4),
            (0x8008A354, song, 4), (0x8005F7C0, beat, 2), (0x8005FBDA, ahead, 2), (0x8005FCA2, pick([336, 336, beat, r(0, 336)]), 2),
            (0x801C9E84, 0x80158100, 4), (0x801C9E88, 0x80158180, 4), (0x801C9E90, pick([0, 1]), 1),
            (0x801C9E8C, pick([0, 0, 1, 2]), 4), (U_OUTRO, pick([0, 1, 2]), 4), (0x801C9E94, fade, 4),
            (0x801C9E98, pick([0, 0x2200, -0x2200, 0xAA00, -0xA9FF]), 4), (0x800998FC, pick([3, 4]), 2)]
    if half():
        mem.append((0x8005FD62 + 8 * side, 0, 2))
    data += [(a, (v & (1 << 8 * n) - 1).to_bytes(n, 'little')) for a, v, n in mem]     # over the random blocks
    return dict(mem=[], bytes=data, args=[], clobber=[rng.getrandbits(32) for _ in m.SCRATCH],
                rets={'Scene_LoadStep': [pick([0, 0, 1])], 'Actor_GetAnimStatus': [r(0, 3) for _ in range(3)]})


def world_center(uc, regs):
    """Actor_GetWorldCenter(actor, target): any place that depends on the actor."""
    uc.mem_write(regs[1] & 0x1FFFFFFF, bytes(uc.mem_read((regs[0] + 0x1400) & 0x1FFFFFFF, 12)))
    return 0


def outro(uc, regs):
    """Ending_RunOutro(state): the state goes on, or to 0 at the end of the show."""
    uc.mem_write(regs[0] & 0x1FFFFFFF, bytes(uc.mem_read(U_OUTRO & 0x1FFFFFFF, 4)))
    return 0


def state_for(name):
    if name == 'Ending_Update':
        return update_state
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
    'Ending_Update': UPDATE_SOURCE,
}
for _name, _source in _DEFINED.items():
    _stubs = overlay_units.callees(IMAGE, LEDGER, PROTOS, _name)
    if _name == 'Ending_RunOutro':             # calls through the step table at 80099AA8
        for _i, _address in enumerate(STEPS):
            _stubs[f'step_{_i}'] = (_address, ())
    if _name == 'Ending_Update':
        _stubs['handler'] = (U_HANDLER, (32,))
        _stubs['Actor_GetWorldCenter'] = (*_stubs['Actor_GetWorldCenter'], world_center)
        _stubs['Ending_RunOutro'] = (*_stubs['Ending_RunOutro'], outro)
        _stubs['Camera_PlayPathUnscaled'] = (0x80014300, (32, 32, ('mem', 16)))
    UNITS.append(dict(name=_name, entry=LEDGER[_name][0], source=_source, state=state_for(_name), stubs=_stubs,
                      ret=PROTOS[_name][2], cflags=overlay_units.CFLAGS))
