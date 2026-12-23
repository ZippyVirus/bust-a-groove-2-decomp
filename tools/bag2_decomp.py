"""Whole-program decomp builds: C where converted, extracted assembly everywhere else.

  python tools/bag2_decomp.py split select             extract the bytes, write symbols, run splat
  python tools/bag2_decomp.py split select --rebase    accept a newer CE candidate snapshot
  python tools/bag2_decomp.py build select             compile + link from source, audit, compare
  python tools/bag2_decomp.py report game_flow_retail  compile with the retail compiler, score each function
  python tools/bag2_decomp.py status [program]         per-function status table (docs/DECOMP_STATUS.md)

A program is a link group: one or more archive entries that are in RAM together and call each other, split
and linked in one step so every reference between them is a symbol. `select` = Character Select (entry 5),
the Select Extension (entry 40) and the CE select hooks/assets (entry 43).

Generated files (extracted bytes, assembly, objects) live under BAG2_build/decomp/<program>/ and are never
committed. Committed inputs: decomp/splat/<program>.yaml, src/<program>/*.c, include/*.h.
Splat runs from the .venv_decomp virtual environment in the project folder (see docs/DECOMP_PROJECT.md).
"""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))

import function_ranges
import match_report
from psyq_sections import split_text_sections


def project_file(relative):
    """Find a file that lives only in the primary project folder (worktrees sit inside it)."""
    base = os.environ.get('BAG2_PROJECT')
    folders = [Path(base)] if base else [ROOT, *ROOT.parents]
    if not base:
        try:        # a linked worktree outside the project folder: the primary checkout owns the inputs
            common = subprocess.run(['git', 'rev-parse', '--git-common-dir'], cwd=ROOT, capture_output=True,
                                    text=True, check=True).stdout.strip()
            folders.append(Path(common).resolve().parent)
        except (OSError, subprocess.CalledProcessError):
            pass
    for folder in folders:
        if (folder / relative).exists():
            return folder / relative
    raise FileNotFoundError(f'{relative} not found; set BAG2_PROJECT to the main project folder')


# The CE candidate (or the test build named by BAG2CE_CANDIDATE, as tools/ce_paths.py does).
CE_ARCHIVE = str(Path(os.environ['BAG2CE_CANDIDATE']) / 'files/BUST2.BIN') if os.environ.get('BAG2CE_CANDIDATE')     else 'BAG2_build/candidate/files/BUST2.BIN'
CE_C_ELF = 'BAG2_build/generated/c_source/functions/select_functions.elf'
SELECT_SYMBOLS = ['decomp/character_select/symbols.csv']

# entries: archive entry, bytes skipped (header), size, load address, symbols.csv components that name it,
# code ranges (offsets in the entry). A program with sha1=None is split from the current CE candidate; the
# split records the snapshot's SHA-1 in the yaml and refuses a different one unless --rebase is given.
PROGRAMS = {
    # CE source of truth (Dylan, 2026-11-07: split from the CE bytes; link group for free growth).
    'select': dict(
        archive=CE_ARCHIVE, sha1=None, symbols=SELECT_SYMBOLS, ce_c_elf=CE_C_ELF,
        entries=[
            dict(name='character_select', archive_entry=5, header=12, size=0x77B0, vram=0x8008F6C0,
                 components=['Character Select'], text=[(0xAC, 0x69FC), (0x7714, 0x77B0)]),
            dict(name='select_extension', archive_entry=40, header=0, size=0xF574, vram=0x80098000,
                 components=['Select Extension'], text=[(0x9900, 0xA800)]),
            dict(name='select_hooks', archive_entry=43, header=0, size=0x1C0A0, vram=0x800A8000,
                 components=['CE Select Assets and Hooks', 'Stage Picker'], text=[(0x0, 0x800), (0xA00, 0x1000)]),
        ],
        # The CE tail code of entry 5 (80096DD4..) follows its data in the file; keep it there when relinking.
        text_after_data=['character_select_tail'],
        # Split from the final (relinked) files: main-exe global names are translated to their final
        # addresses (tools/relayout.py linked()).
        relinked_exe=True,
        # Entries whose code may grow and move. The others are split into pinned regions for now.
        movable=['character_select'],
        # The C that tools/ce_c_functions.py compiles into these entries is compiled here too and placed
        # where its assembly was (src/ lists it as a comment instead of INCLUDE_ASM).
        ce_c_units=True),
    # Retail reference (matching work, Milestone 2). Assembly only; no src tree.
    'character_select_retail': dict(
        archive='extracted/USA/BUST2.BIN', sha1='be2da351b8ec1098ff25f66da022da91063eb9a3', symbols=SELECT_SYMBOLS,
        entries=[dict(name='character_select', archive_entry=5, header=12, size=0x75FC, vram=0x8008F6C0, bss=0x28,
                      components=['Character Select'], text=[(0xAC, 0x69FC)])]),
    # Split reference for Dance View. The two reconstructed routines are
    # built and exercised by dance_view_diff.py; there is no overlay link yet.
    'dance_view_retail': dict(
        archive='extracted/USA/BUST2.BIN', sha1='cb85dc82151d2301e1b5400b73309353949f4ab9',
        symbols=['decomp/dance_view/symbols.csv'],
        entries=[dict(name='dance_view', archive_entry=6, header=12, size=0x2EFC, vram=0x8008F6C0,
                      components=['Dance View'], text=[(0x2C8, 0x2AAC)])]),
    # Retail USA Title and Options (BUST2.BIN row 2 at 8008F6C0): the ranking screen and name entry are C
    # (2026-12-23), the rest is assembly and there is no overlay link; `report` scores the C.
    'title_retail': dict(
        archive='extracted/USA/BUST2.BIN', sha1='b0db1e6630a4f9ce70a3060a2947ae0a60c5e1b4',
        symbols=['decomp/title/symbols.csv'], function_sections=True, cflags=(),
        rodata_vram=0x8008F6DC,       # the ranking unit's four jump tables
        entries=[dict(name='title', archive_entry=2, header=12, size=0xE0E9, vram=0x8008F6C0,
                      components=['Title and Options'], text=[(0x26C, 0xC4B8)])]),
    # Retail USA Game Flow (mode 0, BUST2.BIN entry 4 at 8008F6C0), the retail-path decompilation (2026-11-25).
    # The body is 0xF73B bytes (not a word multiple): split with one zero pad byte, compared without it.
    # Layout (decomp/game_flow/coverage.md): jump tables and strings 0..0x1A4, code 0x1A4..0xF260, data tables to
    # the end; the overlay's own BSS 8009EDFC..8009F3BC. Dbi_Install clears on to 801CC509 (the match arena and
    # package windows): those buffers stay fixed-address externals for now.
    'game_flow_retail': dict(
        archive='extracted/USA/BUST2.BIN', sha1='f6a3a5aaa7c44f9a0fed342655feb8ec6aa22963',
        # retail names first (2026-11-26 analysis pass; read before the CE component's symbols.csv)
        symbols=['decomp/game_flow/retail_symbols.csv', 'decomp/game_flow/symbols.csv'],
        entries=[dict(name='game_flow', archive_entry=4, header=12, size=0xF73B, vram=0x8008F6C0, bss=0x5C1,
                      components=['Game Flow'], text=[(0x1A4, 0xF260)])],
        movable=['game_flow'], function_sections=True,
        # the data tables and the overlay's BSS are C (2026-11-26): no split bytes are linked into the image
        data_source='src/game_flow_retail/game_flow_data.c',
        # the link inputs are committed (splat's script and the external addresses; every `split` refreshes
        # them): `build` needs only src/ and this folder, never the retail archive (2026-11-26)
        source_link='decomp/game_flow/link',
        compiler='psyq',   # links and behaves like retail since 2026-12-21 (tools/game_flow_diff.py)
        # closer to the retail compiler's block layout (GCC 2.95 keeps one epilogue): bodies fit their slots
        cflags=('-fno-reorder-blocks', '-fno-inline-small-functions', '-fno-inline-functions-called-once',
                '-fno-ipa-ra'),   # retail calls its routines (no cross-routine inlining); ABI-conformant saves
        # Entries used from outside the overlay keep their retail addresses (2026-11-25 scan of the USA executable
        # and every retail DBI_: state table 8004F778 states 14/15/18/19/22/23, executable jal sites, and 72
        # character-overlay copies calling Dancer_StartVibration). Everything else links where it fits.
        pin_functions=('GameFlow_Init', 'GameFlow_Update', 'VsMatch_Init', 'VsMatch_Update', 'Practice_Init',
                       'Practice_Update', 'Chart_Load', 'Hud_ResetMatchState', 'LoopSfx_StartPair',
                       'LoopSfx_UpdateFade', 'Match_ResetState', 'Match_UpdateFrame', 'Dancer_StartVibration',
                       # the four code pointers in the pinned data (jitter callbacks 8009EA9C, lamp-meter handlers
                       # 8009EB18) are data words too: the pop-up glyph routines read the tables around them as
                       # bytes (6-byte defs / delay rows walked by a large count), so they keep their retail values
                       # (2026-11-26)
                       'HudPopup_JitterGlyph', 'HudPopup_JitterNone', 'LampMeter_Update',
                       'LampMeter_UpdateMatchFinale'),
        # data tables + BSS stay at their retail addresses (own splat segment): raw references to them are fine
        pinned_sections=('.game_flow_data', '.game_flow_data_bss')),
}

GCC_FLAGS = ['-march=r3000', '-mtune=r3000', '-mabi=32', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G0',
             '-O2', '-std=gnu11', '-ffreestanding', '-fno-builtin', '-fno-common', '-fno-stack-protector',
             '-fno-unwind-tables', '-fno-asynchronous-unwind-tables', '-mno-shared', '-mno-gpopt',
             '-fno-toplevel-reorder']

# The retail compiler (PsyQ CC1PSX GCC 2.95.2) is the target. A program uses it once its C compiles with CC1PSX
# (C89, PsyQ-era syntax): set its PROGRAMS entry to compiler='psyq'. Until then it keeps GCC 12 ('gcc'), which can
# reproduce behaviour but never retail bytes.
COMPILER = 'psyq'
DEFAULT_PROGRAM_COMPILER = 'gcc'


def runtime_address(address):
    """The final address of a main-exe global named at its Studio address. The CE build relinks the
    executable's BSS after everything else (tools/relayout.py); the select group is split from, and
    installed into, those final files, while the names (symbols.csv, ce_c's bindings) use Studio
    addresses."""
    import relayout
    return relayout.linked(address)


def padded(entry):
    return entry['size'] + 3 & ~3


def entry_range(entry):
    return entry['vram'], entry['vram'] + entry['size'] + entry.get('bss', 0)


def ranges(program):
    return [entry_range(e) for e in PROGRAMS[program]['entries']]


def inside(program, address):
    return any(lo <= address < hi for lo, hi in ranges(program))


def owner(program, address):
    for entry in PROGRAMS[program]['entries']:
        lo, hi = entry_range(entry)
        if lo <= address < hi:
            return entry
    return None


def in_code(entry, address):
    off = address - entry['vram']
    return any(lo <= off < hi for lo, hi in entry['text'])


def matches_component(entry, component):
    return any(component.startswith(c) for c in entry['components'])


def work(program):
    return ROOT / 'BAG2_build/decomp' / program


def venv_python():
    return project_file('.venv_decomp/Scripts/python.exe')


def toolchain():
    folder = Path(os.environ['BAG2_MIPS_BIN']) if os.environ.get('BAG2_MIPS_BIN') else \
        project_file('tools/toolchains/psn00bsdk-0.24/bin')
    return {n: folder / f'mipsel-none-elf-{n}.exe' for n in ('gcc', 'as', 'ld', 'objcopy', 'objdump', 'nm')}


def psyq_cc1():
    env = os.environ.get('BAG2_PSYQ_CC1')
    if env:
        path = Path(env)
        if not path.exists():
            raise SystemExit(
                f'CC1PSX.EXE not found at {path} (from BAG2_PSYQ_CC1); place CC1PSX.EXE from PsyQ 4.6 at '
                'psyq/bin/CC1PSX.EXE or point BAG2_PSYQ_CC1 to it'
            )
        return path
    try:
        return project_file('psyq/bin/CC1PSX.EXE')
    except FileNotFoundError:
        raise SystemExit(
            'psyq/bin/CC1PSX.EXE not found; place CC1PSX.EXE from PsyQ 4.6 at psyq/bin/CC1PSX.EXE '
            '(or set BAG2_PSYQ_CC1)'
        )


def compile_psyq(source, obj, includes=(), defines=(), function_sections=False):
    """Compile a C unit with the retail PsyQ CC1PSX (GCC 2.95.2) + maspsx pipeline."""
    source, obj = Path(source), Path(obj)
    obj.parent.mkdir(parents=True, exist_ok=True)
    tools = toolchain()
    cc1 = psyq_cc1()
    unit_i = obj.with_suffix('.i')
    unit_s = obj.with_suffix('.s')
    unit_ms_s = obj.with_suffix('.ms.s')
    preprocess = [
        str(tools['gcc']), '-E', '-P', '-undef', '-D__GNUC__=2', '-Dmips', '-D__mips__', '-DPSX',
        *[d if d.startswith('-D') else f'-D{d}' for d in defines],
        *[arg for inc in includes for arg in ('-I', str(inc))],
        str(source), '-o', str(unit_i),
    ]
    subprocess.run(preprocess, cwd=ROOT, check=True)
    cc1_res = subprocess.run([str(cc1), '-quiet', '-O2', '-G0', str(unit_i), '-o', str(unit_s)],
                             cwd=ROOT, capture_output=True, text=True)
    if cc1_res.returncode != 0:
        detail = (cc1_res.stderr or cc1_res.stdout or '').strip()
        raise SystemExit(f'CC1PSX failed on {source} (exit {cc1_res.returncode}):\n{detail}' if detail
                         else f'CC1PSX failed on {source} (exit {cc1_res.returncode})')
    maspsx = ROOT / 'tools/maspsx/maspsx.py'
    ms_res = subprocess.run(
        [sys.executable, str(maspsx), '--aspsx-version=2.86', '--expand-div', str(unit_s)],
        cwd=ROOT, capture_output=True, text=True, check=True, stdin=subprocess.DEVNULL,
    )
    asm = split_text_sections(ms_res.stdout) if function_sections else ms_res.stdout
    unit_ms_s.write_text(asm, encoding='utf-8')
    subprocess.run(
        [str(tools['as']), '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-O1', '-G0',
         *[arg for inc in includes for arg in ('-I', str(inc))], str(unit_ms_s), '-o', str(obj)],
        cwd=ROOT, check=True,
    )
    if function_sections:
        # PSYLINK places sections on 4-byte boundaries: the 8-byte alignment of jump tables is relative to the
        # start of the object's own rodata, not to the final address.
        subprocess.run([str(tools['objcopy']), '--set-section-alignment', '.rodata=4', str(obj)], check=True)


def entry_bytes(program):
    """[(entry, bytes)] in group order, read from the configured archive."""
    from bust2inv import table
    spec = PROGRAMS[program]
    archive = project_file(spec['archive']).read_bytes()
    result = []
    for entry in spec['entries']:
        offset, size = table(archive)[entry['archive_entry']]
        data = archive[offset + entry['header']:offset + size]
        assert len(data) == entry['size'], f'{entry["name"]}: entry is {len(data):#x} bytes, config says {entry["size"]:#x}'
        data += bytes(padded(entry) - len(data))           # retail Game Flow's body ends mid-word
        result.append((entry, data))
    return result


C_NAME = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
# Element sizes for the data types named in symbols.csv (from the readable headers' layout asserts).
TYPE_SIZES = {'char': 1, 'uchar': 1, 'short': 2, 'ushort': 2, 'int': 4, 'uint': 4, 'pointer': 4,
              'SelectColor': 4, 'SelectIconUV': 4, 'SelectNameLabel': 8, 'SelectProfile': 12, 'TimSprite': 48}
DATA_KIND = re.compile(r'^data (\w+)(?:\[(\d+)\])?$')


def data_size(kind):
    match = DATA_KIND.match(kind.strip())
    if not match or match.group(1) not in TYPE_SIZES:
        return None
    return TYPE_SIZES[match.group(1)] * int(match.group(2) or 1)


def ce_c_symbols(program):
    """address -> (name, kind) for code ce_c.py compiled into this group, read from its linked ELF.

    The same RAM also holds other overlays' compiled C at other times (Options, Game Flow), so only sections
    owned by this group's routines count: .fn.<Owner> for an owner named in this group, the select cave
    (.text) and relocated bodies (.code.<Name>) that land in this group's code."""
    spec = PROGRAMS[program]
    if not spec.get('ce_c_elf'):
        return {}
    import ce_c_functions
    owners = set()
    for path in spec['symbols']:
        for row in csv.DictReader(open(ROOT / path, encoding='utf-8')):
            entry = owner(program, int(row['address'], 16)) if row['address'].strip() else None
            if entry and matches_component(entry, row['component']):
                owners.add(row['name'])
    owners |= {n for n in ce_c_functions.IN_PLACE
               if ce_c_functions.in_place_component(n) in ('Character Select', 'Select Extension',
                                                             'CE Select Assets and Hooks')}
    listing = subprocess.run([str(toolchain()['objdump']), '-t', str(project_file(spec['ce_c_elf']))],
                             capture_output=True, text=True, check=True).stdout
    result = {}
    for line in listing.splitlines():
        parts = line.split()
        if len(parts) < 6:
            continue
        section = parts[-3]
        ok = section == '.text' or section.startswith('.code.') or \
            (section.startswith('.fn.') and section[4:] in owners)
        if not ok:
            continue
        address, flags, name = int(parts[0], 16), parts[2:-3], parts[-1]
        entry = owner(program, address)
        if not entry or not C_NAME.match(name) or name.startswith('.'):
            continue
        if 'F' in flags and in_code(entry, address):
            result[address] = (name, 'func')
        elif 'O' in flags:
            result.setdefault(address, (name, int(parts[-2], 16) or None))
    return result


def symbol_rows(program):
    """name -> (address, kind, component): compiled CE C names first, then the decomp folders' symbols.csv.

    A symbols.csv function whose name the compiled C now uses elsewhere (its body was moved and the old
    entry became a jump) is kept as <name>_entry."""
    spec = PROGRAMS[program]
    seen = {}
    for address, (name, kind) in ce_c_symbols(program).items():
        seen[address] = (name, kind, owner(program, address)['components'][0])
    if spec.get('ce_c_units'):
        # ce_c's own bindings name more of the group (strings s_MALE.., CE_BurgerDog_SetupNativeLabel).
        import ce_c_functions as F
        for name, (component, address, size, kind) in F.BINDINGS.items():
            entry = owner(program, address)
            if entry and matches_component(entry, component) and address not in seen and C_NAME.match(name):
                seen[address] = (name, 'func' if kind == 'function' else (size if size % 4 == 0 else None),
                                 component)
    elf_names = {name for name, _kind, _component in seen.values()}
    for path in spec['symbols']:
        for row in csv.DictReader(open(ROOT / path, encoding='utf-8')):
            name, address = row['name'].strip(), int(row['address'], 16)
            if not C_NAME.match(name) or address < 0x80000000 or 'fragment' in row['kind']:
                continue                       # fragments: mid-function labels; splat finds branch targets itself
            kind = 'func' if row['kind'].startswith('function') else data_size(row['kind'])
            if address in seen and seen[address][0] == name:
                continue
            if name in elf_names:
                name += '_entry'
            seen.setdefault(address, (name, kind, row['component']))
    names = {}
    for address, (name, kind, component) in sorted(seen.items()):
        if name not in names:                 # same name at two addresses (CE copies): keep the first
            names[name] = (address, kind, component)
    return names


def data_pointer_targets(program, images, named):
    """Words in data that point into this group but not at a named symbol (string tables etc.).

    spimdisasm only symbolizes a data word when its target is a known symbol start, so every other pointer
    would stay a raw number and break as soon as the program relinks. Each target gets a D_ label."""
    targets = set()
    for entry, data in images:
        for off in range(0, len(data) - 3, 4):
            if in_code(entry, entry['vram'] + off):
                continue
            word = int.from_bytes(data[off:off + 4], 'little')
            if inside(program, word) and word not in named and not in_code(owner(program, word), word):
                targets.add(word)
    return sorted(targets)


def jump_table_targets(program, images):
    """Case labels: code addresses held by the words of the read-only data before the first code range
    (retail programs with jumptable_labels: GCC's switch tables live there). They are labels inside their
    routine, never routine starts, although a case often follows a `j` and its delay slot."""
    if not PROGRAMS[program].get('jumptable_labels'):
        return set()
    found = set()
    for entry, data in images:
        for off in range(0, entry['text'][0][0], 4):
            word = int.from_bytes(data[off:off + 4], 'little')
            if in_code(entry, word) if owner(program, word) is entry else False:
                found.add(word)
    return found


def function_starts(images):
    """Unnamed function entries in code: a stack-frame `addiu $sp, $sp, -N` right after the end of the
    previous routine (`jr $ra` or `j` plus its delay slot) or after zero padding. CE hand-written code
    packs several routines together, and spimdisasm otherwise merges or drops them."""
    starts = []
    for entry, data in images:
        for lo, hi in entry['text']:
            for off in range(lo + 8, hi, 4):
                word = int.from_bytes(data[off:off + 4], 'little')
                if word >> 16 != 0x27BD or not (word & 0x8000):
                    continue
                before = int.from_bytes(data[off - 8:off - 4], 'little')
                previous = int.from_bytes(data[off - 4:off], 'little')
                if before == 0x03E00008 or before >> 26 == 2 or previous == 0:
                    starts.append(entry['vram'] + off)
    return starts


def write_symbols(program, images):
    lines = []
    rows = symbol_rows(program)
    for name, (address, kind, component) in sorted(rows.items(), key=lambda x: x[1][0]):
        entry = owner(program, address)
        if entry and not matches_component(entry, component):
            continue                          # another program's name at an address this group also uses
        if not entry and any(matches_component(e, component) for e in PROGRAMS[program]['entries']):
            continue                          # stale name of ours outside the snapshot
        if not entry and PROGRAMS[program].get('relinked_exe'):
            address = runtime_address(address)
        attrs = (' type:func' if kind == 'func' else f' size:0x{kind:X}' if kind else '') + \
            ('' if entry else ' dont_allocate:True')
        # Word-sized view of word-aligned data tables. Otherwise spimdisasm types a table by how the code
        # reads it (halfword loads in compiled CE C) and emits pointers inside it as raw .short pairs.
        if entry and isinstance(kind, int) and kind % 4 == 0 and address % 4 == 0 and not in_code(entry, address) \
                and address - entry['vram'] >= entry['text'][0][0]:
            attrs += ' type:u32'
        lines.append(f'{name} = 0x{address:08X};' + (f' //{attrs}' if attrs else ''))
    named = {address for address, _kind, _component in rows.values()}
    for address in sorted(jump_table_targets(program, images) - named):
        lines.append(f'jtbl_{address:08X} = 0x{address:08X}; // type:jtbl_label')
        named.add(address)
    for address in function_starts(images):
        if address not in named:
            lines.append(f'func_{address:08X} = 0x{address:08X}; // type:func')
            named.add(address)
    for address in data_pointer_targets(program, images, named):
        lines.append(f'D_{address:08X} = 0x{address:08X};')  # pointed to by data
    (work(program) / 'symbol_addrs.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return len(lines)


def split(program, rebase=False):
    out = work(program)
    out.mkdir(parents=True, exist_ok=True)
    images = entry_bytes(program)
    data = b''.join(d for _e, d in images)
    config = ROOT / 'decomp/splat' / f'{program}.yaml'
    text = config.read_text(encoding='utf-8')
    recorded = re.search(r'^sha1: (\w+)', text, re.M).group(1)
    current = hashlib.sha1(data).hexdigest()
    if PROGRAMS[program]['sha1'] and current != PROGRAMS[program]['sha1']:
        raise SystemExit(f'{program}: the bytes differ from the expected release')
    if recorded != current:
        if not (rebase or recorded == 'none'):
            raise SystemExit(
                f'{program}: the CE build now has different bytes ({current}) than the snapshot this source was '
                f'split from ({recorded}).\nRe-split with --rebase: assembly is regenerated from the new bytes; '
                'functions already converted to C in src/ stay as they are (check that the CE build did not '
                'change them).')
        config.write_text(re.sub(r'^sha1: \w+', f'sha1: {current}', text, count=1, flags=re.M), encoding='utf-8')
        print(f'{program}: snapshot {recorded} -> {current}')
    (out / 'baserom.bin').write_bytes(data)
    count = write_symbols(program, images)
    print(f'{count} named symbols')
    run_splat(program, config)
    write_external_addresses(program)
    freeze_link(program)


EXTERNAL_FILES = ('undefined_funcs_auto.txt', 'undefined_syms_auto.txt', 'undefined_extra.txt')


def freeze_link(program):
    """Programs with source_link: copy the split's link inputs (splat's linker script, the addresses of every
    external name) into the committed folder, so that `build` runs from a checkout without the archive."""
    folder = PROGRAMS[program].get('source_link')
    if not folder:
        return
    out, target = work(program), ROOT / folder
    target.mkdir(parents=True, exist_ok=True)
    files = {f'{program}.ld': (out / f'{program}.ld').read_text(encoding='utf-8'),
             'externals.ld': ''.join(f'/* {n} */\n' + (out / n).read_text(encoding='utf-8') for n in EXTERNAL_FILES)}
    for name, text in files.items():
        path = target / name
        text = text.replace('\r\n', '\n')
        if not path.exists() or path.read_bytes().decode('utf-8') != text:
            path.write_bytes(text.encode('utf-8'))
            print(f'updated {path.relative_to(ROOT).as_posix()} (commit it)')


def word_at(program, address):
    """The split snapshot's word at a group address (None outside the group)."""
    data, base = (work(program) / 'baserom.bin').read_bytes(), 0
    for entry in PROGRAMS[program]['entries']:
        if entry['vram'] <= address < entry['vram'] + entry['size']:
            off = base + address - entry['vram']
            return int.from_bytes(data[off:off + 4], 'little')
        base += padded(entry)
    return None


def run_splat(program, config, passes=4):
    """Run splat, then fix what only shows up in its output, and run it again:
    - a function that is also a branch target gets a local .L name, which C cannot include: name it func_;
    - a mid-function address reached from another file (CE hooks returning into select code, `j 80092ED0`)
      is a local .L label there, invisible to the other file: give it a global label L_<addr>;
    - an address after a `jr`/`j` reached only from another file (a routine tail whose prologue is
      elsewhere) is a routine of its own: func_<addr>.
    splat writes its C listing into BAG2_build/decomp/<program>/generated_src, never into src/: it only
    emits assembly for functions an existing C file lists, so it must always start from a fresh listing.
    sync_sources() then creates missing src files and reports how existing ones differ."""
    out = work(program)
    generated = out / 'generated_src'
    text = config.read_text(encoding='utf-8')
    text = re.sub(r'^(\s*)base_path: .*$', r'\1base_path: ../../..', text, count=1, flags=re.M)
    text = re.sub(r'^(\s*)src_path: .*$', rf'\1src_path: BAG2_build/decomp/{program}/generated_src', text, count=1,
                  flags=re.M)
    staged = out / 'splat.yaml'
    staged.write_text(text, encoding='utf-8')
    jump_cases = jump_table_targets(program, entry_bytes(program))
    for _ in range(passes):
        for path in list((out / 'asm').rglob('*.s')) + list(generated.glob('*.c')):
            path.unlink()
        subprocess.run([str(venv_python()), '-m', 'splat', 'split', str(staged)], cwd=ROOT, check=True)
        files = list((out / 'asm').rglob('*.s'))
        local_funcs = sorted(p.stem[2:] for p in files if p.name.startswith('.L') and int(p.stem[2:], 16) not in jump_cases)
        if PROGRAMS[program].get('jumptable_labels'):
            # spimdisasm starts a routine at a jump-table target that follows a `j`; when the jump tables in the
            # rodata file are its only users it is a case label of the switch: declare it so (jtbl_label).
            data_text = ''.join(p.read_text(encoding='utf-8') for p in files if 'asm/data' in p.as_posix())
            code_text = ''.join(p.read_text(encoding='utf-8') for p in files if 'asm/data' not in p.as_posix())
            cases = [a for a in local_funcs if f'.L{a}' in data_text and
                     not re.search(rf'(?:jal|jalr)\s+\.L{a}\b', code_text)]
            if cases:
                with open(out / 'symbol_addrs.txt', 'a', encoding='utf-8') as f:
                    for a in cases:
                        f.write(f'jtbl_{a} = 0x{a}; // type:jtbl_label\n')
                continue
        defined, referenced, present = {}, {}, set()
        for path in files:
            body = path.read_text(encoding='utf-8')
            for name in re.findall(r'^\s*(\.?\w+):\s*$', body, re.M):
                defined.setdefault(name, set()).add(path)
            for name in re.findall(r'^(?:glabel|dlabel|alabel|jlabel) (\.?\w+)', body, re.M):
                defined.setdefault(name, set()).add(path)
            for name in re.findall(r'(?<![\w.])(\.L[0-9A-F]{8}|func_[0-9A-F]{8}|D_[0-9A-F]{8}|L_[0-9A-F]{8})\b', body):
                referenced.setdefault(name, set()).add(path)
            present |= {int(a, 16) for a in re.findall(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', body)}
        labels, starts, cases = set(), set(), set()
        for name, users in referenced.items():
            address = int(name[-8:], 16)
            if not inside(program, address) or name[2:] in local_funcs or address in jump_cases:
                continue
            homes = defined.get(name, set())
            if not homes or (name.startswith('.L') and users - homes):
                # Right after a `jr $ra` / `j` and its delay slot, this is the start of a block of its own
                # (e.g. a routine tail whose prologue lives in another program): a routine, not a label.
                before = word_at(program, address - 8)
                headless = before == 0x03E00008 or (before is not None and before >> 26 == 2)
                called = name.startswith('func_')       # spimdisasm names jal targets func_: a routine entry
                # Reached only from data (a jump table in the rodata file): a case label inside its routine,
                # however it starts (compiled switch cases follow a `j` + delay slot too). Retail programs.
                from_data = all('asm/data' in u.as_posix() for u in users)
                if from_data and PROGRAMS[program].get('jumptable_labels') and not any(
                        re.search(rf'\bjal\s+{re.escape(name)}\b', u.read_text(encoding='utf-8')) for u in files
                        if 'asm/data' not in u.as_posix()):
                    cases.add(address)
                    continue
                (starts if headless or called or address not in present else labels).add(address)
        if not local_funcs and not labels and not starts and not cases:
            # spimdisasm writes the user labels as plain local labels; other files need them global.
            for path in files:
                body = path.read_text(encoding='utf-8')
                fixed = re.sub(r'^(\s*)(L_[0-9A-F]{8}):\s*$', r'\1.global \2\n\1\2:', body, flags=re.M)
                if 'nonmatchings' in path.as_posix():
                    # A function with migrated rodata (its jump tables) returns to `.text` after them: keep the
                    # body in its own .text.<name> section (include_asm.h), or the link moves it to the end.
                    fixed = re.sub(r'^(\s*)\.section \.text\s*$', rf'\1.section .text.{path.stem},"ax",@progbits',
                                   fixed, flags=re.M)
                if fixed != body:
                    path.write_text(fixed, encoding='utf-8')
            sync_sources(program)
            return
        known = (out / 'symbol_addrs.txt').read_text(encoding='utf-8')
        # an address first taken for a mid-routine label but then called (jal) is a routine entry
        kept = [l for l in known.splitlines(True)
                if not any(l.startswith(f'L_{a:08X} =') for a in starts)]
        known = ''.join(kept)
        (out / 'symbol_addrs.txt').write_text(known, encoding='utf-8')
        with open(out / 'symbol_addrs.txt', 'a', encoding='utf-8') as f:
            for line in ([f'func_{a} = 0x{a}; // type:func\n' for a in local_funcs] +
                         [f'L_{a:08X} = 0x{a:08X}; // type:label\n' for a in sorted(labels)] +
                         [f'jtbl_{a:08X} = 0x{a:08X}; // type:jtbl_label\n' for a in sorted(cases)] +
                         [f'func_{a:08X} = 0x{a:08X}; // type:func\n' for a in sorted(starts)]):
                if f'= 0x{line.split("0x")[1].split(";")[0]};' not in known:
                    f.write(line)
    raise SystemExit(f'{program}: splat output still has unresolved labels after {passes} passes')


def sync_sources(program):
    """Copy splat's fresh C listing into src/<program> for files that do not exist yet. Existing files are
    the source of truth and are never rewritten; check_sources() reports what they lack."""
    target = ROOT / 'src' / program
    target.mkdir(parents=True, exist_ok=True)
    for path in sorted((work(program) / 'generated_src').glob('*.c')):
        dest = target / path.name
        if not dest.exists():
            dest.write_text(path.read_text(encoding='utf-8'), encoding='utf-8')
            print(f'created {dest.relative_to(ROOT)}')


def write_external_addresses(program):
    """splat's undefined_*_auto lists miss targets reached only by `j` (CE code jumps into other programs).
    Define every auto-named address outside this group at its fixed address."""
    out = work(program)
    known = set()
    for name in ('undefined_funcs_auto.txt', 'undefined_syms_auto.txt'):
        known |= set(re.findall(r'^(\w+) =', (out / name).read_text(encoding='utf-8'), re.M))
    found = set()
    for path in (out / 'asm').rglob('*.s'):
        found |= set(re.findall(r'\b((?:func|D|jtbl)_([0-9A-F]{8}))\b', path.read_text(encoding='utf-8')))
    lines = [f'{name} = 0x{address};' for name, address in sorted(found)
             if name not in known and not inside(program, int(address, 16))]
    (out / 'undefined_extra.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def check_sources(program, compiled_elsewhere=frozenset()):
    """Each extracted block must be used exactly once: INCLUDE_ASM/INCLUDE_RODATA or a C definition."""
    import ce_c_functions
    blocks = {p.stem for p in (work(program) / 'asm/nonmatchings').glob('*/*.s')}
    used, defined = [], set()
    for path in sorted((ROOT / 'src' / program).glob('*.c')):
        text = path.read_text(encoding='utf-8')
        used += re.findall(r'^INCLUDE_(?:ASM|RODATA)\([^,]+,\s*"[^"]+",\s*(\w+)\)', text, re.M)
        defined |= ce_c_functions.defined_functions(text)
        # data and rodata written in C (a top-level definition with an initializer) cover their split block too
        defined |= set(re.findall(r'^(?:const\s+)?[A-Za-z_][\w \t]*?[\s\*]+(\w+)\s*(?:\[[^\]]*\]\s*)*'
                                  r'(?:__attribute__\(\(.*?\)\)\s*)?(?:ALIGNED\s*)?=', text, re.M))
    defined |= set(compiled_elsewhere)
    problems = [f'{n} is included twice' for n in sorted({n for n in used if used.count(n) > 1})]
    problems += [f'{n} is both INCLUDE_ASM and C' for n in sorted(defined & set(used))]
    problems += [f'{n}.s does not exist (re-run split?)' for n in sorted(set(used) - blocks)]
    problems += [f'{n} is in the assembly but neither included nor defined in C'
                 for n in sorted(blocks - set(used) - defined)]
    if problems:
        raise SystemExit(f'{program}: source does not cover the program exactly:\n  ' + '\n  '.join(problems))


def check_source_only(program):
    """Coverage without the split (source_link programs): nothing may still include extracted assembly or
    rodata; that the C covers the whole program is then shown by the image matching the release hash."""
    for path in sorted((ROOT / 'src' / program).glob('*.c')):
        left = re.findall(r'^INCLUDE_(?:ASM|RODATA)\([^,]+,\s*"[^"]+",\s*(\w+)\)', path.read_text(encoding='utf-8'),
                          re.M)
        if left:
            raise SystemExit(f'{program}: {path.name} still includes split blocks ({", ".join(left[:5])}): run '
                             '`split` first (needs the retail archive)')


def report_build_hash(program, group):
    """source_link programs: compare the built group with the committed hash of the last verified build."""
    link = PROGRAMS[program].get('source_link')
    if not link:
        return
    current = hashlib.sha256(group).hexdigest()
    path = ROOT / link / 'build.sha256'
    recorded = path.read_text(encoding='utf-8').split()[0] if path.is_file() else None
    if recorded == current:
        print(f'{program}: reproduces the verified build ({link}/build.sha256 {current[:16]}...)')
    else:
        print(f'{program}: build sha256 {current} differs from the verified build in {link}/build.sha256 '
              f'({(recorded or "none")[:16]}...): verify it, then record it with `record-build {program}`')


def compile_objects(program, ld, compiler):
    """Compile (or assemble) every object file the linker script names."""
    out = work(program)
    tools = toolchain()
    data_source = PROGRAMS[program].get('data_source')
    for obj in sorted(set(re.findall(r'(BAG2_build/decomp/[^\s()]+\.o)', ld))):
        target = ROOT / obj
        source = ROOT / obj[len(f'BAG2_build/decomp/{program}/build/'):-2]
        if source.parent == out / 'generated_src':
            source = ROOT / 'src' / program / source.name     # splat's listing names; the real source is src/
        target.parent.mkdir(parents=True, exist_ok=True)
        if source.suffix == '.c':
            includes = [ROOT / 'include', out, ROOT / 'src' / program]
            if compiler == 'psyq':
                defines = [f[2:] for f in PROGRAMS[program].get('cflags', ()) if f.startswith('-D')]
                compile_psyq(source, target, includes, defines,
                             function_sections=PROGRAMS[program].get('function_sections', False))
                continue
            command = [str(tools['gcc']), *GCC_FLAGS,
                       *(['-ffunction-sections'] if PROGRAMS[program].get('function_sections') else []),
                       *PROGRAMS[program].get('cflags', ()),
                       # data in C keeps its definition order (the retail layout), all-zero tables included
                       *(['-fno-toplevel-reorder', '-fno-zero-initialized-in-bss']
                         if obj.endswith(f'{data_source}.o') else []),
                       *[arg for inc in includes for arg in ('-I', str(inc))],
                       '-c', str(source), '-o', str(target)]
        elif source.suffix == '.s':
            command = [str(tools['as']), '-march=r3000', '-mabi=32', '-msoft-float', '-EL', '-G0',
                       '-no-pad-sections', '-I', str(ROOT / 'include'), '-I', str(out), str(source), '-o', str(target)]
        else:
            raise ValueError(f'no rule for {obj}')
        subprocess.run(command, cwd=ROOT, check=True)


def build(program, require_match=False, compiler=None):
    if compiler is None:
        compiler = PROGRAMS[program].get('compiler', DEFAULT_PROGRAM_COMPILER)
    if compiler not in ('psyq', 'gcc'):
        raise ValueError(f'unknown compiler: {compiler}')
    out = work(program)
    out.mkdir(parents=True, exist_ok=True)
    tools = toolchain()
    link = PROGRAMS[program].get('source_link')
    # source_link programs build from the committed link inputs; a split (needed by the differential harness) is
    # only compared against when --match asks for it
    source_mode = bool(link) and not require_match
    split_present = not source_mode and (out / 'asm').is_dir() and (out / 'undefined_extra.txt').is_file()
    if not split_present and not link:
        split(program)                        # fresh checkout: the assembly is regenerated by the split
        split_present = True
    replaced, swallowed = {}, {}
    if PROGRAMS[program].get('ce_c_units'):
        replaced, swallowed = ce_c_replacements(program, compile_ce_c_units(program))
        localize_unused(program, replaced)
        write_bindings(program, replaced)
        write_inner_labels(program, replaced, swallowed)
    if split_present:
        check_sources(program, set(replaced) | set(swallowed))
    else:
        check_source_only(program)
    if link:
        # the committed link inputs; a present split must agree with them (else `split` was not re-run after a
        # rename, or its refresh was not committed)
        ld = (ROOT / link / f'{program}.ld').read_text(encoding='utf-8')
        externals = [ROOT / link / 'externals.ld']
        if split_present:
            fresh = ''.join(f'/* {n} */\n' + (out / n).read_text(encoding='utf-8') for n in EXTERNAL_FILES)
            if fresh.replace('\r\n', '\n') != externals[0].read_text(encoding='utf-8') or \
                    (out / f'{program}.ld').read_text(encoding='utf-8') != ld:
                raise SystemExit(f'{program}: {link} differs from the split: run `split` and commit {link}')
    else:
        ld = (out / f'{program}.ld').read_text(encoding='utf-8')
        externals = [out / n for n in EXTERNAL_FILES]
    data_source = PROGRAMS[program].get('data_source')
    if data_source:
        # the program's data and BSS are written in C: link that object where splat put the split's data objects
        c_object = f'BAG2_build/decomp/{program}/build/{data_source}.o'
        ld, n = re.subn(rf'BAG2_build/decomp/{program}/build/BAG2_build/decomp/{program}/asm/data/[^\s()]+\.s\.o',
                        c_object, ld)
        if not n:
            raise SystemExit(f'{program}: data_source set but the linker script has no asm/data objects')
    elf = out / f'{program}.elf'
    # a build that fails must not leave the previous program behind for the harness or the match report
    for old in (elf, *(out / f'{e["name"]}.bin' for e in PROGRAMS[program]['entries'])):
        old.unlink(missing_ok=True)
    compile_objects(program, ld, compiler)
    script = linker_script(program, ld, replaced, swallowed)
    subprocess.run([str(tools['ld']), '-EL', '-nostdlib', '--no-check-sections', '--emit-relocs', '-T', str(script),
                    *[a for p in externals + ([out / 'ce_c_bindings.ld', out / 'inner_labels.ld'] if replaced else [])
                      for a in ('-T', str(p))],
                    '-Map', str(out / f'{program}.map'), '-o', str(elf)], cwd=ROOT, check=True)
    sections = elf_sections(elf)
    built = entry_images(program, elf, sections)
    loose = relocation_audit(program, elf, sections)
    for line in loose[:20]:
        print('  not relocatable:', line)
    if loose:
        print(f'{program}: {len(loose)} address(es) are raw numbers, not symbols: moving code would break them')
    failed = bool(loose)
    if source_mode or not (out / 'baserom.bin').is_file():
        # no split here (source_link build): the release's SHA-1 stands in for its bytes, and the committed hash of
        # the last verified build (<link>/build.sha256) shows whether this checkout reproduces it
        group = b''.join(built[e['name']] for e in PROGRAMS[program]['entries'])
        for entry in PROGRAMS[program]['entries']:
            (out / f'{entry["name"]}.bin').write_bytes(built[entry['name']])
        expected_sha1 = PROGRAMS[program]['sha1']
        if expected_sha1 and hashlib.sha1(group).hexdigest() == expected_sha1:
            print(f'{program}: OK, byte-identical to the release (SHA-1 {expected_sha1}, {len(group):#x} bytes)')
            return 1 if failed else 0
        print(f'{program}: built from source without the split; not byte-identical to the release (expected for a '
              'functional decompilation)')
        report_build_hash(program, group)
        return 1 if failed or require_match else 0
    reference = (out / 'baserom.bin').read_bytes()
    offset = 0
    for entry in PROGRAMS[program]['entries']:
        expected = reference[offset:offset + padded(entry)]
        offset += padded(entry)
        image = built[entry['name']]
        (out / f'{entry["name"]}.bin').write_bytes(image)
        if image == expected:
            print(f'{entry["name"]}: OK, byte-identical to the split bytes ({len(image):#x} bytes)')
            continue
        failed |= require_match
        diffs = [i for i in range(min(len(image), len(expected))) if image[i] != expected[i]]
        print(f'{entry["name"]}: built from source; differs from the split bytes ({len(image):#x} vs '
              f'{len(expected):#x} bytes, {len(diffs)} differing in the common part). Expected once C replaces '
              'assembly.')
        for i in diffs[:4]:
            print(f'  first differences: {entry["vram"] + i:08X}: built {image[i]:02X} split {expected[i]:02X}')
    report_build_hash(program, b''.join(built[e['name']] for e in PROGRAMS[program]['entries']))
    return 1 if failed else 0


def link_at_retail(program, retail):
    """Link the program's C once more with every function at its own retail address, for the match report.

    In the playable link a function of another length moves the ones after it, so every call to them would count
    as a difference. Here the functions may overlap, and all other symbols get their retail addresses from the
    split, so a function's bytes depend on its own code only. Returns (elf, {name: (file offset, size)})."""
    out = work(program)
    entry = PROGRAMS[program]['entries'][0]
    ld = (out / f'{program}.ld').read_text(encoding='utf-8')
    objects = sorted(set(re.findall(r'(BAG2_build/decomp/\S+?\.c\.o)\(\.text\);', ld)))
    defined = set()
    for obj in objects:
        listing = subprocess.run([str(toolchain()['nm']), '--defined-only', str(ROOT / obj)], capture_output=True,
                                 text=True, check=True).stdout
        defined |= {line.split()[-1] for line in listing.splitlines()}
    symbols = {}
    for name in ('symbol_addrs.txt', *EXTERNAL_FILES):
        for m in re.finditer(r'^(\w+) = (0x[0-9A-Fa-f]+);', (out / name).read_text(encoding='utf-8'), re.M):
            symbols.setdefault(m.group(1), m.group(2))
    each = lambda sections: ' '.join(f'{o}({sections})' for o in objects)
    script = [f'{n} = {a};' for n, a in symbols.items() if n not in defined and n not in retail]
    # The overlay ID word (.overlay_id) starts the overlay; CC1PSX's jump tables and strings follow it.
    script += ['SECTIONS', '{', f'    .overlay_id_c 0x{entry["vram"]:X} : {{ {each(".overlay_id")} }}',
               f'    .rodata_c 0x{PROGRAMS[program].get("rodata_vram", entry["vram"] + 4):X} : '
               f'{{ {each(".rodata .rodata.*")} }}']
    script += [f'    .match.{n} 0x{a:X} : {{ {each(f".text.{n}")} }}' for n, (a, _s) in retail.items()]
    # helpers retail does not have as functions of their own: out of the way, inside jal range
    script += [f'    .rest 0x80200000 : {{ {each(".text .text.* .data .data.* .bss .bss.* COMMON")} }}',
               '    /DISCARD/ : { *(*) }', '}']
    path, elf = out / 'match.ld', out / 'match.elf'
    path.write_text('\n'.join(script) + '\n', encoding='utf-8')
    subprocess.run([str(toolchain()['ld']), '-EL', '-nostdlib', '--no-check-sections', '-T', str(path),
                    '-o', str(elf)], cwd=ROOT, check=True)
    listing = subprocess.run([str(toolchain()['objdump']), '-h', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    built = {}
    for line in listing.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit() and p[1].startswith('.match.'):
            built[p[1][len('.match.'):]] = (int(p[5], 16), int(p[2], 16))
    return elf, built


def match_functions(program, compiler=None):
    """Score every retail function against the C, compiled with the retail compiler, and write match_report.json."""
    entries = PROGRAMS[program]['entries']
    if len(entries) != 1:
        raise SystemExit(f'{program}: report supports single-entry programs only ({len(entries)} entries)')
    out = work(program)
    baserom = out / 'baserom.bin'
    if not (baserom.is_file() and (out / 'asm/nonmatchings').is_dir()):
        raise SystemExit(f'{program}: no split in {out}; run `split` first')
    ld = (out / f'{program}.ld').read_text(encoding='utf-8')
    compile_objects(program, '\n'.join(re.findall(r'BAG2_build/decomp/\S+?\.c\.o\(\.text\);', ld)), compiler or COMPILER)
    retail = function_ranges.split_functions(out / 'asm/nonmatchings')
    elf, built = link_at_retail(program, retail)
    functions = function_ranges.report_functions(retail, entries[0]['vram'], built)
    rows = match_report.compare(baserom.read_bytes(), elf.read_bytes(), functions)
    print(match_report.format_table(rows))
    (out / 'match_report.json').write_bytes(match_report.format_json(rows).encode('utf-8'))
    # tracked: tools/progress.py counts the exact functions from it
    component = ROOT / 'decomp' / program.removesuffix('_retail')
    if component.is_dir():
        (component / 'byte_match.csv').write_bytes(match_report.format_csv(rows).encode('utf-8'))


def elf_sections(elf):
    """[(name, vma, size)] of the allocated output sections, in address order."""
    listing = subprocess.run([str(toolchain()['objdump']), '-h', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    result = []
    lines = listing.splitlines()
    for i, line in enumerate(lines):
        parts = line.split()
        if len(parts) >= 7 and parts[0].isdigit() and i + 1 < len(lines) and 'LOAD' in lines[i + 1]:
            result.append((parts[1], int(parts[3], 16), int(parts[2], 16)))
    return sorted(result, key=lambda s: s[1])


def entry_images(program, elf, sections):
    """name -> bytes of each entry: its output sections (splat segments) in address order, gaps zero-filled."""
    out = work(program)
    images = {}
    for entry in PROGRAMS[program]['entries']:
        mine = [s for s in sections if owner(program, s[1]) is entry or s[1] == entry['vram']]
        image = bytearray()
        for name, vma, size in mine:
            blob = out / f'section{name}.bin'
            subprocess.run([str(toolchain()['objcopy']), '-O', 'binary', '-j', name, str(elf), str(blob)], check=True)
            gap = vma - entry['vram'] - len(image)
            if gap < 0:
                raise SystemExit(f'{entry["name"]}: section {name} at {vma:08X} overlaps the previous one by {-gap:#x} '
                                 'bytes (this region is still pinned; see docs/DECOMP_PROJECT.md)')
            image += bytes(gap) + blob.read_bytes()
        images[entry['name']] = bytes(image)
    return images


CE_C_SOURCES_NOTE = 'C in decomp/character_select/readable (compiled as ce_c units)'


def compile_ce_c_units(program):
    """Compile the readable select units exactly as tools/ce_c_functions.py does (same compiler, flags,
    prototypes and -D<Name>=Native_<Name> bindings), each function in its own .text.<name> section.

    Returns {function name: object} for every compiled function. While ce_c.py still builds the disc
    from these files, they stay where they are and both builds compile the same source; the decomp
    build places each enabled function where its assembly was (see linker_script)."""
    import ce_c_functions as F
    out, tools = work(program), toolchain()
    folder = out / 'build' / 'ce_c'
    folder.mkdir(parents=True, exist_ok=True)
    # Mirrors ce_c_functions.compile_functions (keep in step with it).
    flags = ['-march=r3000', '-mtune=r3000', '-mabi=32', '-msoft-float', '-mno-abicalls',
             '-fno-pic', '-G0', '-Os', '-std=c11', '-ffreestanding', '-fno-builtin',
             '-fno-common', '-fno-stack-protector', '-fno-unwind-tables',
             '-fno-asynchronous-unwind-tables', '-ffunction-sections', '-fdata-sections',
             '-Werror=implicit-function-declaration', '-Werror=incompatible-pointer-types',
             '-include', str(F.PROTOTYPES),
             '-DBAG2_DECOMP_LINK']                    # new: in-group globals as symbols (bag2_select_externals.h)
    sources = [p for p in F.readable_sources() if p.name != 'select_extension_tables.c']
    defined_by_unit = {p.name: F.defined_functions(p.read_text(encoding='utf-8')) for p in sources}
    import port_registry
    owners = {}
    for source in sources:
        extra = ['-Dalloc_sprt=panels_alloc_sprt'] if source.name == 'select_panels.c' else []
        extra += F.native_aliases(source, defined_by_unit)
        extra += ['-fno-ipa-ra', f'-DSTAGE_RING_RANDOM_SLOT={len(port_registry.STAGE_RING) - 1}']
        obj = folder / (source.stem + '.o')
        subprocess.run([str(tools['gcc']), *flags, *extra, '-c', str(source), '-o', str(obj)], check=True)
        listing = subprocess.run([str(tools['objdump']), '-h', str(obj)], capture_output=True, text=True,
                                 check=True).stdout
        for name in re.findall(r'^\s*\d+\s+\.text\.(\w+)\s', listing, re.M):
            owners[name] = obj
    return owners


def ce_c_extents(program):
    """name -> (address, size) of every routine ce_c.py placed in this group (its linked ELF)."""
    spec = PROGRAMS[program]
    placed = {name for name, kind in ce_c_symbols(program).values() if kind == 'func'}
    listing = subprocess.run([str(toolchain()['objdump']), '-t', str(project_file(spec['ce_c_elf']))],
                             capture_output=True, text=True, check=True).stdout
    extents = {}
    for line in listing.splitlines():
        parts = line.split()
        if len(parts) >= 6 and 'F' in parts[2:-3] and parts[-1] in placed and inside(program, int(parts[0], 16)):
            extents[parts[-1]] = (int(parts[0], 16), int(parts[-2], 16))
    return extents


def ce_c_replacements(program, compiled):
    """Which assembly blocks are code ce_c.py compiled.

    replaced: name -> (object, folder) for a block named after a compiled function (from ce_c's linked
    ELF) whose body was compiled now. swallowed: name -> (routine, offset) for a further block that lies
    inside such a routine (the split cut it at a CE jump target); the C covers it, so it is dropped and
    its name becomes an alias at the same offset."""
    extents = ce_c_extents(program)
    blocks = {}
    for path in (work(program) / 'asm/nonmatchings').glob('*/*.s'):
        first = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', path.read_text(encoding='utf-8'))
        if first:
            blocks[path.stem] = (int(first.group(1), 16), path.parent.name)
    replaced = {n: (compiled[n], blocks[n][1]) for n in blocks if n in extents and n in compiled}
    swallowed = {}
    for name, (address, _folder) in blocks.items():
        if name in replaced:
            continue
        for routine in replaced:
            start, size = extents[routine]
            if start < address < start + size:
                swallowed[name] = (routine, address - start)
    return replaced, swallowed


def localize_unused(program, replaced):
    """The readable units also define their diagnostic (not enabled) routines, whose assembly stays in
    the build. Make those definitions local to their object, so the assembly's global symbol is the one
    every other file reaches; their sections are then discarded with the rest of the unit."""
    tools = toolchain()
    keep = set(replaced)
    for obj in sorted({o for o, _f in replaced.values()} |
                      set((work(program) / 'build' / 'ce_c').glob('*.o'))):
        listing = subprocess.run([str(tools['nm']), '-g', '--defined-only', str(obj)], capture_output=True,
                                 text=True, check=True).stdout
        names = [line.split()[-1] for line in listing.splitlines() if line.strip()]
        local = [n for n in names if n not in keep]
        # Static helpers that ce_c placed as routines of their own (rivals_refill, bit_count..) are blocks
        # here and may be named from other files (labels, bindings): make them global.
        listing = subprocess.run([str(tools['nm']), '--defined-only', str(obj)], capture_output=True,
                                 text=True, check=True).stdout
        statics = [p[-1] for p in (l.split() for l in listing.splitlines()) if len(p) == 3 and p[1] == 't'
                   and p[-1] in keep]
        flags = [f'--localize-symbol={n}' for n in local] + [f'--globalize-symbol={n}' for n in statics]
        if flags:
            subprocess.run([str(tools['objcopy']), *flags, str(obj)], check=True)


def write_inner_labels(program, replaced, swallowed):
    """Names that fell inside a routine now compiled from C (labels L_<addr>, and blocks the split cut
    at a CE jump target) have no counterpart in the C. Keep them at their old offset from the routine's
    start and report them: such a jump into the middle of a C function is only valid while that function
    is byte-identical to the snapshot."""
    out = work(program)
    extents = {n: e for n, e in ce_c_extents(program).items() if n in replaced}
    found = dict(swallowed)
    for line in (out / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r'(L_[0-9A-F]{8}) = 0x([0-9A-F]{8});', line)
        if m:
            address = int(m.group(2), 16)
            for name, (start, size) in extents.items():
                if start < address < start + size:
                    found[m.group(1)] = (name, address - start)
    lines = []
    for label, (name, offset) in sorted(found.items()):
        lines.append(f'{label} = {name} + 0x{offset:X};')
        print(f'  warning: {label} is inside {name} (now C) at +0x{offset:X}; valid only while it is unchanged')
    (out / 'inner_labels.ld').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def write_bindings(program, replaced):
    """ce_c's bindings for the compiled units, as linker definitions. Inside the group they become
    aliases of this build's symbols (so they move with the code); outside they stay fixed addresses."""
    import ce_c_functions as F
    out = work(program)
    by_address = {}
    for line in (out / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r'(\w+) = 0x([0-9A-F]{8});', line)
        if m and 'dont_allocate' not in line:
            by_address.setdefault(int(m.group(2), 16), m.group(1))
    wanted = set()
    for obj in {o for o, _folder in replaced.values()}:
        listing = subprocess.run([str(toolchain()['nm']), '-u', str(obj)], capture_output=True, text=True,
                                 check=True).stdout
        wanted |= {line.split()[-1] for line in listing.splitlines() if line.strip()}
    lines = []
    for name, (_component, address, _size, _kind) in sorted(F.BINDINGS.items()):
        if name not in wanted:
            continue
        if inside(program, address):
            target = by_address.get(address)
            if target is None:
                raise SystemExit(f'{name}: ce_c binds it to {address:08X}, where this split has no symbol')
            if target != name:
                lines.append(f'{name} = {target};')
        else:
            lines.append(f'PROVIDE({name} = 0x{runtime_address(address):08X});')
    (out / 'ce_c_bindings.ld').write_text('\n'.join(lines) + '\n', encoding='utf-8')


def pinned_starts(program):
    """name -> retail start address of every routine in the split (symbol_addrs type:func plus splat's own
    function labels in the assembly)."""
    out = {}
    if not (work(program) / 'symbol_addrs.txt').is_file():
        # no split (source_link build): the routines are named in the committed symbol lists
        out = {n: a for n, (a, kind, _c) in symbol_rows(program).items() if kind == 'func' and inside(program, a)}
    else:
        for line in (work(program) / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
            m = re.match(r'^(\w+) = 0x([0-9A-Fa-f]+); // .*type:func', line)
            if m and inside(program, int(m.group(2), 16)):
                out[m.group(1)] = int(m.group(2), 16)
    for path in (work(program) / 'asm/nonmatchings').glob('*/*.s'):
        m = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', path.read_text(encoding='utf-8'))
        if m and path.stem not in out:
            out[path.stem] = int(m.group(1), 16)
    wanted = PROGRAMS[program].get('pin_functions')
    if isinstance(wanted, (tuple, list)):
        missing = set(wanted) - set(out)
        if missing:
            raise SystemExit(f'{program}: pinned routines not in the split: {sorted(missing)}')
        out = {n: a for n, a in out.items() if n in wanted}
    return out


C_FUNCTION = re.compile(r'^(?:static\s+)?[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{', re.M)


def source_order(text):
    """Names of the INCLUDE_ASM blocks and the C function definitions of a src file, in file order."""
    found = [(m.start(), m.group(1)) for m in re.finditer(r'^INCLUDE_ASM\([^,]+,\s*"[^"]+",\s*(\w+)\)', text, re.M)]
    found += [(m.start(), m.group(1)) for m in C_FUNCTION.finditer(text)
              if m.group(1) not in ('if', 'for', 'while', 'switch', 'return', 'sizeof') and
              not text[m.start():m.end()].lstrip().startswith(('static inline', 'inline'))]
    return [name for _pos, name in sorted(found)]


def section_sizes(obj):
    """section name -> (size, alignment) of an object file."""
    listing = subprocess.run([str(toolchain()['objdump']), '-h', str(obj)], capture_output=True, text=True,
                             check=True).stdout
    out = {}
    for line in listing.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            out[p[1]] = (int(p[2], 16), 2 ** int(p[6].split('**')[1]))
    return out


def pinned_layout(program, obj, names, pins, base, sect):
    """Linker lines: each pinned routine at its retail address; the others in source order into the gaps
    between pins (a routine that does not fit moves to the next gap). Fails when the code (plus the C rodata
    that follows it) no longer fits before the pinned data segment."""
    sizes = section_sizes(obj)
    data_start = min(e['vram'] + t[1] for e in PROGRAMS[program]['entries'] for t in e['text'][-1:])
    text_lo = PROGRAMS[program]['entries'][0]['vram'] + PROGRAMS[program]['entries'][0]['text'][0][0]
    rodata = sum(-(-s // 4) * 4 for n, (s, _a) in sizes.items() if n.startswith('.rodata.'))
    order = sorted(pins.items(), key=lambda kv: kv[1])
    bounds = [text_lo] + [a for _n, a in order] + [data_start - rodata]
    gaps = []                                    # [start, end, [names]] for each gap; gap k>0 starts with pin k-1
    for k in range(len(bounds) - 1):
        start = bounds[k]
        if k:
            n = order[k - 1][0]
            start += -(-sizes[f'.text.{n}'][0] // 4) * 4
        gaps.append([start, bounds[k + 1], []])
    size = lambda n: -(-sizes.get(f'.text.{n}', (0, 4))[0] // 4) * 4
    k = 0
    for n in names:                          # natural placement: each routine in the gap it has in retail
        if n in pins:
            k = [p for p, _a in order].index(n) + 1
            continue
        gaps[k][2].append(n)
        gaps[k][0] += size(n)
    # An over-full gap gives up routines (its smallest first that cures it, else its last) to any gap with room.
    for g in gaps:
        while g[0] > g[1]:
            over = g[0] - g[1]
            candidates = sorted(g[2], key=size)
            pick = next((m for m in candidates if size(m) >= over), candidates[-1] if candidates else None)
            if pick is None:
                k = gaps.index(g)
                who = order[k - 1][0] if k else '(start)'
                raise SystemExit(f'{program}: pinned routine {who} alone overruns its gap by {over} bytes '
                                 f'(gap ends {g[1]:08X})')
            home = next((h for h in gaps if h is not g and h[0] + size(pick) <= h[1]), None)
            if home is None:
                raise SystemExit(f'{program}: {pick} does not fit anywhere before the pinned data at '
                                 f'{data_start:08X} (code + {rodata:#x} bytes of C rodata)')
            g[2].remove(pick); g[0] -= size(pick)
            home[2].append(pick); home[0] += size(pick)
    lines = []
    for k, (_s, _e, members) in enumerate(gaps):
        if k:
            n = order[k - 1][0]
            off = order[k - 1][1] - base
            lines += [f'ASSERT(. <= 0x{off:X}, "{n}: the code before it overruns its retail address");',
                      f'. = 0x{off:X};', sect(n)]
        lines += [sect(m) for m in members]
    return lines


def linker_script(program, ld, replaced=None, swallowed=()):
    """splat's script links only the sections each file had in the split. New C code may also add its own
    .data/.bss (and GCC's .rodata.* / .text.* names): keep those, at the end of the file's output section.
    Code that a file keeps after its data (text_after_data) moves to the end of its output section too.
    Each INCLUDE_ASM block is its own .text.<name> section (include_asm.h), listed here in the split's
    order; a block compiled from C elsewhere (replaced) takes the compiled section in the same place."""
    out = work(program)
    replaced = replaced or {}

    def expand_text(match):
        obj = match.group(1)
        listing = out / 'generated_src' / Path(obj).name[:-2]
        if PROGRAMS[program].get('function_sections'):
            # Retail programs: the src file's order of INCLUDE_ASM blocks and C functions (each its own
            # .text.<name> section with -ffunction-sections) is the link order.
            listing = ROOT / 'src' / program / Path(obj).name[:-2]
        names = source_order(listing.read_text(encoding='utf-8')) if listing.exists() else []
        pins = pinned_starts(program) if PROGRAMS[program].get('pin_functions') else {}
        base = PROGRAMS[program]['entries'][0]['vram']
        names = [n for n in names if n not in swallowed]
        sect = lambda n: (f'{replaced[n][0].relative_to(ROOT).as_posix()}(.text.{n});' if n in replaced
                          else f'{obj}(.text.{n});')
        if not pins:
            return '\n        '.join([sect(n) for n in names] + [f'{obj}(.text .text.*);'])
        return '\n        '.join(pinned_layout(program, ROOT / obj, names, pins, base, sect) +
                                 [f'{obj}(.text .text.*);',
                                  f'{obj}(.rodata.* .rodata.str*);   /* C jump tables and strings: after the code */'])

    ld = re.sub(r'(\S+?\.c\.o)\(\.text\);', expand_text, ld)
    if PROGRAMS[program].get('pin_functions'):
        # Retail rodata stays first: the overlay's ID word (its own section: retail had it in an earlier object, so
        # the 8-byte aligned jump tables start 4 bytes in), then CC1PSX's .rodata. GCC 12's .rodata.* follows the code.
        ld = re.sub(r'(\S+?\.c\.o)\(\.rodata\);', r'\1(.overlay_id);\n        \1(.rodata);', ld)
    else:
        ld = re.sub(r'(\S+?\.c\.o)\(\.rodata\);', r'\1(.rodata .rodata.*);', ld)
    late = PROGRAMS[program].get('text_after_data', [])

    def fix_block(match):
        body = match.group(2)
        lines = body.split('\n')
        moved = [l for l in lines if any(re.search(rf'/{n}\.c\.o\(\.text', l) for n in late)]
        lines = [l for l in lines if l not in moved]
        objects = sorted(set(re.findall(r'(BAG2_build/decomp/\S+?\.c\.o)\(', body)))
        data_source = PROGRAMS[program].get('data_source')
        # a program's C data object already has its .data and .bss placed (the latter in the NOLOAD section)
        objects = [o for o in objects if not (data_source and o.endswith(f'{data_source}.o'))]
        extra = [f'        {o}(.data .data.* .bss .bss.* COMMON);' for o in objects]
        # insert before the block's closing bookkeeping (the last DATA_END/size lines are fine to precede)
        anchor = max((i for i, l in enumerate(lines) if '.o(' in l), default=len(lines) - 1)
        lines = lines[:anchor + 1] + moved + extra + lines[anchor + 1:]
        return match.group(1) + '\n'.join(lines) + match.group(3)

    ld = re.sub(r'(\n    \.\w+ 0x[0-9A-Fa-f]+ : AT\([^)]*\)[^\n]*\n    \{)(.*?)(\n    \})', fix_block, ld, flags=re.S)
    data_source = PROGRAMS[program].get('data_source')
    if data_source:
        # The BSS of the C data object starts right after its data, where retail's does (8009EDFC for Game Flow):
        # an output section without an address would start on its first record's 16-byte alignment instead.
        def bss_at_data_end(match):
            if f'{data_source}.o(.bss)' not in match.group(0):
                return match.group(0)
            return match.group(0).replace(f'.{match.group(1)}_bss (NOLOAD) :',
                                          f'.{match.group(1)}_bss ADDR(.{match.group(1)}) + SIZEOF(.{match.group(1)}) '
                                          '(NOLOAD) :', 1)
        ld = re.sub(r'\.(\w+)_bss \(NOLOAD\) :\n    \{.*?\n    \}', bss_at_data_end, ld, flags=re.S)
    path = out / f'{program}.build.ld'
    path.write_text(ld, encoding='utf-8')
    return path


def relocation_audit(program, elf, sections):
    """Check that every address inside this group is a linker relocation, not a baked-in number.

    The link keeps its relocations (--emit-relocs). Words in data that point into the group need R_MIPS_32,
    jal/j into the group need R_MIPS_26 and lui of a group address needs R_MIPS_HI16. Anything else would
    keep pointing at the old address after a function grows and the linker moves everything after it.
    Code is recognised by the built function symbols (glabel / compiled C), so it follows moved code."""
    tools = toolchain()
    listing = subprocess.run([str(tools['objdump']), '-r', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    vma = {name: start for name, start, _size in sections}
    relocs, current = {}, None
    for line in listing.splitlines():
        header = re.match(r'RELOCATION RECORDS FOR \[(.+)\]:', line)
        if header:
            current = vma.get(header.group(1))
            continue
        parts = line.split()
        if current is not None and len(parts) >= 3 and parts[1].startswith('R_MIPS_'):
            relocs[current + int(parts[0], 16)] = parts[1]
    symbols = subprocess.run([str(tools['objdump']), '-t', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    code = []
    for line in symbols.splitlines():
        parts = line.split()
        if len(parts) >= 6 and 'F' in parts[2:-3]:
            start, size = int(parts[0], 16), int(parts[-2], 16)
            if size:
                code.append((start, start + size))
    # Only targets that can move need relocations: sections of the movable entries. Pinned regions
    # (entries 40/43 for now) stay at their addresses, so raw references to them remain valid.
    movable = PROGRAMS[program].get('movable')
    pinned = PROGRAMS[program].get('pinned_sections', ())
    built_ranges = [(start, start + size) for _n, start, size in sections
                    if (movable is None or owner(program, start)['name'] in movable) and _n not in pinned]

    def in_group(address):
        return any(lo <= address < hi for lo, hi in built_ranges)

    def is_code(address):
        return any(lo <= address < hi for lo, hi in code)

    out = work(program)
    loose = []
    for name, start, size in sections:
        image = (out / f'section{name}.bin').read_bytes()
        for off in range(0, len(image) - 3, 4):
            address = start + off
            word = int.from_bytes(image[off:off + 4], 'little')
            kind = relocs.get(address)
            if not is_code(address):
                if in_group(word) and kind != 'R_MIPS_32':
                    loose.append(f'{address:08X} data word {word:08X}')
                continue
            op = word >> 26
            if op in (2, 3):
                target = (address & 0xF0000000) | ((word & 0x3FFFFFF) << 2)
                if in_group(target) and kind != 'R_MIPS_26':
                    loose.append(f'{address:08X} {"jal" if op == 3 else "j"} {target:08X}')
            elif op == 0x0F and kind != 'R_MIPS_HI16' and any(
                    (lo >> 16) <= (word & 0xFFFF) <= ((hi + 0x8000) >> 16) for lo, hi in built_ranges):
                targets, resolved = lui_targets(image, off, word)
                hits = [t for t in targets if in_group(t)]
                if hits or (not targets and not resolved):
                    loose.append(f'{address:08X} lui {word & 0xFFFF:04X} -> '
                                 + (', '.join(f'{t:08X}' for t in sorted(set(hits))) or 'unknown use')
                                 + (' (shared base register: convert this function to C)' if len(targets) > 1 else ''))
    return loose


def lui_targets(image, off, word, depth=2):
    """Addresses formed from a lui by the following instructions that use its register as a base, until
    the register is overwritten (compiled CE C shares one lui across several globals). A lui in a branch
    delay slot is also followed from the branch target. Returns (targets, resolved): resolved is False
    when the scan ran out before the register was overwritten or the routine returned."""
    reg, upper = (word >> 16) & 31, (word & 0xFFFF) << 16
    found, resolved = [], False

    def follow(start):
        nonlocal resolved
        for step in range(start, start + 4 * 64, 4):
            if step < 0 or step + 4 > len(image):
                return
            nxt = int.from_bytes(image[step:step + 4], 'little')
            op, rs, rt, imm = nxt >> 26, (nxt >> 21) & 31, (nxt >> 16) & 31, nxt & 0xFFFF
            if rs == reg and op in (0x09, 0x0D, 0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2B):
                low = imm if op == 0x0D else (imm - 0x10000 if imm & 0x8000 else imm)
                found.append((upper + low) & 0xFFFFFFFF)
            writes = rt if op not in (0, 0x28, 0x29, 0x2B, 0x04, 0x05, 0x01) else (
                (nxt >> 11) & 31 if op == 0 else None)
            if writes == reg or nxt == 0x03E00008:
                resolved = True
                return

    follow(off + 4)
    if depth and off >= 4:
        branch = int.from_bytes(image[off - 4:off], 'little')
        bop = branch >> 26
        if bop in (1, 4, 5, 6, 7):                    # lui in this branch's delay slot: follow the target too
            imm = branch & 0xFFFF
            follow(off + ((imm - 0x10000 if imm & 0x8000 else imm) << 2))
    return found, resolved


# ---------------------------------------------------------------------------------------------- disc install
# Code outside the group that reaches into it at a fixed address (2026-11-07 scan of the candidate's main
# exe and every archive row; other overlays that share 8008F6C0.. were excluded by the state they run in).
# (file, address or None, kind, symbol[+offset])  file 'exe' = SLUS_011.59 (RAM address);
# ('row', N) = archive row N: every `jal` there to the symbol's snapshot address (count checked).
IMPORTS = {
    'select': [
        ('exe', 0x8002D8D0, 'j', 'CharacterSelect_Init'),          # CE state-12 stub (frida_runtime.s)
        ('exe', 0x8002DAB0, 'j', 'SelectState_BeginExit'),         # CE select cave
        ('exe', 0x8003FA5C, 'j', 'CE_Select_StoreFixup_Range+8'),  # commit identity chain (8003FA1C)
        ('exe', 0x8004F7AC, 'word', 'CE_Pool_SelectUpdate'),       # state table: state 13 (1P select update)
        ('exe', 0x8004F7B8, 'word', 'CharacterSelect_Init'),       # state 16 (VS select init)
        ('exe', 0x8004F7BC, 'word', 'CharacterSelect_Update'),     # state 17 (VS select update)
        ('exe', 0x8005FF00, 'j', 'CE_BurgerDog_SetupNativeLabel'), # select setup chain
        (('row', 212), None, 'jal', 'PolyFT4_DrawRect', 3),        # select variants package (800C7800)
    ],
}
# DBI overlay header: 'DBI_', size, and a word that is a per-overlay constant minus the size (entry 5:
# size + word = 0x12C88C in retail and CE; Likely the length cleared after the overlay).


def symbol_table(elf):
    listing = subprocess.run([str(toolchain()['objdump']), '-t', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    table = {}
    for line in listing.splitlines():
        parts = line.split()
        if len(parts) >= 5 and len(parts[0]) == 8 and C_NAME.match(parts[-1]):
            table.setdefault(parts[-1], int(parts[0], 16))
    return table


def resolve(table, ref):
    name, _, offset = ref.partition('+')
    if name not in table:
        raise SystemExit(f'install: no symbol {name}')
    return table[name] + (int(offset, 16) if offset else 0)


def encode(kind, address):
    return address if kind == 'word' else ((2 if kind == 'j' else 3) << 26) | ((address >> 2) & 0x3FFFFFF)


def archive_rows(archive):
    count = struct.unpack_from('<I', archive, 4)[0]
    return [struct.unpack_from('<II', archive, 8 + 8 * i) for i in range(count)]


def install_plan(program, exe, archive):
    """What installing the built group into these (relinked, final) files writes: entry bodies and the
    patched words. Refuses files whose group entries are not the snapshot the source was split from."""
    import json
    spec, out = PROGRAMS[program], work(program)
    rows = archive_rows(archive)
    current = b''
    for entry in spec['entries']:
        offset, size = rows[entry['archive_entry']]
        current += archive[offset + entry['header']:offset + size]
    recorded = re.search(r'^sha1: (\w+)', (ROOT / 'decomp/splat' / f'{program}.yaml').read_text(encoding='utf-8'),
                         re.M).group(1)
    if hashlib.sha1(current).hexdigest() != recorded:
        raise SystemExit(f'{program}: this build\'s entries differ from the snapshot the source was split from '
                         f'({recorded[:12]}). Run `tools/bag2_decomp.py split {program} --rebase` and rebuild.')
    if build(program) != 0:
        raise SystemExit(f'{program}: the source build failed its checks; not installing')
    built = symbol_table(out / f'{program}.elf')
    snapshot = {}
    for line in (out / 'symbol_addrs.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r'(\w+) = 0x([0-9A-F]{8});', line)
        if m and 'dont_allocate' not in line:
            snapshot.setdefault(m.group(1), int(m.group(2), 16))
    entries = {}
    for entry in spec['entries']:
        image = (out / f'{entry["name"]}.bin').read_bytes()
        if entry['header']:
            offset, _size = rows[entry['archive_entry']]
            magic, old_size, word = struct.unpack_from('<4sII', archive, offset)
            if magic != b'DBI_' or entry['header'] != 12:
                raise SystemExit(f'{entry["name"]}: unexpected overlay header')
            image = struct.pack('<4sII', magic, len(image), old_size + word - len(image)) + image
        entries[entry['archive_entry']] = image
    words = []
    for item in IMPORTS.get(program, []):
        where, address, kind, ref = item[:4]
        old, new = encode(kind, resolve(snapshot, ref)), encode(kind, resolve(built, ref))
        if where == 'exe':
            at = 0x800 + address - 0x80010000
            if struct.unpack_from('<I', exe, at)[0] != old:
                raise SystemExit(f'install: exe {address:08X} is not the snapshot reference to {ref}')
            words.append(('exe', at, new))
        else:
            row = where[1]
            offset, size = rows[row]
            sites = [offset + i for i in range(0, size - 3, 4) if struct.unpack_from('<I', archive, offset + i)[0] == old]
            if len(sites) != item[4]:
                raise SystemExit(f'install: row {row} has {len(sites)} `{kind} {ref}`, expected {item[4]}')
            words += [('archive', at, new) for at in sites]
    return dict(entries=entries, words=words)


def apply_plan(plan, exe, archive):
    """Write a plan into bytearrays: entries in place when they fit their sectors, else at the end."""
    rows = archive_rows(archive)
    for kind, at, value in plan['words']:
        struct.pack_into('<I', exe if kind == 'exe' else archive, at, value)
    starts = sorted(o for o, s in rows if s)
    for row, body in sorted(plan['entries'].items()):
        offset, size = rows[row]
        following = next((o for o in starts if o > offset), len(archive))
        if len(body) <= following - offset:
            archive[offset:offset + max(size, len(body))] = body + bytes(max(size, len(body)) - len(body))
        else:
            offset = (len(archive) + 2047) & ~2047
            archive += bytes(offset - len(archive)) + body + bytes((-len(body)) % 2048)
        struct.pack_into('<II', archive, 8 + 8 * row, offset, len(body))


def install(files, program='select', receipt=None):
    """Install the built group into final disc files ({name: path}, edited in place) and write a receipt
    with everything written, so the port gate can repeat it exactly (replay)."""
    import json
    exe = bytearray(Path(files['SLUS_011.59']).read_bytes())
    archive = bytearray(Path(files['BUST2.BIN']).read_bytes())
    plan = install_plan(program, exe, archive)
    apply_plan(plan, exe, archive)
    Path(files['SLUS_011.59']).write_bytes(exe)
    Path(files['BUST2.BIN']).write_bytes(archive)
    if receipt:
        store = Path(receipt).with_suffix('')
        store.mkdir(parents=True, exist_ok=True)
        for row, body in plan['entries'].items():
            (store / f'row{row}.bin').write_bytes(body)
        Path(receipt).write_text(json.dumps(dict(
            program=program, snapshot=re.search(r'^sha1: (\w+)', (ROOT / 'decomp/splat' / f'{program}.yaml')
                                                .read_text(encoding='utf-8'), re.M).group(1),
            entries={str(r): dict(file=f'{store.name}/row{r}.bin', sha256=hashlib.sha256(b).hexdigest())
                     for r, b in plan['entries'].items()},
            words=[[k, a, v] for k, a, v in plan['words']]), indent=1), encoding='utf-8')
    print(f'{program}: installed entries {sorted(plan["entries"])} and {len(plan["words"])} references')


def replay(files, receipt):
    """Repeat a recorded install exactly (tools/check_port_compatibility.py)."""
    import json
    data = json.loads(Path(receipt).read_text(encoding='utf-8'))
    entries = {}
    for row, info in data['entries'].items():
        body = (Path(receipt).parent / info['file']).read_bytes()
        if hashlib.sha256(body).hexdigest() != info['sha256']:
            raise ValueError(f'decomp install receipt: row {row} body changed')
        entries[int(row)] = body
    exe = bytearray(Path(files['SLUS_011.59']).read_bytes())
    archive = bytearray(Path(files['BUST2.BIN']).read_bytes())
    apply_plan(dict(entries=entries, words=[tuple(w) for w in data['words']]), exe, archive)
    Path(files['SLUS_011.59']).write_bytes(exe)
    Path(files['BUST2.BIN']).write_bytes(archive)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=['split', 'build', 'report', 'record-build', 'status'])
    parser.add_argument('program', nargs='?', default='select', choices=sorted(PROGRAMS))
    parser.add_argument('--match', action='store_true', help='build: fail unless byte-identical to the split bytes')
    parser.add_argument('--compiler', choices=['psyq', 'gcc'], default=None,
                        help="build, report: C compiler (default: the program's own; report: psyq = retail GCC 2.95.2)")
    parser.add_argument('--rebase', action='store_true', help='split: accept a newer CE snapshot')
    args = parser.parse_args()
    if args.command == 'split':
        split(args.program, args.rebase)
    elif args.command == 'build':
        if args.program == 'dance_view_retail':
            parser.error('Dance View has no full overlay link; use tools/dance_view_diff.py to build and test its C')
        sys.exit(build(args.program, args.match, compiler=args.compiler))
    elif args.command == 'report':
        match_functions(args.program, args.compiler)
    elif args.command == 'record-build':
        # after a verified build (harness + cold boot): its hash becomes the one later checkouts must reproduce
        link = PROGRAMS[args.program].get('source_link')
        if not link:
            sys.exit(f'{args.program} has no source_link folder')
        group = b''.join((work(args.program) / f'{e["name"]}.bin').read_bytes() for e in PROGRAMS[args.program]['entries'])
        (ROOT / link / 'build.sha256').write_bytes(f'{hashlib.sha256(group).hexdigest()}\n'.encode())
        print(f'recorded {hashlib.sha256(group).hexdigest()} in {link}/build.sha256')
    else:
        import bag2_decomp_status
        bag2_decomp_status.main([args.program])


if __name__ == '__main__':
    main()
