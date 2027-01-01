"""main_exe_diff units: the memory-card retry wrappers (src/main_executable_retail/memcard_retry.c).
"""

from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
READABLE = ROOT / 'src/main_executable_retail'
ACTOR_SRC, ARCH_SRC, MC_SRC = READABLE / 'actor_core.c', READABLE / 'archive_core.c', READABLE / 'memcard_retry.c'


def _clobber(rng):
    return [rng.randrange(1 << 32) for _ in range(12)]


# ==== memcard_retry.c ===================================================================================================
def probe_state(rng):
    seq = [rng.choice([0, 1, 2, 3, 4, -1 & 0xFFFFFFFF, -2 & 0xFFFFFFFF, 0x80000000, rng.randrange(1 << 32)])
           for _ in range(8)]
    return dict(mem=[], args=[rng.choice([0, 0, 0, 1, 0x10])], clobber=_clobber(rng), rets={'MemCard_Probe': seq})


def save_state(rng):
    seq = [rng.choice([0, 0, 1, 2, -1 & 0xFFFFFFFF, rng.randrange(1 << 32)]) for _ in range(8)]
    return dict(mem=[], args=[rng.choice([0, 0, 0, 1, 0x10])], clobber=_clobber(rng), rets={'MemCard_Save': seq})


def format_state(rng):
    st = save_state(rng)
    return dict(st, rets={'MemCard_Format': st['rets']['MemCard_Save']})


def load_state(rng):
    st = save_state(rng)
    return dict(st, rets={'MemCard_Load': st['rets']['MemCard_Save']})


UNITS = [
    dict(name='MemCard_ProbeRetry', entry=0x80023D90, source=MC_SRC, ret=32, state=probe_state,
         stubs={'MemCard_Probe': (0x80023814, (32,))}),
    dict(name='MemCard_SaveRetry', entry=0x80023E3C, source=MC_SRC, ret=32, state=save_state,
         stubs={'MemCard_Save': (0x800239CC, (32,))}),
    dict(name='MemCard_FormatRetry', entry=0x80023DE8, source=MC_SRC, ret=32, state=format_state,
         stubs={'MemCard_Format': (0x800238EC, (32,))}),
    dict(name='MemCard_LoadRetry', entry=0x80023E90, source=MC_SRC, ret=32, state=load_state,
         stubs={'MemCard_Load': (0x80023C90, (32,))}),
]
