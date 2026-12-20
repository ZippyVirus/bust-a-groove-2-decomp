"""Per-function status of the whole-program decomp: what is safe to read, edit, and trust.

  python tools/bag2_decomp_status.py [program ...]     writes docs/DECOMP_STATUS.md

Run `python tools/bag2_decomp.py build <program>` first: the table reads that build's ELF.
Columns (each one is computed, nothing is typed by hand):
  readable   a hand-written readable C version exists in decomp/<component>/readable
  CE C       the CE build already compiles this function from C (tools/ce_c_functions.py, in-place/relocated)
  src        the whole-program source has it as C (src/<program>), not INCLUDE_ASM
  matches    src C compiles to the split snapshot's instructions (relocated address fields masked)
  tested     listed with evidence in decomp/splat/tested.json (a differential or runtime test)
"""
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bag2_decomp as D
import ce_c_functions

ROOT = D.ROOT
READABLE = {'select': ['decomp/character_select/readable']}
OUT = ROOT / 'docs/DECOMP_STATUS.md'


def retail_functions(program):
    """name -> (address, size) from the generated assembly's `nonmatching NAME, SIZE` lines."""
    folder = D.work(program) / 'asm/nonmatchings'
    result = {}
    for path in sorted(folder.glob('*/*.s')):
        text = path.read_text(encoding='utf-8')
        match = re.search(r'^glabel (\w+)', text, re.M)
        if not match:
            continue                          # rodata block
        size = int(re.search(r'^nonmatching \w+, (0x[0-9A-Fa-f]+)', text, re.M).group(1), 16)
        body = text[match.end():]
        address = int(re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', body).group(1), 16)
        result[match.group(1)] = (address, size)
    return result


def built_symbols(program):
    """name -> (address, size) of the built functions, plus relocation kind by address."""
    tools = D.toolchain()
    elf = D.work(program) / f'{program}.elf'
    listing = subprocess.run([str(tools['objdump']), '-t', str(elf)], capture_output=True, text=True,
                             check=True).stdout
    symbols = {}
    for line in listing.splitlines():
        parts = line.split()
        if len(parts) >= 6 and 'F' in parts[2:-3]:
            symbols[parts[-1]] = (int(parts[0], 16), int(parts[-2], 16))
    sections = D.elf_sections(elf)
    vma = {name: start for name, start, _size in sections}
    relocs, current = {}, None
    for line in subprocess.run([str(tools['objdump']), '-r', str(elf)], capture_output=True, text=True,
                               check=True).stdout.splitlines():
        header = re.match(r'RELOCATION RECORDS FOR \[(.+)\]:', line)
        if header:
            current = vma.get(header.group(1))
            continue
        p = line.split()
        if current is not None and len(p) >= 3 and p[1].startswith('R_MIPS_'):
            relocs[current + int(p[0], 16)] = p[1]
    return symbols, relocs, sections


def built_word(program, sections, address):
    for name, start, size in sections:
        if start <= address < start + size:
            data = (D.work(program) / f'section{name}.bin').read_bytes()
            return struct.unpack_from('<I', data, address - start)[0]
    return None


MASKS = {'R_MIPS_26': 0xFC000000, 'R_MIPS_HI16': 0xFFFF0000, 'R_MIPS_LO16': 0xFFFF0000, 'R_MIPS_32': 0}


def matches(program, name, symbols, relocs, sections, split_fn):
    """The built function has the split snapshot's instructions (relocated address fields masked)."""
    if name not in symbols:
        return False
    b_addr, b_size = symbols[name]
    r_addr, r_size = split_fn
    if b_size != r_size:
        return False
    for i in range(0, r_size, 4):
        bw, rw = built_word(program, sections, b_addr + i), D.word_at(program, r_addr + i)
        mask = MASKS.get(relocs.get(b_addr + i), 0xFFFFFFFF)
        if bw is None or rw is None or (bw & mask) != (rw & mask):
            return False
    return True


def src_c_functions(program):
    defined, asm = set(), set()
    for path in sorted((ROOT / 'src' / program).glob('*.c')):
        text = path.read_text(encoding='utf-8')
        asm |= set(re.findall(r'^INCLUDE_ASM\([^,]+,\s*"[^"]+",\s*(\w+)\)', text, re.M))
        defined |= ce_c_functions.defined_functions(text)
        # compiled CE C placed by the build (tools/bag2_decomp.py ce_c units), listed as comments
        defined |= set(re.findall(r'^/\* (\w+): compiled CE C', text, re.M))
    return defined, asm


def readable_functions(program):
    names = set()
    for folder in READABLE.get(program, []):
        for path in (ROOT / folder).rglob('*.c'):
            names |= ce_c_functions.defined_functions(path.read_text(encoding='utf-8'))
    return names


def rows(program):
    retail_fns = retail_functions(program)
    symbols, relocs, sections = built_symbols(program)
    defined, asm = src_c_functions(program)
    readable = readable_functions(program)
    ce_c = set(ce_c_functions.IN_PLACE) | set(ce_c_functions.RELOCATED) | set(ce_c_functions.FUNCTIONS)
    tested_path = ROOT / 'decomp/splat/tested.json'
    tested = json.loads(tested_path.read_text(encoding='utf-8')).get(program, {}) if tested_path.exists() else {}
    table = []
    for name, (address, size) in sorted(retail_fns.items(), key=lambda x: x[1][0]):
        in_src = name in defined and name not in asm
        table.append(dict(name=name, address=address, size=size, readable=name in readable, ce_c=name in ce_c,
                          src=in_src,
                          match=in_src and matches(program, name, symbols, relocs, sections, (address, size)),
                          tested=tested.get(name, '')))
    return table


def mark(flag):
    return 'yes' if flag else ''


def main(programs=None):
    programs = programs or sorted(D.PROGRAMS)
    lines = ['<!-- GENERATED by tools/bag2_decomp_status.py; do not edit by hand. -->',
             '# Whole-program decomp status', '',
             'One row per function of the split snapshot (for `select`: the CE build, see decomp/splat/select.yaml). See docs/DECOMP_PROJECT.md for how to convert one.', '',
             '| Column | Meaning |', '| --- | --- |',
             '| readable | a hand-written readable C version exists (diagnostic, may describe CE behaviour) |',
             '| CE C | the current CE build already compiles this function from C (tools/ce_c_functions.py) |',
             '| src | the whole-program source (src/<program>) has it as C instead of INCLUDE_ASM |',
             '| matches | that C compiles to the same instructions as the bytes it was split from (the CE snapshot; relocated address fields masked) |',
             '| tested | evidence of a differential or runtime test (decomp/splat/tested.json) |', '']
    for program in programs:
        table = rows(program)
        total = sum(r['size'] for r in table)
        count = lambda key: sum(1 for r in table if r[key])
        size = lambda key: sum(r['size'] for r in table if r[key])
        lines += [f'## {program}', '',
                  f'{len(table)} functions, {total:#x} bytes of code. '
                  f'readable {count("readable")}, CE C {count("ce_c")}, '
                  f'src C {count("src")} ({100 * size("src") / total:.1f}% of code), matching {count("match")}.', '',
                  '| Address | Function | Size | readable | CE C | src | matches | tested |',
                  '| --- | --- | --- | --- | --- | --- | --- | --- |']
        for r in table:
            lines.append(f'| {r["address"]:08X} | {r["name"]} | {r["size"]:#x} | {mark(r["readable"])} | '
                         f'{mark(r["ce_c"])} | {mark(r["src"])} | {mark(r["match"])} | {r["tested"]} |')
        lines.append('')
    OUT.write_text('\n'.join(lines), encoding='utf-8')
    print(f'wrote {OUT.relative_to(ROOT)}')


if __name__ == '__main__':
    main(sys.argv[1:] or None)
