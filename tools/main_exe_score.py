"""Byte-match score of the main program's C with the retail compiler (CC1PSX GCC 2.95.2 -O2 -G0).

Each source in src/main_executable_retail/ is compiled on its own, every function of retail_ledger.csv is linked at
its retail address (externs from the address comments), and its words are compared with the retail bytes. Writes
decomp/main_executable/byte_match.csv; a source CC1PSX does not compile is reported and left out of it.

    python tools/main_exe_score.py
"""
import csv
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import main_exe_diff  # noqa: E402
import match_report  # noqa: E402
from bag2_decomp import compile_psyq, toolchain  # noqa: E402

ROOT = TOOLS_DIR.parent
LEDGER = ROOT / 'decomp/main_executable/retail_ledger.csv'
OUT = ROOT / 'decomp/main_executable/byte_match.csv'
EXE_BASE = 0x80010000
# retail address of the jump table a source emits: the code that loads it can only match if it is there
RODATA = {'scene_install': 0x80010D58, 'hit_effects': 0x80010248, 'burst_particles': 0x80010270, 'memcard_screens': 0x80010704, 'memcard_menu': 0x800103D4, 'camera_events': 0x80010180, 'clip_step': 0x80010CE0, 'dancer_draw': 0x80010D24, 'actor_effect': 0x800101F0, 'model_load': 0x80010380, 'model_tree': 0x80010398, 'actor_core': 0x80010198, 'archive_load': 0x800102B4, 'burst_fade': 0x80010290, 'hit_effects': 0x80010248,
          'scene_load_step': 0x80010DA0, 'shorty_stage_core': 0x801DB1BC, 'tv_studio_stage': 0x801DB228,
          'tv_studio_credits': 0x801DBF5C, 'story_comet': 0x801DB1C4, 'comet_floor': 0x801DB2DC, 'comet_rocket': 0x801DB1F4, 'comet_stage': 0x801DB1BC, 'comet_cannon': 0x801DB220, 'comet_debris': 0x801DB230, 'comet_gate': 0x801DB240, 'comet_runner': 0x801DB240, 'comet_screen': 0x801DB264,
           'story_shorty': 0x801DB20C, 'tsutomu_mover': 0x801DB1BC,
          'kelly_mover': 0x801DB1BC, 'kelly_car': 0x801DB1FC,
          'bio_stage': 0x801DB1BC, 'bio_walkers': 0x801DB1C4, 'bio_screen': 0x801DB1C8, 'bio_sheets': 0x801DB1D8,
          'bio_sky': 0x801DB1F8, 'bio_floor': 0x801DB218,
          'capo_walker': 0x801DB1BC, 'capo_stage': 0x801DB1FC, 'capo_doors': 0x801DB210, 'capo_scene': 0x801DB230,
          'capo_floor': 0x801DB240,
          'ending_credits_camera': 0x8008F7E4, 'ending_director_command': 0x8008F72C,
          'ending_update': 0x8008F794, 'title_screen': 0x8008F7F4,
          'ranking': 0x8008F6DC, 'logos': 0x8008F6CC, 'opening': 0x8008F738}


def run(tool, *args):
    return subprocess.run([str(toolchain()[tool]), *args], capture_output=True, text=True, check=True).stdout


def link(source, ledger, work, ovl_base=None):
    """(ELF path, report rows' input) for the ledger functions that `source` defines, each at its retail address."""
    obj, elf, ld = work / f'{source.stem}.o', work / f'{source.stem}.elf', work / f'{source.stem}.ld'
    compile_psyq(source, obj, includes=[ROOT / 'include', source.parent], function_sections=True,
                 defines=[] if ovl_base is None else [f'OVL_BASE=0x{ovl_base:08X}u'])
    symbols = [line.split() for line in run('nm', str(obj)).splitlines()]
    defined = {p[-1] for p in symbols if len(p) == 3 and p[1] in 'Tt'}
    # a nested function is a local symbol `name.12`
    here = {name: ledger[name.split('.')[0]] for name in defined if name.split('.')[0] in ledger}
    addresses = main_exe_diff.addresses(main_exe_diff.source_text(source), ovl_base)
    undefined = [p[-1] for p in symbols if len(p) == 2 and p[0] == 'U']
    missing = [u for u in undefined if u not in addresses]
    if missing:
        raise SystemExit(f'{source.name}: no address for {missing}')
    script = [f'{u} = 0x{addresses[u]:08X};' for u in undefined] + ['SECTIONS {']
    script += [f'  .match.{n} 0x{a:08X} : {{ *(.text.{n}) }}' for n, (a, _size) in here.items()]
    # a nested or static helper with an address comment: a call to it can only match if it is there
    for n in defined - here.keys():
        if n.split('.')[0] in addresses:
            script.append(f'  .helper.{n} 0x{addresses[n.split(".")[0]]:08X} : {{ *(.text.{n}) }}')
    # everything else (helpers retail inlined, tables): out of the way, inside jal range
    if source.stem in RODATA:
        script += [f'  .table 0x{RODATA[source.stem]:08X} : {{ *(.rodata .rodata.*) }}']
    script += ['  .rest 0x80200000 : { *(.text .text.* .rodata .rodata.* .data .bss COMMON) }',
               '  /DISCARD/ : { *(*) }', '}']
    ld.write_text('\n'.join(script) + '\n', encoding='utf-8')
    run('ld', '-EL', '-nostdlib', '--no-check-sections', '-T', str(ld), '-o', str(elf), str(obj))
    built = {}
    for line in run('objdump', '-h', str(elf)).splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit() and p[1].startswith('.match.'):
            built[p[1][len('.match.'):]] = (int(p[5], 16), int(p[2], 16))
    functions = [dict(name=n.split('.')[0], retail_offset=a - EXE_BASE, retail_size=size, built_offset=built[n][0],
                      built_size=built[n][1]) for n, (a, size) in here.items()
                 if n in built]   # a routine entered through an asm shim has no section of its own: not scored
    return elf, functions


def score(source, ledger, work, ovl_base=None):
    """Rows for the ledger functions that `source` defines."""
    elf, functions = link(source, ledger, work, ovl_base)
    return match_report.compare(main_exe_diff.executable(), elf.read_bytes(), functions)


def score_retry(source, ledger, work, tries=4):
    """score(), again in a new folder when a tool fails: Windows sometimes locks a file that was just written."""
    for k in range(tries):
        folder = work / f'{source.stem}_{k}'
        folder.mkdir()
        try:
            return score(source, ledger, folder)
        except (SystemExit, OSError, subprocess.CalledProcessError):
            if k == tries - 1:
                raise
            time.sleep(0.5 * (k + 1))


def main():
    with LEDGER.open(encoding='utf-8', newline='') as f:
        ledger = {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)}
    rows, failed = [], []
    with tempfile.TemporaryDirectory(prefix='main_exe_score_') as work, ThreadPoolExecutor(8) as pool:
        jobs = [(source, pool.submit(score_retry, source, ledger, Path(work)))
                for source in sorted(main_exe_diff.SRC.glob('*.c'))]
        for source, job in jobs:
            try:
                rows += job.result()
            except (SystemExit, OSError, subprocess.CalledProcessError) as ex:
                failed.append(f'{source.name}: {str(ex)[:600]}')
    if not failed:                       # a partial run must not replace the whole table
        OUT.write_bytes(match_report.format_csv(rows).encode('utf-8'))
    exact = sum(r['exact'] for r in rows)
    print(f'{exact} of {len(rows)} scored functions are byte-exact; {len(ledger) - len(rows)} not scored')
    for line in failed:
        print('not scored:', line)
    not_scored = sorted(set(ledger) - {r['name'] for r in rows})
    if not_scored:
        print('not scored functions:', ', '.join(not_scored))
    if failed:
        raise SystemExit(f'{OUT.name} not written: {len(failed)} files failed')


if __name__ == '__main__':
    main()
