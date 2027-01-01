"""Bring an overlay component's records up to date from its ledger and scores: the ledger columns, the names in
annotations.json and the NONMATCHING comment above every inexact function.

    python tools/overlay_ledger.py character_select              (after tools/overlay_score.py)
    python tools/overlay_ledger.py title options.c               (comments in that file only)
"""
import csv
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
NOTE = re.compile(r'/\* NONMATCHING \(CC1PSX[^\n]*\*/\n')
STAGES = {
    'robo_z_gold': (241, 'Robo-Z Gold'),
    'shorty': (242, 'Shorty'),
    'comet': (233, 'Comet'),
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
    add_names(doc, rows, proof, folder_of=folder_of)
    path.write_bytes((json.dumps(doc, indent=2) + '\n').encode('utf-8'))
    for source in [src / n for n in sources] or src.glob('*.c'):
        source.write_bytes(mark(source.read_text(encoding='utf-8'), scores).encode('utf-8'))


if __name__ == '__main__':
    main(*sys.argv[1:])
