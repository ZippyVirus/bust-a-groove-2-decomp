"""main_exe_diff unit: the empty __main 80038268 (src/main_executable_retail/program_start.c): it must change nothing."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'src/main_executable_retail/program_start.c'

UNITS = [dict(name='__main', entry=0x80038268, source=SRC, ret=0, state=lambda rng: dict(mem=[], args=[]))]
