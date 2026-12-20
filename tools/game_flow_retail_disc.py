"""Retail-path test disc for the source-built Game Flow (NEW CE tool, 2026-11-26).

    python tools/game_flow_retail_disc.py [--out build/disc] [--control]

Takes the untouched USA files (extracted/USA, extracted/USA.xml), replaces only BUST2.BIN archive entry 4 (the Game
Flow DBI_ payload) with the overlay built from src/game_flow_retail (python tools/bag2_decomp.py build
game_flow_retail), and packs a BIN/CUE with mkpsxiso. The DBI_ header keeps its retail words (body size 0xF73B, BSS
word), so the loader contract is unchanged; the built body must be exactly the retail length and its pad byte zero.
--control packs the untouched files instead (same tool path, no replacement) as a reference image.
Writes BUILD.json (input and output sha256, the build commit, which routines are C) next to the disc.
"""
import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import bag2_decomp as D  # noqa: E402

ENTRY, BODY = 4, 0xF73B


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(ROOT / 'build/disc'))
    ap.add_argument('--control', action='store_true')
    a = ap.parse_args()
    out = Path(a.out).resolve()
    files = out / 'files'
    files.mkdir(parents=True, exist_ok=True)
    src = D.project_file('extracted/USA')
    archive = (src / 'BUST2.BIN').read_bytes()
    from bust2inv import table
    offset, size = table(archive)[ENTRY]
    payload = archive[offset:offset + size]
    if payload[:4] != b'DBI_' or struct.unpack_from('<I', payload, 4)[0] != BODY:
        raise SystemExit('entry 4 is not the retail Game Flow DBI_')
    receipt = dict(inputs=dict(exe=sha((src / 'SLUS_011.59').read_bytes()), bust2=sha(archive),
                               entry4=sha(payload)))
    new = bytearray(archive)
    if not a.control:
        built = (D.work('game_flow_retail') / 'game_flow.bin').read_bytes()
        if len(built) != (BODY + 3 & ~3) or any(built[BODY:]):
            raise SystemExit(f'built body is {len(built):#x} bytes (expected {BODY + 3 & ~3:#x}, zero pad)')
        new[offset + 12:offset + 12 + BODY] = built[:BODY]
        text = (ROOT / 'src/game_flow_retail/game_flow.c').read_text(encoding='utf-8')
        asm = sorted(set(__import__('re').findall(r'^INCLUDE_ASM\([^,]+,\s*"[^"]+",\s*(\w+)\)', text, 8)))
        receipt['game_flow'] = dict(body=sha(built[:BODY]), retail_body=sha(payload[12:12 + BODY]),
                                    identical_to_retail=built[:BODY] == payload[12:12 + BODY],
                                    routines_still_assembly=asm,
                                    commit=subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=ROOT, capture_output=True,
                                                          text=True).stdout.strip())
    # every other byte of the archive is retail
    changed = [i for i in range(0, len(archive), 2048) if archive[i:i + 2048] != bytes(new[i:i + 2048])]
    if any(not (offset <= c < offset + size) for c in changed):
        raise SystemExit('bytes outside entry 4 changed')
    (files / 'BUST2.BIN').write_bytes(bytes(new))
    xml = out / 'GAMEFLOW_USA.xml'
    tree = ET.parse(D.project_file('extracted/USA.xml'))
    root = tree.getroot()
    for lic in root.iter('license'):
        lic.set('file', str(src / 'license_data.dat'))
    for dt in root.iter('directory_tree'):
        dt.set('source', str(src))

    def walk(node, rel):
        for child in node:
            if child.tag == 'file':
                path = f'{rel}/{child.get("name")}' if rel else child.get('name')
                child.set('source', str(files / 'BUST2.BIN') if path == 'BUST2.BIN' else str(src / path))
            elif child.tag == 'dir':
                walk(child, f'{rel}/{child.get("name")}' if rel else child.get('name'))
    for dt in root.iter('directory_tree'):
        walk(dt, '')
    tree.write(xml)
    binf, cue = out / 'GAMEFLOW_USA.bin', out / 'GAMEFLOW_USA.cue'
    r = subprocess.run([str(D.project_file('mkpsxiso.exe')), '-y', '-q', '-o', str(binf), '-c', str(cue), str(xml)])
    if r.returncode:
        raise SystemExit('mkpsxiso failed')
    receipt['outputs'] = dict(bin=sha(binf.read_bytes()), cue=sha(cue.read_bytes()), bust2=sha(bytes(new)))
    receipt['changed_sectors_in_bust2'] = len(changed)
    (out / 'BUILD.json').write_text(json.dumps(receipt, indent=1) + '\n', encoding='utf-8')
    print(json.dumps(receipt['outputs']), 'changed BUST2 sectors:', len(changed))


if __name__ == '__main__':
    main()
