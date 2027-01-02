"""Bring an overlay component's records up to date from its ledger and scores: the ledger columns, the names in
annotations.json and the NONMATCHING comment above every inexact function.

    python tools/overlay_ledger.py character_select              (after tools/overlay_score.py)
    python tools/overlay_ledger.py title options.c               (comments in that file only)
    python tools/overlay_ledger.py character_overlays            (whole characters too: see HOW_TO_ADD.md there)
"""
import csv
import json
from pathlib import Path
import re
import sys

from overlay_copies_diff import disc_name, shared_names

ROOT = Path(__file__).resolve().parents[1]
NOTE = re.compile(r'/\* NONMATCHING \(CC1PSX[^\n]*\*/\n')
VARIABLE = re.compile(r'^extern [^(;]*?(\w+)(?:\[\w+\])*;\s*/\* ovl\+0x([0-9A-F]+) ?(.*?) ?\*/', re.M)
STAGES = {
    'robo_z_gold': (241, 'Robo-Z Gold'),
    'shorty': (242, 'Shorty'),
    'bio': (231, 'Bi-O'),
    'capoeira': (232, 'Capoeira'),
    'comet': (233, 'Comet'),
    'hiro': (235, 'Hiro'),
    'kelly': (236, 'Kelly'),
    'tsutomu': (244, 'Tsutomu'),
    'tv_studio': (245, 'Ending TV studio'),
}


def note(row):
    delta = row['built_size'] - row['retail_size']
    size = 'same size' if not delta else f'{abs(delta)} bytes {"longer" if delta > 0 else "shorter"}'
    return (f'/* NONMATCHING (CC1PSX 2.95.2 -O2): {row["matching_words"]} of {row["total_words"]} words, '
            f'{size}. */\n')


def mark(text, scores):
    """`text` with the right comment above each function `scores` (name -> row) says is inexact."""
    text = NOTE.sub('', text)
    for name, row in scores.items():
        if not row['exact']:
            text = re.sub(rf'^([A-Za-z_][^\n;=]*\b{name}\([^;{{]*\)\s*\{{)', lambda m: note(row) + m[1], text,
                          count=1, flags=re.M)
    return text


def stage_folder(name, src):
    """Return the subfolder of `src` whose C source defines `name`, or None if none does."""
    pat = re.compile(rf'^(?=[A-Za-z_])[^\n;=]*\b{re.escape(name)}\([^;{{]*?\)(?:\s|/\*.*?\*/)*\{{', re.M)
    hits = [d.name for d in sorted(src.iterdir()) if d.is_dir()
            and any(pat.search(c.read_text(encoding='utf-8')) for c in d.glob('*.c'))]
    if len(hits) > 1:
        raise ValueError(f'{name} is defined in multiple stage folders: {", ".join(hits)}')
    return hits[0] if hits else None


def add_names(doc, rows, proof, folder_of=None):
    """Add the ledger rows an annotations file does not name yet, in the file's own layout."""
    known = set(re.findall(r'"name": "(\w+)"', json.dumps(doc)))
    new = [r for r in rows if r['name'] not in known]
    if 'sections' in doc:
        if folder_of is None:
            doc['sections'][0]['functions'] += [dict(entry=r['address'], name=r['name'], confidence='Confirmed',
                                                     comment=proof) for r in new]
        else:
            for r in new:
                folder = folder_of(r['name'])
                if folder not in STAGES:
                    raise SystemExit(f'{r["name"]}: unknown stage folder {folder!r}')
                entry_num, title = STAGES[folder]
                pat = re.compile(rf'\bentry {entry_num} item 0\b')
                section = next((s for s in doc['sections'] if pat.search(s.get('program', ''))), None)
                if section is None:
                    section = dict(component=title, program=f'BUST2.BIN entry {entry_num} item 0, loaded at 801DB1B8',
                                   functions=[])
                    doc['sections'].append(section)
                section['functions'].append(dict(entry=r['address'], name=r['name'], confidence='Confirmed',
                                                 comment=proof))
    else:
        doc.setdefault('externals', []).extend(dict(address=r['address'], name=r['name'], confidence='Confirmed',
                                                    evidence=proof) for r in new)


def add_character(doc, folder, rows):
    """Name a whole character's routines (`rows` of side_ledger.csv, P1) and the variables of its header."""
    copy = f'{disc_name(folder.name)} - Costume 1 - P1'
    proof = (f'tools/character_overlays_units/{folder.name}.py: retail MIPS of both sides versus this C on generated '
             'states (tools/overlay_copies_diff.py).')
    new = {r['address']: dict(address=r['address'], component=copy, name=r['name'], confidence='Confirmed',
                              evidence=proof) for r in rows}
    data = {}
    for name, offset, text in VARIABLE.findall((folder / f'{folder.name}.h').read_text(encoding='utf-8')):
        address = f'{0x801CC510 + int(offset, 16):08X}'
        data[address] = dict(address=address, component=copy, name=name,
                             confidence='Likely' if '(Likely)' in text else 'Confirmed',
                             evidence=' '.join(f'src/character_overlays_retail/{folder.name}/{folder.name}.h: '
                                               f'{text}'.split()).rstrip(',:'))
    for key, found in (('functions', new), ('globals', data)):
        doc[key] = [e for e in doc.get(key, []) if e['component'] != copy] + [found[a] for a in sorted(found)]


def shared_scores(shared, folder, scores):
    """Add a character's scores under the names the files of shared/ use, as patterns for `mark`: OWN\\(GetActors\\). Of
    several characters' scores for one routine the worst stays."""
    for macro, prefix in shared_names(folder):
        for name, row in scores.items():
            if name.startswith(prefix):
                key = rf'{macro}\({name[len(prefix):]}\)'
                old = shared.get(key, row)
                shared[key] = max(old, row, key=lambda r: r['total_words'] - r['matching_words'] + (not r['exact']))


def main(component, *sources):
    folder = ROOT / 'decomp' / component
    with (folder / 'byte_match.csv').open(encoding='utf-8', newline='') as f:
        scores = {r['name']: {k: v if k == 'name' else v == 'yes' if k == 'exact' else int(v) for k, v in r.items()}
                  for r in csv.DictReader(f)}
    with (folder / 'retail_ledger.csv').open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f))
    with (folder / 'retail_ledger.csv').open('w', encoding='utf-8', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(['kind', 'address', 'name', 'bytes', 'build', 'verification'])
        w.writerows(['function', r['address'], r['name'], r['bytes'], 'C', 'synthetic'] for r in rows)
    proof = f'Direct retail MIPS versus reconstructed C on generated states; tools/overlay_diff.py {component}.'
    path = folder / 'annotations.json'
    doc = json.loads(path.read_text(encoding='utf-8')) if path.exists() else dict(
        schema=1, about=f'Retail routines of the USA {component.replace("_", " ")} overlay.', externals=[])
    src = ROOT / 'src' / f'{component}_retail'
    folder_of = (lambda name: stage_folder(name, src)) if component == 'stage_overlays' else None
    sides = folder / 'side_ledger.csv'
    if sides.exists():
        with sides.open(encoding='utf-8', newline='') as f:
            whole = [r for r in csv.DictReader(f) if r['side'] == 'P1']
        shared = {}
        for name in sorted({r['character'] for r in whole}):
            mine = [r for r in whole if r['character'] == name]
            add_character(doc, src / name, mine)
            source = src / name / 'overlay.c'
            source.write_bytes(mark(source.read_text(encoding='utf-8'),
                                    {r['name']: scores[r['name']] for r in mine}).encode('utf-8'))
            shared_scores(shared, src / name, {r['name']: scores[r['name']] for r in mine})
        for source in sorted((src / 'shared').glob('*.c')):
            source.write_bytes(mark(source.read_text(encoding='utf-8'), shared).encode('utf-8'))
    add_names(doc, rows, proof, folder_of=folder_of)
    path.write_bytes((json.dumps(doc, indent=2) + '\n').encode('utf-8'))
    for source in [src / n for n in sources] or src.glob('*.c'):
        source.write_bytes(mark(source.read_text(encoding='utf-8'), scores).encode('utf-8'))


if __name__ == '__main__':
    main(*sys.argv[1:])
