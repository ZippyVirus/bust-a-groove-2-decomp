"""Reader for the object files (LNK) and libraries (LIB) of the PsyQ SDK.

An object is a list of records: raw bytes for a section, symbols, and relocations. A relocation names one field of the
bytes before it (a jal target, the high or low half of an address, a whole word) and an expression for its value, such
as "symbol 5 + 8". The linker puts the value there, so these fields, and no others, differ between the object and the
finished program.

Nothing of the SDK is kept in this repository; the files are read from a folder of your own.
"""
import struct
from dataclasses import dataclass, field

REL32, REL26, HI16, LO16, GP16 = 'rel32', 'rel26', 'hi16', 'lo16', 'gp16'
# record value -> kind (MIPS, little endian)
RELOCATIONS = {16: REL32, 30: GP16, 74: REL26, 82: HI16, 84: LO16}
FIELD_MASK = {REL32: 0xFFFFFFFF, REL26: 0x03FFFFFF, HI16: 0xFFFF, LO16: 0xFFFF, GP16: 0xFFFF}


class FormatError(ValueError):
    """The file holds a record this reader does not know: nothing is guessed or skipped."""


@dataclass
class Relocation:
    kind: str
    offset: int         # in its section
    value: tuple        # the expression: a number, a variable, or (operator, left, right)

    @property
    def simple(self):
        """(variable, addend) when the value is one address plus a constant, else None."""
        return simple(self.value)


@dataclass
class Section:
    index: int
    name: str
    align: int = 1
    data: bytearray = field(default_factory=bytearray)
    size: int = 0       # with the zeroes of a section that has no bytes in the file
    relocations: list = field(default_factory=list)


@dataclass
class Object:
    name: str
    sections: dict = field(default_factory=dict)        # index -> Section
    exports: dict = field(default_factory=dict)         # name -> (section index, offset)
    locals: list = field(default_factory=list)          # (name, section index, offset)
    imports: set = field(default_factory=set)
    common: dict = field(default_factory=dict)          # name -> (section index, size): given room by the linker

    def section(self, name):
        for section in self.sections.values():
            if section.name == name:
                return section
        return None


class _Cursor:
    def __init__(self, data, at=0):
        self.data, self.at = data, at

    def take(self, fmt):
        size = struct.calcsize('<' + fmt)
        if self.at + size > len(self.data):
            raise FormatError('the file ends inside a record')
        values = struct.unpack_from('<' + fmt, self.data, self.at)
        self.at += size
        return values[0] if len(values) == 1 else values

    def raw(self, size):
        if self.at + size > len(self.data):
            raise FormatError('the file ends inside a record')
        self.at += size
        return self.data[self.at - size:self.at]

    def text(self):
        return self.raw(self.take('B')).decode('latin-1')


OPERATORS = {44: '+', 46: '-', 48: '*', 50: '/', 52: '&', 54: '|', 56: '^'}


def _expression(cur):
    """A tree of ('number', n), ('symbol', number), ('section', index), ('start' or 'end', index), (operator, l, r)."""
    op = cur.take('B')
    if op == 0:
        return 'number', cur.take('I')
    if op == 2:
        return 'symbol', cur.take('H')
    if op == 4:
        return 'section', cur.take('H')
    if op in (12, 22):      # first and last address of a whole section of the program
        return ('start' if op == 12 else 'end'), cur.take('H')
    if op in OPERATORS:     # the right operand comes first
        right = _expression(cur)
        return OPERATORS[op], _expression(cur), right
    raise FormatError(f'unknown expression operator {op}')


def simple(value):
    if value[0] in ('symbol', 'section', 'start', 'end'):
        return value, 0
    if value[0] == '+':
        for one, other in ((value[1], value[2]), (value[2], value[1])):
            inner = simple(one)
            if inner and other[0] == 'number':
                return inner[0], inner[1] + other[1]
    if value[0] == '-' and value[2][0] == 'number':
        inner = simple(value[1])
        if inner:
            return inner[0], inner[1] - value[2][1]
    return None


def evaluate(value, lookup):
    """The number an expression stands for; lookup(variable) gives an address, or None when it is not known."""
    if value[0] == 'number':
        return value[1]
    if value[0] in OPERATORS.values():
        left, right = evaluate(value[1], lookup), evaluate(value[2], lookup)
        if left is None or right is None:
            return None
        return {'+': lambda: left + right, '-': lambda: left - right, '*': lambda: left * right,
                '/': lambda: left // right, '&': lambda: left & right, '|': lambda: left | right,
                '^': lambda: left ^ right}[value[0]]() & 0xFFFFFFFF
    return lookup(value)


def _named(value, symbols, sections):
    """The same expression with symbol numbers replaced by names, and whole sections by their names."""
    if value[0] == 'symbol':
        return 'symbol', symbols[value[1]]
    if value[0] in ('start', 'end'):
        return value[0], sections[value[1]].name
    if value[0] in OPERATORS.values():
        return value[0], _named(value[1], symbols, sections), _named(value[2], symbols, sections)
    return value


def parse_object(data, name=''):
    """The Object in the bytes of one LNK file."""
    cur = _Cursor(data)
    if cur.raw(3) != b'LNK' or cur.take('B') != 2:
        raise FormatError('not an LNK object of version 2')
    obj = Object(name)
    symbols = {}            # number -> name
    pending = []            # (section, Relocation with numbers)
    current, chunk = None, 0
    while True:
        op = cur.take('B')
        if op == 0:
            break
        if op == 2:
            raw = cur.raw(cur.take('H'))
            chunk = len(current.data)
            current.data += raw
            current.size = max(current.size, len(current.data))
        elif op == 6:
            current = obj.sections[cur.take('H')]
            chunk = len(current.data)
        elif op == 8:
            size = cur.take('I')
            chunk = len(current.data)
            if current.name in ('.bss', '.sbss'):
                current.size += size
            else:
                current.data += bytes(size)
                current.size = len(current.data)
        elif op == 10:
            code, offset = cur.take('BH')
            value = _expression(cur)
            if code not in RELOCATIONS:
                raise FormatError(f'unknown relocation {code}')
            pending.append((current, Relocation(RELOCATIONS[code], chunk + offset, value)))
        elif op == 12:
            number, section, offset = cur.take('HHI')
            symbols[number] = cur.text()
            obj.exports[symbols[number]] = (section, offset)
        elif op == 14:
            number = cur.take('H')
            symbols[number] = cur.text()
            obj.imports.add(symbols[number])
        elif op == 16:
            index, _group, align = cur.take('HHB')
            obj.sections[index] = Section(index, cur.text(), align)
        elif op == 18:
            section, offset = cur.take('HI')
            obj.locals.append((cur.text(), section, offset))
        elif op == 28:
            cur.take('H')
            cur.text()
        elif op == 46:
            cur.take('B')
        elif op == 48:
            number, section, size = cur.take('HHI')
            symbols[number] = cur.text()
            obj.common[symbols[number]] = (section, size)
        elif op in (50, 60):                # source line numbers
            cur.take('H')
        elif op == 52:
            cur.take('HB')
        elif op == 54:
            cur.take('HH')
        elif op == 56:
            cur.take('HI')
        elif op == 58:
            cur.take('HIH')
        elif op == 74:                      # debugger records: start and end of a function, of a block, definitions
            cur.take('HIHIHIHII')
            cur.text()
        elif op in (76, 78, 80):
            cur.take('HII')
        elif op == 82:
            cur.take('HIHHI')
            cur.text()
        elif op == 84:
            cur.take('HIHHI')
            for _ in range(cur.take('H')):
                cur.take('H')
            cur.text()
            cur.text()
        else:
            raise FormatError(f'unknown record {op} at {cur.at - 1:#x}')
    for section, rel in pending:
        rel.value = _named(rel.value, symbols, obj.sections)
        section.relocations.append(rel)
    return obj


def read_library(data):
    """[(module name, object bytes)] of one LIB file."""
    cur = _Cursor(data)
    if cur.raw(3) != b'LIB' or cur.take('B') != 1:
        raise FormatError('not a LIB file of version 1')
    modules = []
    while cur.at < len(data):
        start = cur.at
        name = cur.raw(8).decode('latin-1').rstrip(' \0')
        _date, offset, size = cur.take('III')
        if size <= offset or start + size > len(data):
            raise FormatError(f'module {name}: impossible size')
        modules.append((name, bytes(data[start + offset:start + size])))
        cur.at = start + size
    return modules


def template(section):
    """(bytes, mask): mask bytes are 0xFF where the program must equal the object and 0 inside a relocated field."""
    data, mask = bytes(section.data), bytearray(b'\xFF' * len(section.data))
    for rel in section.relocations:
        if rel.offset + 4 > len(data):
            raise FormatError('a relocation outside its section')
        word = struct.unpack_from('<I', mask, rel.offset)[0] & ~FIELD_MASK[rel.kind]
        struct.pack_into('<I', mask, rel.offset, word)
    return data, bytes(mask)
