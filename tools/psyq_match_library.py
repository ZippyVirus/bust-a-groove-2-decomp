"""Find the objects of the PsyQ libraries in the retail main program, and name its library functions.

The linker copies an object's code into the program unchanged, except for the fields its relocation records name. So:

1. Every object of every library is searched in the program with exactly those fields masked (tools/psyq_object.py).
2. Each masked field then says something about an address: a jal target gives all of it, a %lo field its low 16 bits,
   a %hi field its high bits. All fields that name one symbol must give one address, first inside the object, then over
   the whole program together with every other object. A match that breaks this is dropped.
3. The constants and tables of the object are compared at the addresses found that way.
4. A name that no placed object defines may not point into a placed object: there it would have that object's name.
5. An object with fewer than MIN_WORDS compared instructions can be there by chance. It is Confirmed only when another
   object's field gives its address, or when such objects fill a gap between two identified objects exactly, each
   beside an object of its own library. Beside one identified object only it is Likely; anywhere else it is dropped.

6. A library is one file. Of two objects with the same code but different names, only one counts that is in the file
   which fits most of the other objects of its library.

It shows where code comes from. It is not C, and the progress table counts it apart.

    python tools/psyq_match_library.py --sdk FOLDER [--write] [--report FILE]

--sdk is your own folder of PsyQ releases (see RELEASES for the folder names); --write updates
decomp/main_executable/library_ledger.csv. Nothing of the SDK is written anywhere.
"""
import argparse
import csv
import hashlib
import io
import json
import struct
import sys
import zipfile
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import psyq_object as po  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
LEDGER = ROOT / 'decomp/main_executable/library_ledger.csv'
ANNOTATIONS = ROOT / 'decomp/main_executable/annotations.json'
COLUMNS = ['kind', 'address', 'name', 'bytes', 'library', 'object', 'releases', 'confidence', 'evidence']
EXE_BASE = 0x80010000
TEXT = (0x80011700, 0x8004ED8C)
LIBRARY_START = 0x80038270
MIN_WORDS = 8
WHOLE = b'\xFF' * 4
JR_RA = 0x03E00008
# release -> folder below --sdk. Any other folder with libraries is read too, under its own name.
RELEASES = {
    '3.0': 'libs/[SONY].PlayStation Programer Tool.iso/PSX/LIB',
    '3.5': 'libs/PSYQ_SDK.zip__LIB35.ZIP/LIB',
    '4.0.1-libgpu': 'libs/PSYQ_SDK.zip__LIB40.ZIP/Patches/gpu401',
    '4.4': 'libs/PSYQ_SDK.zip__Lib44.zip/LIB',
    '4.4-Japan': 'libs/RTL44_JP/PSX/LIB',
    '4.5': 'libs/PSYQ_SDK.zip__Lib45.zip/LIB',
    '4.6': 'libs/Psy-Q_46.zip/Psy-Q - 46/LIB',
    '4.7': 'libs/Psy-Q_47.zip/LIB',
}
# single objects (the start-up code) that were not unpacked beside the libraries: release -> (zip, folder in it)
ZIPPED_OBJECTS = {'4.6': ('downloads/Psy-Q_46.zip', 'Psy-Q - 46/LIB/'), '4.7': ('downloads/Psy-Q_47.zip', 'LIB/')}


class Contradiction(ValueError):
    """Two fields that name one symbol give two addresses, or an object's data is not where its code says."""


# ---- addresses from fields -----------------------------------------------------------------------------------
def solve(facts):
    """The address that all (kind, value, addend) facts agree on; None when they do not fix it; Contradiction."""
    exact = {(v - a) & 0xFFFFFFFF for k, v, a in facts if k == 'exact'}
    low = {(v - a) & 0xFFFF for k, v, a in facts if k == po.LO16}
    high = [(v, a) for k, v, a in facts if k == po.HI16]
    if len(exact) > 1 or len(low) > 1:
        raise Contradiction(f'{len(exact)} addresses, {len(low)} low halves')
    first = max(((v << 16) - 0x8000 - a for v, a in high), default=0)
    last = min(((v << 16) + 0x7FFF - a for v, a in high), default=0)
    if first > last:
        raise Contradiction('high halves do not overlap')
    if exact:
        address = exact.pop()
        if low and address & 0xFFFF != low.pop() or high and not first <= address <= last:
            raise Contradiction('a %hi or %lo field gives another address')
        return address
    if low and high:
        address = first + ((low.pop() - first) & 0xFFFF)
        if address > last:
            raise Contradiction('%hi and %lo fields do not fit each other')
        return address & 0xFFFFFFFF
    return None


def field_fact(kind, word, pc):
    """(kind, value) of what one relocated word of the program says."""
    if kind == po.REL32:
        return 'exact', word
    if kind == po.REL26:
        return 'exact', (pc + 4) & 0xF0000000 | (word & 0x03FFFFFF) << 2
    return kind, word & 0xFFFF


class Addresses:
    """What is known about every symbol of the program, from all placed objects."""

    def __init__(self):
        self.facts = defaultdict(list)
        self.alias = {}     # exported name -> (section variable, offset)

    def value(self, variable):
        offset = 0
        if variable[0] == 'symbol' and variable[1] in self.alias:
            variable, offset = self.alias[variable[1]]
        address = solve(self.facts.get(variable, ()))
        return None if address is None else (address + offset) & 0xFFFFFFFF

    def add(self, facts, exports, keep=True):
        """Add one object's facts and exported names (only test them with keep=False). A Contradiction changes nothing."""
        for name in exports:
            if name in self.alias:
                raise Contradiction(f'{name} is already defined by another object')
        new = defaultdict(list)
        for variable, kind, value, addend in facts:
            offset = 0
            if variable[0] == 'symbol':
                variable, offset = exports.get(variable[1]) or self.alias.get(variable[1]) or (variable, 0)
            new[variable].append((kind, value, addend + offset))
        for name, (variable, offset) in exports.items():
            new[variable] += [(k, v, a + offset) for k, v, a in self.facts.get(('symbol', name), ())]
        merged = {v: list(dict.fromkeys(self.facts.get(v, []) + f)) for v, f in new.items()}
        for variable, all_facts in merged.items():
            try:
                solve(all_facts)
            except Contradiction as error:
                raise Contradiction(f'{variable[-1]}: {error}') from None
        if keep:
            self.facts.update(merged)
            self.alias.update(exports)


# ---- one object at one address ---------------------------------------------------------------------------------
@dataclass
class Placement:
    address: int
    obj: po.Object
    sources: list                                   # [(release, library, object)]
    facts: list = field(default_factory=list)
    sections: dict = field(default_factory=dict)    # section index -> address, where known
    compared: int = 0                               # code words compared in full
    data_bytes: int = 0                             # constants and tables compared
    different: list = field(default_factory=list)   # data bytes that differ: [(section name, offset)]

    @property
    def size(self):
        return self.obj.section('.text').size

    def variable(self, index):
        return 'section', self.address, index

    @property
    def ranges(self):
        return [(a, a + self.obj.sections[i].size) for i, a in self.sections.items() if self.obj.sections[i].size]

    @property
    def libraries(self):
        return {library for _release, library, _object in self.sources}

    @property
    def exports(self):
        return {n: (self.variable(s), o) for n, (s, o) in self.obj.exports.items()}


def compare_bytes(data, mask, image, at):
    """True when the image equals the data at `at` wherever the mask is set."""
    if at < 0 or at + len(data) > len(image):
        return False
    want, have, keep = (int.from_bytes(x, 'little') for x in (data, image[at:at + len(data)], mask))
    return not (want ^ have) & keep


def search(data, mask, image, low, high):
    """Every offset, a multiple of 4, in low..high of the image where the data fits."""
    # look for the longest run of bytes that is compared in full
    length, start, run = 0, 0, None
    for i in range(0, len(mask) + 4, 4):
        if mask[i:i + 4] == WHOLE:
            run = i if run is None else run
        elif run is not None:
            if i - run > length:
                length, start = i - run, run
            run = None
    if not length:
        return []
    needle, hits = data[start:start + length], []
    at = image.find(needle, low)
    while at >= 0 and at - start <= high - len(data):
        if at % 4 == 0 and at - start >= low and compare_bytes(data, mask, image, at - start):
            hits.append(at - start)
        at = image.find(needle, at + 1)
    return hits


def find(obj, image, span=TEXT, base=EXE_BASE):
    """Every address in the span where the object's code matches, relocated fields aside."""
    text = obj.section('.text')
    if text is None or not text.data:
        return []
    return [base + at for at in search(*po.template(text), image, span[0] - base, span[1] - base)]


def place(obj, address, image, sources=(), base=EXE_BASE, code_only=False):
    """The Placement of an object whose code is at `address`; Contradiction when anything does not fit.

    With code_only, data bytes that differ are listed in the result instead; code and addresses must still fit.
    """
    p = Placement(address, obj, list(sources))
    text = obj.section('.text')
    found, facts, done = {text.index: address}, defaultdict(list), set()
    facts[('section', text.index)].append(('exact', address, 0))
    while True:
        for variable, list_ in facts.items():
            value = solve(list_)
            if variable[0] == 'section' and value is not None:
                found[variable[1]] = value
        todo = [i for i in found if i not in done]
        if not todo:
            # data that no field points at, such as a version mark: it must be in the program all the same
            for index, section in obj.sections.items():
                if index not in done and len(section.data) >= 8:
                    hits = search(*po.template(section), image, 0, len(image))
                    if not hits and not code_only and WHOLE in po.template(section)[1]:
                        raise Contradiction(f'{section.name} is nowhere in the program')
                    if len(hits) == 1:
                        facts[('section', index)].append(('exact', base + hits[0], 0))
                        todo.append(index)
            if not todo:
                break
            continue
        for index in todo:
            done.add(index)
            section = obj.sections[index]
            if not section.data:
                continue
            at = found[index] - base
            data, mask = po.template(section)
            if not compare_bytes(data, mask, image, at):
                if section is text or not code_only or not 0 <= at <= len(image) - len(data):
                    raise Contradiction(f'{section.name} differs from the program at {found[index]:08X}')
                p.different += [(section.name, i) for i in range(len(data)) if mask[i] and data[i] != image[at + i]]
            if section is text:
                p.compared = sum(mask[i:i + 4] == WHOLE for i in range(0, len(mask), 4))
            else:
                p.data_bytes += sum(m == 0xFF for m in mask)
            for rel in section.relocations:
                value = po.simple(rel.value)
                if value is None:
                    continue
                variable, addend = value
                if variable[0] == 'symbol' and variable[1] in obj.exports:
                    own, offset = obj.exports[variable[1]]
                    variable, addend = ('section', own), addend + offset
                word = struct.unpack_from('<I', image, at + rel.offset)[0]
                kind, number = field_fact(rel.kind, word, found[index] + rel.offset)
                facts[variable].append((kind, number, addend))
    p.sections = found
    p.facts = [((p.variable(v[1]) if v[0] == 'section' else v), *f)
               for v, list_ in facts.items() for f in dict.fromkeys(list_)]
    return p


# ---- the whole program ------------------------------------------------------------------------------------------
@dataclass
class Result:
    placed: dict            # address -> Placement
    same: dict              # address -> every Placement that fits there as well, the placed one included
    confidence: dict        # address -> (Confirmed or Likely, evidence)
    rejected: list          # (address, sources, reason)
    addresses: Addresses


def check_names(p, placed, world):
    """Contradiction when a name that no object defines points into an object that lacks it: p or one placed before."""
    def inside(name, objects):
        address = world.value(('symbol', name))
        for q in objects:
            if address is not None and any(a <= address < b for a, b in q.ranges):
                raise Contradiction(f'{name} would be in {q.obj.name}, which has no such name')
    own = {v[1] for v, *_fact in p.facts if v[0] == 'symbol'}
    for variable in list(world.facts):
        if variable[0] == 'symbol' and variable[1] not in world.alias:
            inside(variable[1], [*placed, p] if variable[1] in own else [p])


def world_of(placements):
    world = Addresses()
    for p in placements:
        world.add(p.facts, p.exports)
    return world


def touching(p, placed):
    """(objects that end where p begins, objects that begin where p ends)"""
    return ([q for q in placed.values() if q.address + q.size == p.address],
            [q for q in placed.values() if q.address == p.address + p.size])


def tilings(start, end, at):
    """Every row of short candidates that fills start..end exactly; at: address -> [Placement]."""
    if start == end:
        yield []
    for p in at.get(start, ()):
        if p.address + p.size <= end:
            for rest in tilings(p.address + p.size, end, at):
                yield [p, *rest]


def alternatives(placed, candidates):
    """({address: every candidate that fits beside all the other placed objects}, [(address, sources, reason)])"""
    same, rejected, by_address = {a: [] for a in placed}, [], defaultdict(list)
    for p in candidates:
        if p.address in placed:
            by_address[p.address].append(p)
    for address, here in by_address.items():
        rest = [q for a, q in placed.items() if a != address]
        others = world_of(rest) if len(here) > 1 else None
        for p in here:
            try:
                if p is not placed[address]:
                    trial = Addresses()
                    trial.facts, trial.alias = defaultdict(list, others.facts), dict(others.alias)
                    trial.add(p.facts, p.exports)
                    check_names(p, rest, trial)
                same[address].append(p)
            except Contradiction as error:
                rejected.append((address, p.sources, str(error)))
    return same, rejected


def best_files(same):
    """{library: releases whose file of it fits most}, counted where only one library explains the code."""
    count = defaultdict(Counter)
    for here in same.values():
        if len({library for p in here for library in p.libraries}) == 1:
            count[next(iter(here[0].libraries))].update({release for p in here for release, _l, _o in p.sources})
    return {library: {r for r, n in c.items() if n == max(c.values())} for library, c in count.items()}


def from_best(p, files):
    return any(release in files.get(library, ()) for release, library, _object in p.sources)


def match(objects, image, span=TEXT, base=EXE_BASE):
    """Result for objects = [(Object, [(release, library, object)])]."""
    candidates, different, rejected = [], [], []
    for obj, sources in objects:
        for address in find(obj, image, span, base):
            try:
                candidates.append(place(obj, address, image, sources, base))
            except Contradiction as error:
                try:
                    different.append(place(obj, address, image, sources, base, code_only=True))
                except Contradiction:
                    pass
                rejected.append((address, sources, str(error)))
    placed, confidence, reasons, world = {}, {}, {}, Addresses()

    def attempt(p, verdict):
        nonlocal world
        if overlapped(p, placed):
            return False
        before = (dict(world.facts), dict(world.alias))
        try:
            world.add(p.facts, p.exports)
            check_names(p, placed.values(), world)
        except Contradiction as error:
            world.facts, world.alias = defaultdict(list, before[0]), before[1]
            reasons[id(p)] = str(error)
            return False
        placed[p.address], confidence[p.address] = p, verdict
        return True

    candidates.sort(key=lambda p: (-p.compared, -p.data_bytes, p.address))
    for p in candidates:
        if p.compared >= MIN_WORDS:
            attempt(p, ('Confirmed', f'{p.compared} instructions equal'))
    # code equal and every address right, but some data bytes are not those of any object here
    for p in sorted(different, key=lambda p: (len(p.different), -p.compared)):
        if p.compared >= MIN_WORDS:
            attempt(p, ('Confirmed', f'{p.compared} instructions equal; {len(p.different)} of its data bytes not'))
    files = best_files(alternatives(placed, candidates)[0])
    short = [p for p in candidates if p.compared < MIN_WORDS and from_best(p, files)]

    def named():
        """Place the short objects whose address a field of another object gives."""
        any_ = False
        for p in short:
            text = p.obj.section('.text').index
            for name, (index, offset) in p.obj.exports.items():
                if index == text and name not in world.alias and world.value(('symbol', name)) == p.address + offset:
                    any_ |= attempt(p, ('Confirmed', f'another object uses {name} at this address'))
                    break
        return any_

    def filling():
        """Place the short objects that fill one gap between two identified objects."""
        at = defaultdict(list)
        for p in short:
            at[p.address].append(p)
        for start, size in gaps(placed, span):
            good = []
            for row in tilings(start, start + size, at):
                here = {**placed, **{p.address: p for p in row}}
                sides = [touching(p, here) for p in row]
                if not all(a and b and any(p.libraries & q.libraries for q in a + b) for p, (a, b) in zip(row, sides)):
                    continue
                try:
                    trial = world_of(placed.values())
                    for k, p in enumerate(row):
                        trial.add(p.facts, p.exports)
                        check_names(p, [*placed.values(), *row[:k]], trial)
                except Contradiction as error:
                    reasons.update({id(p): str(error) for p in row})
                    continue
                good.append(row)
            if good and len({tuple(sorted((a, n) for a, n in names_of(row))) for row in good}) == 1:
                if all([attempt(p, ('Confirmed', 'fills a gap between identified objects')) for p in good[0]]):
                    return True
        return False

    while named() or filling():
        pass
    for p in short:
        if any(p.libraries & q.libraries for side in touching(p, placed) for q in side):
            attempt(p, ('Likely', f'only {p.compared} instructions, beside one object of its library'))

    same, contradicted = alternatives(placed, candidates)
    rejected += contradicted
    for p in candidates:
        if p.address not in placed:
            rejected.append((p.address, p.sources, reasons.get(id(p), 'lies over an identified object'
                             if overlapped(p, placed) else 'short, and nothing beside it confirms it')))
    files = best_files(same)
    for address, here in same.items():
        here = [p for p in here if from_best(p, files)] or here
        names = [tuple(sorted(names_of([p]))) for p in here]
        if len(set(names)) > 1:
            confidence[address] = ('Likely', 'also fits: ' + ', '.join(sorted({n for row in names for _a, n in row})))
        # several libraries hold this object: name the one that stands beside it
        sides = [q for side in touching(placed[address], placed) for q in side]
        if here:
            placed[address] = max(here, key=lambda p: sum(bool(p.libraries & q.libraries) for q in sides))
    return Result(placed, same, confidence, rejected, world)


def overlapped(p, placed):
    return any(q.address < p.address + p.size and p.address < q.address + q.size for q in placed.values())


def names_of(row):
    """[(address, exported name)] of the code of some placements."""
    return [(p.address + o, n) for p in row for n, (i, o) in p.obj.exports.items() if i == p.obj.section('.text').index]


def gaps(placed, span):
    """[(address, size)] of the span that no placed object covers."""
    out, at = [], span[0]
    for address, p in sorted(placed.items()):
        if address > at:
            out.append((at, address - at))
        at = max(at, address + p.size)
    if at < span[1]:
        out.append((at, span[1] - at))
    return out


# ---- checks of the finished result ------------------------------------------------------------------------------
def relink(result, image, base=EXE_BASE):
    """Do the linker's work again: compute every relocated field from the addresses found and compare it.

    Returns (fields equal, [fields that differ], [fields whose value stays unknown]); a field is (address, object).
    """
    equal, wrong, unknown = 0, [], []
    for p in result.placed.values():
        def lookup(variable, p=p):
            if variable[0] == 'symbol' and variable[1] in p.exports:
                variable, offset = p.exports[variable[1]]
                address = result.addresses.value(variable)
                return None if address is None else address + offset
            return result.addresses.value(p.variable(variable[1]) if variable[0] == 'section' else variable)
        for index, address in p.sections.items():
            for rel in p.obj.sections[index].relocations:
                at = address + rel.offset
                value = po.evaluate(rel.value, lookup)
                if value is None:
                    unknown.append((at, p.obj.name))
                    continue
                field_ = {po.REL32: value, po.REL26: value >> 2, po.HI16: (value + 0x8000) >> 16}.get(rel.kind, value)
                word = struct.unpack_from('<I', image, at - base)[0]
                if (word ^ field_) & po.FIELD_MASK[rel.kind]:
                    wrong.append((at, p.obj.name))
                else:
                    equal += 1
    return equal, wrong, unknown


def data_objects(objects, result, image, base=EXE_BASE):
    """[(address, size, name, sources, bytes compared)] of objects that hold no code, only tables or variables.

    Code that uses a table gives its address. The object counts when all its bytes are there and only one address fits.
    """
    wanted, found = from_outside(result), {}
    for obj, sources in objects:
        text = obj.section('.text')
        if text is not None and text.size:
            continue
        for index, section in obj.sections.items():
            names = {n: wanted[n] - o for n, (i, o) in obj.exports.items() if i == index and wanted.get(n) is not None}
            if not section.data or len(set(names.values())) != 1:
                continue
            address = names[min(names)]
            data, mask = po.template(section)
            if compare_bytes(data, mask, image, address - base):
                entry = found.setdefault((address, len(data), '/'.join(sorted(names))), [[], sum(m == 0xFF for m in mask)])
                entry[0] += sources
    longest = {a: max(size for b, size, _n in found if b == a) for a, _s, _n in found}
    return [(a, size, name, *entry) for (a, size, name), entry in sorted(found.items()) if size == longest[a]]


def collisions(result):
    """Pairs of sections, of any objects, that would lie over each other."""
    spans = sorted((a, b, p.obj.name) for p in result.placed.values() for a, b in p.ranges)
    return [(one, two) for one, two in zip(spans, spans[1:]) if two[0] < one[1]]


def from_outside(result):
    """{name: address} of the symbols that the objects use and none of them defines."""
    return {v[1]: result.addresses.value(v) for v in sorted(result.addresses.facts)
            if v[0] == 'symbol' and v[1] not in result.addresses.alias}


# ---- functions of an object -------------------------------------------------------------------------------------
def functions(obj):
    """[(offset, size, name or None)] of an object's code; None is a static function, whose name the object lacks."""
    text = obj.section('.text')
    words = struct.unpack(f'<{len(text.data) // 4}I', text.data[:len(text.data) // 4 * 4])
    names = {}
    for name, (index, offset) in sorted(obj.exports.items()):
        if index == text.index:
            names.setdefault(offset, []).append(name)
    starts = {0, *names}

    def begins(offset):
        """Is the code before `offset` the end of a function (`jr ra` and its delay slot), padding aside?"""
        i = offset // 4 - 1
        while i > 1 and words[i] == 0 and words[i - 1] != JR_RA:
            i -= 1
        return i >= 1 and words[i - 1] == JR_RA

    for section in obj.sections.values():
        for rel in section.relocations:
            value = po.simple(rel.value)
            if value is None or value[0] != ('section', text.index) or not 0 < value[1] < len(text.data):
                continue
            # a call; or the address of code right behind the end of another function (a jump table gives others too;
            # zero words there are variables that the library keeps between its code)
            call = rel.kind == po.REL26 and section is text and words[rel.offset // 4] >> 26 == 3
            if call or begins(value[1]) and words[value[1] // 4]:
                starts.add(value[1])
    starts = sorted(s for s in starts if s < text.size)
    return [(s, e - s, '/'.join(names.get(s, [])) or None) for s, e in zip(starts, starts[1:] + [text.size])]


# ---- input and output -------------------------------------------------------------------------------------------
def signature(obj):
    """A digest that is equal for two objects with the same bytes, fields and names."""
    parts = [(s.index, s.name, bytes(s.data), s.size, [(r.kind, r.offset, r.value) for r in s.relocations])
             for s in obj.sections.values()]
    return hashlib.sha1(repr((parts, sorted(obj.exports.items()))).encode()).hexdigest()


def executable():
    """The retail program's loaded bytes (at 0x80010000)."""
    from bag2_decomp import project_file
    exe = project_file('extracted/USA/SLUS_011.59').read_bytes()
    return exe[0x800:0x800 + struct.unpack_from('<I', exe, 0x1C)[0]]


def load_sdk(folder):
    """([(Object, sources)], [(file, module, reason) that could not be read])."""
    folder = Path(folder)
    by_folder = {Path(v): k for k, v in RELEASES.items()}
    files, found, unread = [], {}, []
    for path in sorted(folder.rglob('*')):
        if not path.is_file() or path.suffix.lower() not in ('.lib', '.obj'):
            continue
        parent = path.parent.relative_to(folder)
        files.append((by_folder.get(parent, f'other: {parent.as_posix()}'), path.name, path.read_bytes()))
    for release, (archive, inner) in ZIPPED_OBJECTS.items():
        if (folder / archive).is_file():
            with zipfile.ZipFile(folder / archive) as z:
                files += [(release, n[len(inner):], z.read(n)) for n in z.namelist()
                          if n.startswith(inner) and n.upper().endswith('.OBJ')]
    for release, file, raw in files:
        stem, library = Path(file).stem.upper(), file.upper().endswith('.LIB')
        try:
            modules = po.read_library(raw) if library else [(stem, raw)]
        except po.FormatError as error:
            unread.append((file, '', str(error)))
            continue
        for name, data in modules:
            try:
                obj = po.parse_object(data, name)
            except (po.FormatError, KeyError) as error:
                unread.append((file, name, str(error)))
                continue
            entry = found.setdefault(signature(obj), (obj, []))
            source = (release, stem, name)
            if source not in entry[1]:
                entry[1].append(source)
    return list(found.values()), unread


def releases_of(placements):
    """The releases, in order, that have an object which fits here."""
    have = {r for p in placements for r, _l, _o in p.sources}
    return [r for r in RELEASES if r in have]


def version_mark(data):
    """(library number, version) of the 8 bytes `Ps`, number, version that every library puts in one object, or None."""
    if len(data) < 8 or data[:2] != b'Ps' or data[3] or data[7]:
        return None
    return data[2], f'{data[6] >> 4}.{data[6] & 15}'


def marks(result, image, base=EXE_BASE):
    """[(library, address, version)] of the version marks of the placed objects, read from the program itself."""
    out = []
    for p in result.placed.values():
        for index, address in p.sections.items():
            data = p.obj.sections[index].data
            for at in range(0, len(data) - 7, 4):
                mark = version_mark(data[at:at + 8]) and version_mark(image[address - base + at:address - base + at + 8])
                if mark:
                    out.append((p.obj.name, address + at, mark[1]))
    return sorted(out, key=lambda m: m[1])


def rows(result, tables=(), static_names=None):
    """Ledger rows: the functions of the placed objects, then the objects that hold only data.

    An object does not say what its static functions are called; static_names = {address: name} gives our own names.
    """
    out = []
    for address, p in sorted(result.placed.items()):
        confidence, evidence = result.confidence[address]
        known = [s for s in p.sources if s[0] in RELEASES] or p.sources
        library = known[0][1] if known else 'unknown'
        for offset, size, name in functions(p.obj):
            kind = 'function'
            if name is None and version_mark(p.obj.section('.text').data[offset:offset + size]):
                kind, name = 'mark', f'{library}_version'
            name = name or (static_names or {}).get(address + offset) or f'{p.obj.name}_{offset:X}'
            out.append({'kind': kind, 'address': f'{address + offset:08X}', 'name': name, 'bytes': size,
                        'library': library, 'object': p.obj.name, 'releases': ' '.join(releases_of(result.same[address])),
                        'confidence': confidence, 'evidence': evidence})
    for address, size, name, sources, compared in tables:
        known = [s for s in sources if s[0] in RELEASES] or sources
        out.append({'kind': 'data', 'address': f'{address:08X}', 'name': name, 'bytes': size, 'library': known[0][1],
                    'object': known[0][2], 'releases': ' '.join(r for r in RELEASES if r in {s[0] for s in sources}),
                    'confidence': 'Confirmed', 'evidence': f'its address is in the code; {compared} bytes equal'})
    return out


def format_csv(table):
    text = io.StringIO()
    writer = csv.DictWriter(text, COLUMNS, lineterminator='\n')
    writer.writeheader()
    writer.writerows(table)
    return text.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--sdk', type=Path, required=True)
    parser.add_argument('--write', action='store_true')
    parser.add_argument('--report', type=Path, help='every detail as JSON (names, addresses and sizes only)')
    args = parser.parse_args()
    image = executable()
    objects, unread = load_sdk(args.sdk)
    result = match(objects, image)
    tables = data_objects(objects, result, image)
    static_names = {int(e['address'], 16): e['name'] for e in json.loads(ANNOTATIONS.read_text(encoding='utf-8'))['externals']}
    table = rows(result, tables, static_names)
    code = [r for r in table if r['kind'] == 'function']
    size = sum(p.size for p in result.placed.values())
    print(f'{len(objects)} different objects read, {len(unread)} not readable')
    print(f'{len(result.placed)} objects placed, {len(code)} functions, {size:,} bytes; {len(tables)} data objects')
    print(dict(Counter(c for c, _e in result.confidence.values())))
    for release in RELEASES:
        fit = [a for a in result.placed if release in releases_of(result.same[a])]
        only = [a for a in fit if releases_of(result.same[a]) == [release]]
        print(f'  {release}: fits {len(fit)}, only this release {len(only)}')
    print('version marks:', ', '.join(f'{name} {version}' for name, _a, version in marks(result, image)))
    print('uncovered:', [(f'{a:08X}', n) for a, n in gaps(result.placed, (LIBRARY_START, TEXT[1]))][:20])
    equal, wrong, unknown = relink(result, image)
    print(f'relocated fields: {equal} equal when linked again, {len(wrong)} different, {len(unknown)} unknown')
    print('sections over each other:', collisions(result)[:5])
    print(f'{len(from_outside(result))} names used by the library are variables or defined outside it')
    if args.report:
        args.report.write_text(json.dumps({
            'objects': [dict(address=f'{a:08X}', size=p.size, object=p.obj.name, compared=p.compared, data=p.data_bytes,
                             different=p.different,
                             sections={p.obj.sections[i].name: f'{v:08X}' for i, v in p.sections.items()},
                             sources=[list(s) for q in result.same[a] for s in q.sources],
                             verdict=result.confidence[a]) for a, p in sorted(result.placed.items())],
            'outside': {n: a and f'{a:08X}' for n, a in from_outside(result).items()},
            'rejected': [(f'{a:08X}', s[:3], r) for a, s, r in result.rejected],
            'unread': unread}, indent=1), encoding='utf-8')
    if args.write:
        LEDGER.write_bytes(format_csv(table).encode())


if __name__ == '__main__':
    main()
