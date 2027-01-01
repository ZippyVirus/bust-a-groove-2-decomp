"""main_exe_diff units: the three light sets and their fades (src/main_executable_retail/light_blend.c).

The matrix and colour helpers (RotMatrixZYX, LoadAverageCol, Vector_Blend2) run for real on the GTE model, on both sides. A state
never lets the angles fade on while the matrix has no time left: retail divides by that time and stops with `break 7`.
"""
from pathlib import Path
from camera_view import St, gte_regs

SRC = Path(__file__).resolve().parents[2] / 'src/main_executable_retail/light_blend.c'
STAGE, ACTORS, IN = 0x80150000, 0x80154000, 0x80160000
VALUES = [(0x80060710, 0x800607B8), (0x800607D8, 0x800607E4), (0x800607F8, 0x800608A0), (0x800608C0, 0x800608CC)]
NATIVE = [(0x8001EEF8, 0x8001F038), (0x80022CD4, 0x80022D48), (0x80047A2C, 0x80047AA8)]


def _clock(st, rng, time, elapsed, step, kinds):
    kind = rng.choice(kinds)                       # 0 none, 1 under way, 2 ends in this frame
    length = 0 if kind == 0 else rng.choice([1, 2, 30, 120, rng.randrange(1, 2000)]) + (step if kind == 1 else 0)
    done = rng.randrange(length - step) if kind == 1 else length + rng.randrange(3) - min(step, length)
    st.m(time, length, 4)
    st.m(elapsed, done, 4)
    return kind


def update_state(rng):
    st = St(rng)
    step = rng.choice([1, 1, 2, 3, 4])
    st.m(0x8006EE8C, step, 4)
    for lo, hi in VALUES:                          # not the clocks between them: byte blocks are written last
        st.b(lo, rng.randbytes(hi - lo))
    for i in range(3):
        b = _clock(st, rng, 0x800607C8 + 4 * i, 0x800608B0 + 4 * i, step, [0, 1, 2])
        _clock(st, rng, 0x800607B8 + 4 * i, 0x800608A0 + 4 * i, step, [0, 1, 2] if b == 1 else [0, 2])
        _clock(st, rng, 0x800607E8 + 4 * i, 0x800608D0 + 4 * i, step, [0, 1, 2])
    st.m(0x8008A2C8, STAGE, 4)
    for k in range(4):
        st.m(0x80060E30 + 4 * k, ACTORS + 0x2000 * k if k % 2 == 0 or rng.random() < 0.5 else 0, 4)
    return st


def light_update(rng):
    return update_state(rng).done([], **gte_regs(rng))


def light_set_now(rng):
    st = update_state(rng)
    st.b(IN, rng.randbytes(0xC00))
    return st.done([IN + rng.randrange(4), IN + 0x400, IN + 0x800], **gte_regs(rng))


def blend_row(rng):
    st = St(rng)
    st.b(IN, rng.randbytes(0x20))
    t = rng.choice([0, 0x1000, 0x800, rng.randrange(0x1001), rng.randrange(1 << 32)])
    return st.done([IN, IN + 8, (0x1000 - t) & 0xFFFFFFFF, t, IN + rng.choice([0, 8, 16])], **gte_regs(rng))


def _unit(name, entry, state, ref):
    return dict(name=name, entry=entry, source=SRC, ret=0, state=state, stubs={}, gte=dict(ref=ref, native=NATIVE, compare_gte=False))


UNITS = [
    dict(name='Vector_Blend2', entry=0x80022CD4, source=SRC, ret=0, state=blend_row, stubs={},
         gte=dict(ref=[(0x80022CD4, 0x80022D48)])),
    _unit('Light_Update', 0x80022D48, light_update, []),
    _unit('Light_SetStageLights', 0x80023504, light_set_now, []),
]
