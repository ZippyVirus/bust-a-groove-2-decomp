"""Text-level hill-climb search for C spellings that match PsyQ CC1PSX 2.95.2 retail code.

Rewrites a single C function in place (swapping independent statements, changing integer local
types, inlining or splitting local initialisers, reordering chained assignments, swapping
commutative operands, reassociating sums, dropping casts, expanding compound assignments,
duplicating a common tail into if/else arms, and flipping if-comparisons), compiles each variant
through CC1PSX + maspsx + GNU as/ld with every other split function stubbed out, and scores the
resulting machine words against the retail binary.

Hill climb: each function keeps a pool of its best-scoring variants (lowest penalty first; 0 is
byte-exact). Each round generates single-step rewrites of the current best (or random 1-3 step
chains from the top of the pool once single-step moves are exhausted), evaluates them in parallel,
and merges non-overlapping line hunks from improvements found in the same round.

Warning: rewrites are designed to preserve C behaviour, but text-level transforms (especially cast
removal or type changes) can subtly alter semantics when the result is not byte-exact. Any
non-exact improvement must still pass tools/game_flow_diff.py before being accepted.

Example:
  python tools/match_search.py game_flow_retail Match_ResetState --minutes 10 --workers 8
"""

from __future__ import annotations

import argparse
import concurrent.futures as cf
import difflib
import importlib.util
import itertools
import os
from pathlib import Path
import random
import re
import struct
import subprocess
import sys
import threading
import time
from typing import Callable, Collection, Iterator, NamedTuple, Sequence

INF_PENALTY = 1e9
INT_TYPES = ('s32', 'u32', 's16', 'u16', 'u8', 's8')
C_KEYWORDS = frozenset({
    'auto', 'break', 'case', 'char', 'const', 'continue', 'default', 'do', 'double', 'else',
    'enum', 'extern', 'float', 'for', 'goto', 'if', 'inline', 'int', 'long', 'register', 'return',
    'short', 'signed', 'sizeof', 'static', 'struct', 'switch', 'typedef', 'union', 'unsigned',
    'void', 'volatile', 'while', '__asm__', 'asm', 's8', 'u8', 's16', 'u16', 's32', 'u32', 'f32',
})
CONTROL_PREFIXES = (
    'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default',
    'break', 'return', 'goto', 'continue', '__asm__', 'asm',
)

Hunk = tuple[int, int, tuple[str, ...]]
Mutation = tuple[str, str]


class StmtInfo(NamedTuple):
    """Lightweight read/write/call summary for one C statement."""

    has_call: bool
    writes: frozenset[str]
    reads: frozenset[str]
    mem_writes: tuple[tuple[str, str], ...]
    mem_reads: tuple[tuple[str, str], ...]
    reads_mem: bool
    touches_observable: bool


# ---------------------------------------------------------------------------------------------- scoring & ELF parsing


def norm_word(word: int) -> int:
    """Normalise a MIPS instruction word to its opcode/function shape for sequence alignment."""
    op = word >> 26
    if op == 0:
        if not word:
            return 0x9999
        funct = word & 0x3F
        return funct | (word & 0x7C0 if funct in (0, 2, 3) else 0)
    if op == 1:
        return 0x10000 | ((word >> 16) & 31)
    if op in (0x10, 0x12):
        return 0x20000 | (word & 0x3E0003F)
    return 0x4000000 | op


def penalty(
    retail_words: Sequence[int],
    built_words: Sequence[int],
    retail_norm: Sequence[int] | None = None,
) -> float:
    """Compute mismatch penalty between retail and compiled MIPS words (0 = exact match)."""
    if len(retail_words) == len(built_words) and all(a == b for a, b in zip(retail_words, built_words)):
        return 0
    r_norm = list(retail_norm) if retail_norm is not None else [norm_word(w) for w in retail_words]
    b_norm = [norm_word(w) for w in built_words]
    cost: float = 1
    matcher = difflib.SequenceMatcher(None, r_norm, b_norm, autojunk=False)
    for tag, a, a2, c, c2 in matcher.get_opcodes():
        if tag != 'equal':
            cost += 30 * max(a2 - a, c2 - c)
            continue
        for x, y in zip(retail_words[a:a2], built_words[c:c2]):
            if x == y:
                continue
            op = x >> 26
            if op in (2, 3):
                cost += 10
                continue
            shifts = (21, 16, 11) if op == 0 else (21, 16)
            regs = sum(((x >> s) & 31) != ((y >> s) & 31) for s in shifts)
            cost += 4 * regs
            if op and ((x ^ y) & 0xFFFF):
                if op in (1, 4, 5, 6, 7):
                    cost += 0.5
                elif ((x >> 21) & 31) == 29:
                    cost += 1
                else:
                    cost += 3
    return cost


def elf_words(data: bytes) -> dict[str, tuple[int, ...]]:
    """Extract {function_name: (word, ...)} from .match.<name> sections of a linked 32-bit LE ELF."""
    shoff, = struct.unpack_from('<I', data, 0x20)
    size, count, strx = struct.unpack_from('<HHH', data, 0x2E)
    sections = [struct.unpack_from('<10I', data, shoff + i * size) for i in range(count)]
    str_off = sections[strx][4]
    out: dict[str, tuple[int, ...]] = {}
    for sec in sections:
        end = data.index(b'\0', str_off + sec[0])
        name = data[str_off + sec[0]:end].decode('utf-8')
        if name.startswith('.match.'):
            out[name[7:]] = struct.unpack_from(f'<{sec[5] // 4}I', data, sec[4])
    return out


# ---------------------------------------------------------------------------------------------- C span & hunk helpers


def strip_gcc_extensions(text: str) -> str:
    """Strip GCC __attribute__/__asm__/__inline__/__extension__ for top-level header scanning."""
    text = re.sub(r'\b__inline__\b', 'inline', text)
    text = re.sub(r'\b__extension__\b', '', text)
    pat = re.compile(r'\b(?:__attribute__|__asm__|asm)\b\s*(?:volatile|__volatile__)?\s*\(')
    out: list[str] = []
    pos = 0
    while (match := pat.search(text, pos)) is not None:
        out.append(text[pos:match.start()])
        depth = 1
        idx = match.end()
        while depth and idx < len(text):
            depth += (text[idx] == '(') - (text[idx] == ')')
            idx += 1
        pos = idx
    out.append(text[pos:])
    return ''.join(out)


def preprocessed_spans(text: str) -> dict[str, tuple[int, int, int]]:
    """Map function name -> (decl_start, open_brace, close_end) in preprocessed C text."""
    out: dict[str, tuple[int, int, int]] = {}
    depth = 0
    last = 0
    start = 0
    for match in re.finditer(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{};]', text):
        ch = match.group(0)
        if ch == '{':
            if depth == 0:
                start = match.start()
            depth += 1
        elif ch == '}':
            depth -= 1
            if depth == 0:
                head = strip_gcc_extensions(text[last:start]).strip()
                ident = re.search(r'(\w+)\s*\(', head)
                if ident and '=' not in head and head.endswith(')') and not head.startswith('typedef'):
                    out[ident.group(1)] = (last, start, match.end())
                    last = match.end()
        elif ch == ';' and depth == 0:
            last = match.end()
    return out


def func_span(source: str, name: str) -> tuple[int, int]:
    """Return (start, end) character offsets of function `name` in C source text."""
    pattern = re.compile(
        r'^[A-Za-z_][^;{}\n]*\b' + re.escape(name) + r'\s*\([^;{}]*\)\s*\n?\{',
        re.M,
    )
    matches = list(pattern.finditer(source))
    if not matches:
        raise KeyError(f'function {name!r} not found in source')
    match = matches[-1]
    close = re.search(r'^\}[ \t]*(?:\n|$)', source[match.end():], re.M)
    if close is None:
        raise ValueError(f'closing brace not found for function {name!r}')
    return match.start(), match.end() + close.end()


def source_functions(source: str) -> list[str]:
    """Return non-inline C function names defined at top level in `source`, in file order."""
    pat = re.compile(r'^(?:static\s+)?[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\n?\{', re.M)
    names: list[str] = []
    for match in pat.finditer(source):
        name = match.group(1)
        head = source[match.start():match.end()].lstrip()
        if name in C_KEYWORDS or head.startswith(('static inline', 'inline')):
            continue
        names.append(name)
    return names


def hunk(base: str, variant: str) -> Hunk:
    """Compute the minimal line-level (start, end, replacement_lines) edit from `base` to `variant`."""
    a = base.split('\n')
    b = variant.split('\n')
    i = 0
    limit = min(len(a), len(b))
    while i < limit and a[i] == b[i]:
        i += 1
    j = 0
    while j < limit - i and a[-1 - j] == b[-1 - j]:
        j += 1
    return i, len(a) - j, tuple(b[i:len(b) - j])


def _hunks_overlap(a: Hunk, b: Hunk) -> bool:
    """Return True if two line hunks overlap or touch at a zero-width insertion point."""
    if a[0] == a[1] or b[0] == b[1]:
        return not (a[1] < b[0] or b[1] < a[0])
    return not (a[1] <= b[0] or b[1] <= a[0])


def merge_hunks(base: str, hunks: Sequence[Hunk]) -> str:
    """Apply non-overlapping hunks (in priority order) onto `base`."""
    lines = base.split('\n')
    used: list[Hunk] = []
    for item in hunks:
        if all(not _hunks_overlap(item, existing) for existing in used):
            used.append(item)
    for start, end, repl in sorted(used, reverse=True):
        lines[start:end] = repl
    return '\n'.join(lines)


# ---------------------------------------------------------------------------------------------- C statement analysis


def _strip_comments(line: str) -> str:
    """Remove C block and line comments from a single line."""
    line = re.sub(r'/\*.*?\*/', '', line)
    line = re.sub(r'//.*$', '', line)
    if '/*' in line:
        line = line.split('/*', 1)[0]
    return line.rstrip()


def _has_call(expr: str) -> bool:
    """Return True if `expr` contains a C function call."""
    return bool(re.search(
        r'\b(?!if|for|while|switch|return|sizeof|s8|u8|s16|u16|s32|u32|f32)\w+\s*\(',
        expr,
    ))


def _balanced_delims(text: str) -> bool:
    """Return True if parentheses and square brackets are balanced in `text`."""
    p = b = 0
    for ch in text:
        if ch == '(':
            p += 1
        elif ch == ')':
            p -= 1
        elif ch == '[':
            b += 1
        elif ch == ']':
            b -= 1
        if p < 0 or b < 0:
            return False
    return p == 0 and b == 0


def _body_start_line(lines: Sequence[str]) -> int | None:
    """Return the index of the function's opening `{` line, or None if missing."""
    for i, line in enumerate(lines):
        if line.rstrip().endswith('{'):
            return i
    return None


def _is_declaration(stmt: str) -> bool:
    """Return True if `stmt` (comments stripped) is a local variable declaration."""
    s = stmt.strip()
    if not s or not s.endswith(';'):
        return False
    first = re.match(r'^(\w+)\b', s)
    if not first or first.group(1) in CONTROL_PREFIXES:
        return False
    return bool(re.match(
        r'^(?:(?:static|register|const|volatile|unsigned|signed|struct|union|enum)\s+)*'
        r'[A-Za-z_]\w*\s+\*?\s*[A-Za-z_]\w*(?:\s*\[[^\]]*\])?'
        r'(?:\s*,\s*\*?\s*[A-Za-z_]\w*(?:\s*\[[^\]]*\])?|\s*=\s*.+)?\s*;$',
        s,
    ))


def _function_locals(text: str) -> set[str]:
    """Collect parameter and local variable names declared in a single C function."""
    names: set[str] = set()
    sig_match = re.search(r'\(([^;{}]*)\)\s*\n?\{', text)
    if sig_match:
        params = sig_match.group(1).strip()
        if params and params != 'void':
            for part in params.split(','):
                part = re.sub(r'\[[^\]]*\]', '', part).strip()
                ident = re.search(r'([A-Za-z_]\w*)\s*$', part)
                if ident and ident.group(1) not in C_KEYWORDS:
                    names.add(ident.group(1))
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return names
    for line in lines[body0 + 1:]:
        s = _strip_comments(line).strip()
        if not _is_declaration(s):
            continue
        # Strip leading qualifiers and base type, then pull declared variable names.
        decl = re.sub(
            r'^(?:(?:static|register|const|volatile|unsigned|signed|struct|union|enum)\s+)*'
            r'[A-Za-z_]\w*\s+',
            '',
            s[:-1],
        )
        for item in decl.split(','):
            lhs = item.split('=', 1)[0]
            lhs = re.sub(r'\[[^\]]*\]', '', lhs).strip().lstrip('*').strip()
            if re.fullmatch(r'[A-Za-z_]\w*', lhs) and lhs not in C_KEYWORDS:
                names.add(lhs)
    return names


def _address_taken_vars(text: str) -> set[str]:
    """Return identifiers whose address is taken via unary `&name` in `text`."""
    taken: set[str] = set()
    cleaned = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    cleaned = re.sub(r'//.*$', '', cleaned, flags=re.M)
    for match in re.finditer(r'(?<![\w)\]])&\s*\(?\s*([A-Za-z_]\w*)\b(?!\s*->)', cleaned):
        taken.add(match.group(1))
    return taken


def _extract_identifiers(expr: str) -> set[str]:
    """Return variable identifiers referenced in `expr` (excluding member names and keywords)."""
    # Remove string/char literals and struct member names after . or ->.
    cleaned = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '', expr)
    cleaned = re.sub(r'(?:->|\.)\s*[A-Za-z_]\w*', '', cleaned)
    # Remove function names immediately before `(`.
    cleaned = re.sub(r'\b[A-Za-z_]\w*(?=\s*\()', '', cleaned)
    return {
        m.group(0)
        for m in re.finditer(r'\b[A-Za-z_]\w*\b', cleaned)
        if m.group(0) not in C_KEYWORDS
    }


def _classify_lvalue(lval: str) -> tuple[str | None, tuple[str, str] | None, set[str]]:
    """Classify an assignment target into (direct_var, mem_access, extra_reads)."""
    lv = lval.strip()
    if re.fullmatch(r'[A-Za-z_]\w*', lv):
        return lv, None, set()
    m_arrow = re.fullmatch(r'([A-Za-z_]\w*)->([A-Za-z_]\w*)', lv)
    if m_arrow:
        return None, ('field', f'{m_arrow.group(1)}->{m_arrow.group(2)}'), {m_arrow.group(1)}
    m_dot = re.fullmatch(r'([A-Za-z_]\w*)\.([A-Za-z_]\w*)', lv)
    if m_dot:
        return None, ('dot', f'{m_dot.group(1)}.{m_dot.group(2)}'), {m_dot.group(1)}
    m_idx = re.fullmatch(r'([A-Za-z_]\w*)\[\s*(\d+|0[xX][0-9a-fA-F]+)\s*\]', lv)
    if m_idx:
        idx_val = int(m_idx.group(2), 0)
        return None, ('const_idx', f'{m_idx.group(1)}[{idx_val}]'), {m_idx.group(1)}
    return None, ('indirect', lv), _extract_identifiers(lv)


def _extract_mem_reads(expr: str) -> tuple[list[tuple[str, str]], bool]:
    """Extract memory access descriptors from an expression and whether it reads memory."""
    accesses: list[tuple[str, str]] = []
    reads_mem = False
    for m in re.finditer(r'\b([A-Za-z_]\w*)->([A-Za-z_]\w*)\b', expr):
        accesses.append(('field', f'{m.group(1)}->{m.group(2)}'))
        reads_mem = True
    for m in re.finditer(r'\b([A-Za-z_]\w*)\.([A-Za-z_]\w*)\b', expr):
        accesses.append(('dot', f'{m.group(1)}.{m.group(2)}'))
        reads_mem = True
    for m in re.finditer(r'\b([A-Za-z_]\w*)\[([^\[\]]+)\]', expr):
        idx = m.group(2).strip()
        if re.fullmatch(r'\d+|0[xX][0-9a-fA-F]+', idx):
            accesses.append(('const_idx', f'{m.group(1)}[{int(idx, 0)}]'))
        else:
            accesses.append(('indirect', f'{m.group(1)}[{idx}]'))
        reads_mem = True
    if re.search(r'(?<![\w)\]])\*\s*(?:\(|[A-Za-z_])', expr):
        accesses.append(('indirect', '*'))
        reads_mem = True
    return accesses, reads_mem


def _is_likely_constant(name: str) -> bool:
    """Return True for ALL_CAPS macro constants (which are not mutable globals)."""
    return name.isupper() and any(ch.isalpha() for ch in name)


def _analyze_statement(stmt: str, locals_set: set[str], addr_taken: set[str]) -> StmtInfo:
    """Summarize calls, variable reads/writes, and memory accesses for one C statement."""
    s = _strip_comments(stmt).strip()
    if s.endswith(';'):
        s = s[:-1].strip()
    has_call = _has_call(s)
    writes: set[str] = set()
    reads: set[str] = set()
    mem_writes: list[tuple[str, str]] = []
    mem_reads: list[tuple[str, str]] = []
    reads_mem = False

    # Handle declaration with optional initialiser.
    if _is_declaration(s + ';'):
        decl = re.sub(
            r'^(?:(?:static|register|const|volatile|unsigned|signed|struct|union|enum)\s+)*'
            r'[A-Za-z_]\w*\s+',
            '',
            s,
        )
        if '=' in decl:
            lhs_raw, rhs = decl.split('=', 1)
            name = lhs_raw.strip().lstrip('*').strip()
            if re.fullmatch(r'[A-Za-z_]\w*', name):
                writes.add(name)
            reads |= _extract_identifiers(rhs)
            mr, rm = _extract_mem_reads(rhs)
            mem_reads.extend(mr)
            reads_mem |= rm
    else:
        # Handle ++ / -- mutations anywhere in the statement.
        for m in re.finditer(r'(?:\+\+|--)\s*([A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\]]*\])*)|'
                             r'([A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\]]*\])*)\s*(?:\+\+|--)', s):
            target = m.group(1) or m.group(2)
            var, mem, extra = _classify_lvalue(target)
            if var:
                writes.add(var)
                reads.add(var)
            if mem:
                mem_writes.append(mem)
                mem_reads.append(mem)
                reads_mem = True
            reads |= extra

        # Split chained or compound assignments at top-level (not inside parens/brackets).
        assign_parts = _split_top_level_assignments(s)
        if len(assign_parts) > 1:
            rhs = assign_parts[-1][0]
            reads |= _extract_identifiers(rhs)
            mr, rm = _extract_mem_reads(rhs)
            mem_reads.extend(mr)
            reads_mem |= rm
            for lval, op in assign_parts[:-1]:
                var, mem, extra = _classify_lvalue(lval)
                if var:
                    writes.add(var)
                    if op != '=':
                        reads.add(var)
                if mem:
                    mem_writes.append(mem)
                    if op != '=':
                        mem_reads.append(mem)
                        reads_mem = True
                reads |= extra
        else:
            reads |= _extract_identifiers(s)
            mr, rm = _extract_mem_reads(s)
            mem_reads.extend(mr)
            reads_mem |= rm

    all_vars = writes | reads
    touches_global = any(v not in locals_set and not _is_likely_constant(v) for v in all_vars)
    touches_addr_taken = bool(all_vars & addr_taken)
    touches_observable = bool(mem_writes) or reads_mem or touches_global or touches_addr_taken
    return StmtInfo(
        has_call=has_call,
        writes=frozenset(writes),
        reads=frozenset(reads),
        mem_writes=tuple(mem_writes),
        mem_reads=tuple(mem_reads),
        reads_mem=reads_mem,
        touches_observable=touches_observable,
    )


def _split_top_level_assignments(expr: str) -> list[tuple[str, str]]:
    """Split `a = b += c` into `[('a', '='), ('b', '+='), ('c', '')]` at paren/bracket depth 0."""
    parts: list[tuple[str, str]] = []
    depth = 0
    start = 0
    i = 0
    n = len(expr)
    while i < n:
        ch = expr[i]
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        elif depth == 0:
            op = _match_assign_op(expr, i)
            if op:
                parts.append((expr[start:i].strip(), op))
                i += len(op)
                start = i
                continue
        i += 1
    parts.append((expr[start:].strip(), ''))
    return parts


def _match_assign_op(expr: str, idx: int) -> str | None:
    """Return the C assignment operator starting at `expr[idx]`, or None."""
    for op in ('<<=', '>>=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^='):
        if expr.startswith(op, idx):
            return op
    if expr[idx] == '=':
        prev = expr[idx - 1] if idx > 0 else ''
        nxt = expr[idx + 1] if idx + 1 < len(expr) else ''
        if prev not in ('=', '!', '<', '>') and nxt != '=':
            return '='
    return None


def _mem_disjoint(a: tuple[str, str], b: tuple[str, str]) -> bool:
    """Return True only when two memory accesses are provably disjoint."""
    if a[0] != b[0] or a[0] == 'indirect':
        return False
    if a[0] == 'field':
        ba, fa = a[1].split('->', 1)
        bb, fb = b[1].split('->', 1)
        return ba == bb and fa != fb
    if a[0] == 'dot':
        ba, fa = a[1].split('.', 1)
        bb, fb = b[1].split('.', 1)
        return ba == bb and fa != fb
    if a[0] == 'const_idx':
        ba, ia = a[1].split('[', 1)
        bb, ib = b[1].split('[', 1)
        return ba == bb and ia != ib
    return False


def _prev_code_line(lines: Sequence[str], idx: int) -> str:
    """Return the nearest non-blank, non-comment line before `idx` (comments stripped)."""
    for k in range(idx - 1, -1, -1):
        cleaned = _strip_comments(lines[k]).strip()
        if cleaned:
            return cleaned
    return ''


def _is_swappable_line(line: str) -> bool:
    """Return True if `line` is a standalone single-line C statement eligible for reordering."""
    s = _strip_comments(line).strip()
    if not s or not s.endswith(';'):
        return False
    if not _balanced_delims(s):
        return False
    first = re.match(r'^(\w+)\b', s)
    if first and first.group(1) in CONTROL_PREFIXES:
        return False
    if re.match(r'^[A-Za-z_]\w*\s*:', s):
        return False
    return True


def _preceded_by_braceless_header(lines: Sequence[str], idx: int) -> bool:
    """Return True if `lines[idx]` could be the body of a braceless if/else/for/while/do."""
    prev = _prev_code_line(lines, idx)
    if not prev:
        return True
    if prev[-1] in ';{}:':
        return False
    return True


def can_swap_statements(
    a: str,
    b: str,
    locals_set: set[str] | None = None,
    addr_taken: set[str] | None = None,
) -> bool:
    """Return True if swapping statements `a` and `b` preserves data and call dependencies."""
    if not _is_swappable_line(a) or not _is_swappable_line(b):
        return False
    sa = _strip_comments(a).strip()
    sb = _strip_comments(b).strip()
    decl_a = _is_declaration(sa)
    decl_b = _is_declaration(sb)
    if decl_a != decl_b:
        return False
    if decl_a and decl_b and '=' not in sa and '=' not in sb:
        return True

    locs = locals_set if locals_set is not None else set()
    taken = addr_taken if addr_taken is not None else set()
    ia = _analyze_statement(sa, locs, taken)
    ib = _analyze_statement(sb, locs, taken)

    if ia.has_call and ib.has_call:
        return False
    if ia.has_call or ib.has_call:
        call_info, other_info = (ia, ib) if ia.has_call else (ib, ia)
        if other_info.touches_observable:
            return False
        if other_info.writes & (call_info.reads | call_info.writes):
            return False
        if call_info.writes & (other_info.reads | other_info.writes):
            return False
        return True

    if ia.writes & (ib.reads | ib.writes):
        return False
    if ib.writes & (ia.reads | ia.writes):
        return False

    if ia.mem_writes and (ib.mem_writes or ib.reads_mem):
        b_mem = list(ib.mem_writes) + list(ib.mem_reads)
        if not b_mem:
            return False
        if not all(_mem_disjoint(ma, mb) for ma in ia.mem_writes for mb in b_mem):
            return False
    if ib.mem_writes and (ia.mem_writes or ia.reads_mem):
        a_mem = list(ia.mem_writes) + list(ia.mem_reads)
        if not a_mem:
            return False
        if not all(_mem_disjoint(mb, ma) for mb in ib.mem_writes for ma in a_mem):
            return False
    return True


# ---------------------------------------------------------------------------------------------- rewrite generators


_SINGLE_DECL_RE = re.compile(r'^(\s+)((?:register )?)(\w+) (\*?)(\w+)( = (.*))?;(\s*/\*.*\*/)?$')
_MULTI_DECL_RE = re.compile(r'^(\s+)(\w+) (\w+(?:, \w+)+);$')
_CHAIN_ASSIGN_RE = re.compile(r'^(\s+)(\S[^=]*?) = (\S[^=]*?) = ([^=]+);$')
_COMPOUND_ASSIGN_RE = re.compile(r'^(\s+)(\w[\w\->.\[\]]*) (\+|-|\||&)= (.*);$')
_IF_CMP_RE = re.compile(r'^(\s+)if \((.*) (<|>=|==|!=|>|<=) (.*)\)( \{)?$')
_COMM_RE = re.compile(
    r'(?<=[=(,\[?:] )(\(?[\w.\[\]>-]+(?:\([^()]*\))?) ([+*|&^]) ([\w.\[\]>-]+)(?=[;),\]]| [<>=!:?])'
    r'|(?<=[(\[])([\w.\[\]>-]+) ([+*|&^]) ([\w.\[\]>-]+)(?=[;),\]])'
)


def rewrite_local_types(text: str) -> Iterator[Mutation]:
    """Yield variants changing integer local declarations to other integer widths/signedness."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        line = lines[i]
        m = _SINGLE_DECL_RE.match(line)
        if m and m.group(3) in INT_TYPES and not m.group(4):
            ty, name = m.group(3), m.group(5)
            for alt_ty in INT_TYPES:
                if alt_ty != ty:
                    new_line = line[:m.start(3)] + alt_ty + line[m.end(3):]
                    yield f'type {name}:{alt_ty}', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])
        mm = _MULTI_DECL_RE.match(line)
        if mm and mm.group(2) in INT_TYPES:
            ind, ty, names_str = mm.group(1), mm.group(2), mm.group(3)
            for alt_ty in INT_TYPES:
                if alt_ty != ty:
                    yield f'types {names_str}:{alt_ty}', '\n'.join(
                        lines[:i] + [f'{ind}{alt_ty} {names_str};'] + lines[i + 1:]
                    )


def rewrite_split_multi_decl(text: str) -> Iterator[Mutation]:
    """Yield variants splitting `s32 a, b;` into separate single-variable declarations."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        mm = _MULTI_DECL_RE.match(lines[i])
        if mm and mm.group(2) in INT_TYPES:
            ind, ty, names_str = mm.group(1), mm.group(2), mm.group(3)
            decls = [f'{ind}{ty} {n};' for n in names_str.split(', ')]
            yield 'undecl', '\n'.join(lines[:i] + decls + lines[i + 1:])


def _is_var_modified(name: str, rest: str) -> bool:
    """Return True if `name` is reassigned, incremented/decremented, or has its address taken."""
    esc = re.escape(name)
    assign_pat = (
        rf'(?<![\w>.]){esc}\s*(?:=(?!=)|[+\-*/%&|^]=|<<=|>>=|\+\+|--)'
        rf'|(?:\+\+|--)\s*{esc}\b'
        rf'|&\s*\(?\s*{esc}\b(?!\s*->)'
    )
    return bool(re.search(assign_pat, rest))


def rewrite_inline_local(text: str) -> Iterator[Mutation]:
    """Yield variants that inline a single-assignment, non-address-taken local initialiser."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        m = _SINGLE_DECL_RE.match(lines[i])
        if not m or (m.group(3) not in INT_TYPES and not m.group(4)) or m.group(3) in ('return', 'goto'):
            continue
        ty, star, name, init = m.group(3), m.group(4), m.group(5), m.group(7)
        if not init or _has_call(init) or '++' in init or '--' in init:
            continue
        rest = '\n'.join(lines[i + 1:])
        esc = re.escape(name)
        if not re.search(rf'(?<![\w>.]){esc}\b', rest):
            continue
        if _is_var_modified(name, rest):
            continue
        # Ensure variables read by `init` are not modified in `rest` (skipping &sym base).
        init_check = init[1:] if init.startswith('&') and star else init
        if any(_is_var_modified(v, rest) for v in _extract_identifiers(init_check)):
            continue
        if init.startswith('&') and star:
            r2 = re.sub(rf'(?<![\w>.]){esc}->', lambda _q: init[1:] + '.', rest)
        else:
            r2 = rest
        cast = '' if star or ty == 's32' else f'({ty})'
        inner = f'({init})' if ty != 's32' and not star else init
        repl = f'({cast}{inner})'
        r2 = re.sub(rf'(?<![\w>.]){esc}\b', lambda _q: repl, r2)
        yield f'inline {name}', '\n'.join(lines[:i]) + '\n' + r2


def rewrite_split_local_init(text: str) -> Iterator[Mutation]:
    """Yield variants splitting `T x = init;` into `T x;` plus `x = init;` after declarations."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    decl_pat = re.compile(r'^\s+(?:static |register )?\w+ \*?\w+(?: = .*|\[.*\]|(?:, \*?\w+)+)?;')
    for i in range(body0 + 1, len(lines) - 1):
        m = _SINGLE_DECL_RE.match(lines[i])
        if not m or (m.group(3) not in INT_TYPES and not m.group(4)) or m.group(3) in ('return', 'goto'):
            continue
        ind, reg, ty, star, name, init = m.group(1), m.group(2), m.group(3), m.group(4), m.group(5), m.group(7)
        if not init:
            continue
        j = i + 1
        while j < len(lines) and decl_pat.match(lines[j]) and not lines[j].strip().startswith(('return', 'goto')):
            if len(lines[j]) - len(lines[j].lstrip()) != len(ind):
                break
            j += 1
        between = '\n'.join(lines[i + 1:j])
        if re.search(rf'(?<![\w>.]){re.escape(name)}\b', between):
            continue
        if any(_is_var_modified(v, between) for v in _extract_identifiers(init)):
            continue
        new_lines = (
            lines[:i]
            + [f'{ind}{reg}{ty} {star}{name};']
            + lines[i + 1:j]
            + [f'{ind}{name} = {init};']
            + lines[j:]
        )
        yield f'split {name}', '\n'.join(new_lines)


def rewrite_swap_statements(text: str) -> Iterator[Mutation]:
    """Yield variants swapping adjacent independent statements or shifting them by 2, 3, or 5 lines."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    locals_set = _function_locals(text)
    addr_taken = _address_taken_vars(text)
    for i in range(body0 + 1, len(lines) - 1):
        a, b = lines[i], lines[i + 1]
        indent_a = len(a) - len(a.lstrip())
        if indent_a != len(b) - len(b.lstrip()):
            continue
        if _preceded_by_braceless_header(lines, i):
            continue
        if not _is_swappable_line(a) or not _is_swappable_line(b):
            continue
        if can_swap_statements(a, b, locals_set, addr_taken):
            yield 'swap', '\n'.join(lines[:i] + [b, a] + lines[i + 2:])
        for dist in (2, 3, 5):
            seg = lines[i + 1:i + 1 + dist]
            if len(seg) != dist:
                continue
            if not all(
                len(x) - len(x.lstrip()) == indent_a and _is_swappable_line(x)
                for x in seg
            ):
                continue
            if all(can_swap_statements(a, x, locals_set, addr_taken) for x in seg):
                yield 'move', '\n'.join(lines[:i] + seg + [a] + lines[i + 1 + dist:])
                if all(can_swap_statements(seg[-1], x, locals_set, addr_taken) for x in [a] + seg[:-1]):
                    yield 'moveup', '\n'.join(lines[:i] + [seg[-1], a] + seg[:-1] + lines[i + 1 + dist:])


def rewrite_chained_assign(text: str) -> Iterator[Mutation]:
    """Yield variants reordering or splitting `a = b = expr;` assignments."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        m = _CHAIN_ASSIGN_RE.match(lines[i])
        if not m:
            continue
        ind, lhs1, lhs2, rhs = m.group(1), m.group(2), m.group(3), m.group(4)
        if '++' in lhs1 or '--' in lhs1 or '++' in lhs2 or '--' in lhs2:
            continue
        vars1 = _extract_identifiers(lhs1)
        vars2 = _extract_identifiers(lhs2)
        if not (vars1 & vars2):
            yield 'chain swap', '\n'.join(lines[:i] + [f'{ind}{lhs2} = {lhs1} = {rhs};'] + lines[i + 1:])
        if not _has_call(rhs) and '++' not in rhs and '--' not in rhs:
            rhs_vars = _extract_identifiers(rhs)
            if not (vars1 & (rhs_vars | vars2)):
                yield 'unchain', '\n'.join(
                    lines[:i] + [f'{ind}{lhs1} = {rhs};', f'{ind}{lhs2} = {rhs};'] + lines[i + 1:]
                )


def rewrite_commutative(text: str) -> Iterator[Mutation]:
    """Yield variants swapping operands of commutative binary operators (`+`, `*`, `|`, `&`, `^`)."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        line = lines[i]
        if _is_declaration(_strip_comments(line)):
            continue
        for q in _COMM_RE.finditer(line):
            parts = [g for g in q.groups() if g]
            if len(parts) != 3:
                continue
            left, op, right = parts
            if left == right or left.endswith('-') or left.count('(') != left.count(')'):
                continue
            if _has_call(left) or _has_call(right) or '++' in left or '--' in left or '++' in right or '--' in right:
                continue
            new_line = line[:q.start()] + f'{right} {op} {left}' + line[q.end():]
            yield 'comm', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])


def rewrite_associativity(text: str) -> Iterator[Mutation]:
    """Yield variants reassociating `a + b +/- c` and dropping safe `+ (expr)` parentheses."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        line = lines[i]
        for q in re.finditer(r'([\w.\[\]>-]+) \+ ([\w.\[\]>-]+) ([+-]) (\w+)(?=[;),])', line):
            repl = f'{q.group(1)} + ({q.group(2)} {q.group(3)} {q.group(4)})'
            new_line = line[:q.start()] + repl + line[q.end():]
            yield 'assoc', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])
        for q in re.finditer(r' \+ \(([^()]+)\)(?=[;),])', line):
            inner = q.group(1)
            # Only drop parens when no lower-precedence operator is inside.
            if re.search(r'[?:&|^=<>!,]|<<|>>', inner):
                continue
            new_line = line[:q.start()] + ' + ' + inner + line[q.end():]
            yield 'unassoc', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])


def rewrite_remove_cast(text: str) -> Iterator[Mutation]:
    """Yield variants removing explicit integer casts `(s16)`, `(u8)`, `(u16)`, `(s8)`, `(s32)`."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        line = lines[i]
        for q in re.finditer(r'\((s16|u8|u16|s8|s32)\)(?=[\w(])', line):
            new_line = line[:q.start()] + line[q.end():]
            yield 'uncast', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])


def rewrite_expand_compound(text: str) -> Iterator[Mutation]:
    """Yield variants expanding `x op= y;` into `x = x op (y);`."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        m = _COMPOUND_ASSIGN_RE.match(lines[i])
        if not m:
            continue
        ind, lhs, op, rhs = m.group(1), m.group(2), m.group(3), m.group(4)
        if '++' in lhs or '--' in lhs or _has_call(lhs):
            continue
        new_line = f'{ind}{lhs} = {lhs} {op} ({rhs});'
        yield 'expand', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])


def rewrite_tail_duplicate(text: str) -> Iterator[Mutation]:
    """Yield variants duplicating a statement after `} else { ... }` into both arms."""
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines) - 1):
        m = re.match(r'^(\s+)\}$', lines[i])
        if not m:
            continue
        ind = m.group(1)
        nxt = lines[i + 1]
        if not nxt.endswith(';') or len(nxt) - len(nxt.lstrip()) != len(ind):
            continue
        if _is_declaration(_strip_comments(nxt)) or nxt.strip().startswith('break'):
            continue
        else_idx = next(
            (k for k in range(i - 1, body0, -1) if lines[k].startswith(ind + '} else {')),
            None,
        )
        if else_idx is None:
            continue
        if any(
            lines[k].startswith(ind) and lines[k][len(ind):len(ind) + 1] not in (' ', '')
            for k in range(else_idx + 1, i)
        ):
            continue
        if lines[else_idx - 1].strip().startswith(('return', 'break', 'goto', 'continue')):
            continue
        if lines[i - 1].strip().startswith(('return', 'break', 'goto', 'continue')):
            continue
        dup = '    ' + nxt
        new_lines = lines[:else_idx] + [dup] + lines[else_idx:i] + [dup, lines[i]] + lines[i + 2:]
        yield 'taildup', '\n'.join(new_lines)


def rewrite_flip_comparison(text: str) -> Iterator[Mutation]:
    """Yield variants flipping `if (a op b)` to `if (b rev_op a)` when side-effect-free."""
    flip_map = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
    lines = text.split('\n')
    body0 = _body_start_line(lines)
    if body0 is None:
        return
    for i in range(body0 + 1, len(lines)):
        line = lines[i]
        m = _IF_CMP_RE.match(line)
        if not m or re.search(r'&&|\|\|', line):
            continue
        ind, left, op, right, brace = m.group(1), m.group(2), m.group(3), m.group(4), m.group(5) or ''
        if left == right or left.count('(') != left.count(')') or right.count('(') != right.count(')'):
            continue
        if _has_call(left) or _has_call(right) or '++' in left or '--' in left or '++' in right or '--' in right:
            continue
        new_line = f'{ind}if ({right} {flip_map[op]} {left}){brace}'
        yield 'flip', '\n'.join(lines[:i] + [new_line] + lines[i + 1:])


REWRITERS: tuple[Callable[[str], Iterator[Mutation]], ...] = (
    rewrite_local_types,
    rewrite_split_multi_decl,
    rewrite_inline_local,
    rewrite_split_local_init,
    rewrite_swap_statements,
    rewrite_chained_assign,
    rewrite_commutative,
    rewrite_associativity,
    rewrite_remove_cast,
    rewrite_expand_compound,
    rewrite_tail_duplicate,
    rewrite_flip_comparison,
)


def generate_mutations(text: str) -> list[Mutation]:
    """Run all rewrite generators on `text` and return changed `(label, new_text)` pairs."""
    out: list[Mutation] = []
    for rewriter in REWRITERS:
        for label, variant in rewriter(text):
            if variant != text:
                out.append((label, variant))
    return out


# ---------------------------------------------------------------------------------------------- compiler & search


def _load_maspsx(root: Path):
    """Import MaspsxProcessor and ASPSX 2.86 config from tools/maspsx on demand."""
    maspsx_dir = root / 'tools/maspsx'
    if str(maspsx_dir) not in sys.path:
        sys.path.insert(0, str(maspsx_dir))
    from maspsx import MaspsxProcessor

    spec = importlib.util.spec_from_file_location('maspsx_main', maspsx_dir / 'maspsx.py')
    if spec is None or spec.loader is None:
        raise RuntimeError(f'unable to load {maspsx_dir / "maspsx.py"}')
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return MaspsxProcessor, mod.config_for_aspsx_version('2.86')


class ProgramContext:
    """Toolchain, retail bytes, and temp workspace for one decomp program."""

    def __init__(self, program: str, source: Path | None = None) -> None:
        tools_dir = Path(__file__).resolve().parent
        if str(tools_dir) not in sys.path:
            sys.path.insert(0, str(tools_dir))
        import bag2_decomp
        import function_ranges
        from psyq_sections import split_text_sections

        if program not in bag2_decomp.PROGRAMS:
            choices = ', '.join(sorted(bag2_decomp.PROGRAMS))
            raise SystemExit(f'unknown program {program!r} (expected one of: {choices})')

        self.program = program
        self.spec = bag2_decomp.PROGRAMS[program]
        self.root: Path = bag2_decomp.ROOT
        self.work_dir: Path = bag2_decomp.work(program)
        self.search_dir: Path = self.work_dir / 'match_search'
        self.search_dir.mkdir(parents=True, exist_ok=True)
        self.src_dir: Path = self.root / 'src' / program
        self.source_path: Path = self._resolve_source(source)

        baserom_path = self.work_dir / 'baserom.bin'
        nonmatchings = self.work_dir / 'asm/nonmatchings'
        match_ld_path = self.work_dir / 'match.ld'
        if not (baserom_path.is_file() and nonmatchings.is_dir()):
            raise SystemExit(f'{program}: missing split in {self.work_dir}; run `bag2_decomp.py split {program}`')
        if not match_ld_path.is_file():
            raise SystemExit(f'{program}: missing {match_ld_path}; run `bag2_decomp.py report {program}` first')

        self.retail_ranges: dict[str, tuple[int, int]] = function_ranges.split_functions(nonmatchings)
        self.retail_words: dict[str, list[int]] = self._load_retail_words(baserom_path, bag2_decomp.padded)
        self.retail_norm: dict[str, list[int]] = {
            name: [norm_word(w) for w in ws] for name, ws in self.retail_words.items()
        }
        self.defines: list[str] = [f[2:] for f in self.spec.get('cflags', ()) if f.startswith('-D')]
        self.match_ld: str = match_ld_path.read_text(encoding='utf-8')
        self.match_obj: str = self._find_match_obj()

        self.tools = bag2_decomp.toolchain()
        self.cc1 = str(bag2_decomp.psyq_cc1())
        self._split_text_sections = split_text_sections
        self._maspsx_cls, self._maspsx_cfg = _load_maspsx(self.root)
        self._local = threading.local()
        self._worker_counter = itertools.count()

    def _resolve_source(self, source: Path | None) -> Path:
        if source is not None:
            for cand in (source, self.root / source, self.src_dir / source):
                if cand.is_file():
                    return cand.resolve()
            raise SystemExit(f'{self.program}: source file not found: {source}')
        default_name = f"{self.spec['entries'][0]['name']}.c"
        default_path = self.src_dir / default_name
        if default_path.is_file():
            return default_path
        data_source = self.spec.get('data_source')
        candidates = [
            p for p in sorted(self.src_dir.glob('*.c'))
            if not (data_source and p.resolve() == (self.root / data_source).resolve())
        ]
        if len(candidates) == 1:
            return candidates[0]
        raise SystemExit(f'{self.program}: could not infer C source in {self.src_dir}; pass --source FILE.c')

    def _load_retail_words(self, baserom_path: Path, padded_fn: Callable[[dict], int]) -> dict[str, list[int]]:
        rom = baserom_path.read_bytes()
        entries = self.spec['entries']
        words: dict[str, list[int]] = {}
        for name, (addr, size) in self.retail_ranges.items():
            base = 0
            offset = None
            for entry in entries:
                if entry['vram'] <= addr < entry['vram'] + entry['size']:
                    offset = base + addr - entry['vram']
                    break
                base += padded_fn(entry)
            if offset is None:
                continue
            words[name] = [int.from_bytes(rom[offset + i:offset + i + 4], 'little') for i in range(0, size, 4)]
        return words

    def _find_match_obj(self) -> str:
        name_pat = rf'(BAG2_build/decomp/\S+?/{re.escape(self.source_path.name)}\.o)'
        match = re.search(name_pat, self.match_ld)
        if match:
            return match.group(1)
        all_objs = sorted(set(re.findall(r'(BAG2_build/decomp/\S+?\.c\.o)', self.match_ld)))
        if len(all_objs) == 1:
            return all_objs[0]
        raise SystemExit(f'{self.program}: {self.source_path.name}.o not found in match.ld')

    def extra_ld(self, keep_names: Collection[str]) -> str:
        """Return linker symbol definitions for every retail split function not in `keep_names`."""
        lines = [
            f'{name} = 0x{addr:08X};\n'
            for name, (addr, _size) in self.retail_ranges.items()
            if name not in keep_names
        ]
        return '\n' + ''.join(lines)

    def preprocess(self, source_text: str, scratch_dir: Path) -> str:
        """Run the MIPS preprocessor on `source_text` inside `scratch_dir`."""
        (scratch_dir / 'v.c').write_text(source_text, encoding='utf-8', newline='\n')
        cmd = [
            str(self.tools['gcc']), '-E', '-P', '-undef', '-D__GNUC__=2', '-Dmips', '-D__mips__', '-DPSX',
            *[f'-D{d}' for d in self.defines],
            '-I', 'include', '-I', str(self.work_dir), '-I', str(self.src_dir),
            str(scratch_dir / 'v.c'), '-o', str(scratch_dir / 'v.i'),
        ]
        subprocess.run(cmd, cwd=self.root, check=True, capture_output=True)
        return (scratch_dir / 'v.i').read_text(encoding='utf-8')

    def strip_other_split_bodies(self, preprocessed: str, keep_name: str) -> str:
        """Replace bodies of other split functions with `;` so CC1PSX compiles only `keep_name`."""
        spans = preprocessed_spans(preprocessed)
        out: list[str] = []
        pos = 0
        for name, (_s, open_brace, end) in sorted(spans.items(), key=lambda kv: kv[1]):
            drop = name != keep_name and name in self.retail_ranges
            out.append(preprocessed[pos:open_brace])
            out.append(';' if drop else preprocessed[open_brace:end])
            pos = end
        out.append(preprocessed[pos:])
        return ''.join(out)

    def compile_preprocessed(
        self,
        text: str,
        scratch_dir: Path,
        extra_ld: str,
    ) -> tuple[dict[str, tuple[int, ...]] | None, str]:
        """Compile preprocessed C through CC1PSX + maspsx + as + ld and return `.match.*` words."""
        (scratch_dir / 'u.i').write_text(text, encoding='utf-8', newline='\n')
        res = subprocess.run(
            [self.cc1, '-quiet', '-O2', '-G0', 'u.i', '-o', 'u.s'],
            cwd=scratch_dir, capture_output=True, text=True,
        )
        if res.returncode:
            return None, res.stderr or res.stdout
        vc = self._maspsx_cfg
        proc = self._maspsx_cls(
            (scratch_dir / 'u.s').read_text(encoding='utf-8').splitlines(True),
            sdata_limit=0,
            expand_div=True,
            expand_li=vc.expand_li,
            li_small_uses_addiu=vc.li_small_uses_addiu,
            nop_at_expansion=vc.nop_at_expansion,
            nop_mflo_mfhi=vc.nop_mflo_mfhi,
            nop_lw_lw=vc.nop_lw_lw,
            sltu_at=vc.sltu_at,
            addiu_at=vc.addiu_at,
            div_uses_tge=vc.div_uses_tge,
            gp_allow_offset=vc.gp_allow_offset,
            gp_allow_la=vc.gp_allow_la,
            gp_allow=vc.gp_allow,
            use_comm_section=False,
            use_comm_for_lcomm=False,
            max_comm_alignment=16,
            lcomm_alignment=vc.lcomm_alignment,
            comm_uses_sdata_limit=vc.comm_uses_sdata_limit,
        )
        asm = self._split_text_sections('\n'.join(proc.process_lines()) + '\n')
        (scratch_dir / 'u.ms.s').write_text(asm, encoding='utf-8')
        res = subprocess.run(
            [
                str(self.tools['as']), '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections',
                '-O1', '-G0', '-I', 'include', '-I', str(self.work_dir), '-I', str(self.src_dir),
                str(scratch_dir / 'u.ms.s'), '-o', str(scratch_dir / 'u.o'),
            ],
            cwd=self.root, capture_output=True, text=True,
        )
        if res.returncode:
            return None, 'as: ' + res.stderr
        ld_path = scratch_dir / 'm.ld'
        if not ld_path.exists():
            rel_obj = Path(os.path.relpath(scratch_dir / 'u.o', self.root)).as_posix()
            ld_path.write_text(self.match_ld.replace(self.match_obj, rel_obj) + extra_ld, encoding='utf-8')
        res = subprocess.run(
            [
                str(self.tools['ld']), '-EL', '-nostdlib', '--no-check-sections',
                '-T', str(ld_path), '-o', str(scratch_dir / 'm.elf'),
            ],
            cwd=self.root, capture_output=True, text=True,
        )
        if res.returncode:
            return None, 'ld: ' + res.stderr
        return elf_words((scratch_dir / 'm.elf').read_bytes()), ''

    def _worker_dir(self) -> Path:
        if not hasattr(self._local, 'dir'):
            worker_dir = self.search_dir / 'work' / f'w{next(self._worker_counter)}'
            worker_dir.mkdir(parents=True, exist_ok=True)
            self._local.dir = worker_dir
        return self._local.dir

    def score_variant(self, fn_name: str, fn_text: str, full_source: str, span: tuple[int, int]) -> float:
        """Compile and score one variant of `fn_name`, retrying on transient OSError file locks."""
        for _ in range(3):
            try:
                return self._score_once(fn_name, fn_text, full_source, span)
            except OSError:
                time.sleep(0.3)
        return INF_PENALTY

    def _score_once(self, fn_name: str, fn_text: str, full_source: str, span: tuple[int, int]) -> float:
        scratch_dir = self._worker_dir()
        (scratch_dir / 'm.ld').unlink(missing_ok=True)
        try:
            pre = self.preprocess(full_source[:span[0]] + fn_text + full_source[span[1]:], scratch_dir)
        except subprocess.CalledProcessError:
            return INF_PENALTY
        trimmed = self.strip_other_split_bodies(pre, fn_name)
        words, _err = self.compile_preprocessed(trimmed, scratch_dir, self.extra_ld([fn_name]))
        if words is None or fn_name not in words:
            return INF_PENALTY
        return penalty(self.retail_words[fn_name], words[fn_name], self.retail_norm[fn_name])

    def baseline_words(self, full_source: str) -> dict[str, tuple[int, ...]]:
        """Compile the unmodified source once and return `.match.*` words for every function."""
        base_dir = self.search_dir / 'work' / 'base'
        base_dir.mkdir(parents=True, exist_ok=True)
        (base_dir / 'm.ld').unlink(missing_ok=True)
        pre = self.preprocess(full_source, base_dir)
        words, err = self.compile_preprocessed(pre, base_dir, '')
        if words is None:
            raise SystemExit(f'{self.program}: baseline compile failed:\n{err[:700]}')
        return words


def apply_improvements(
    source_path: Path,
    originals: dict[str, str],
    improved: dict[str, str],
) -> tuple[list[str], list[str]]:
    """Write improved functions back to `source_path` only when their original text is unchanged."""
    current = source_path.read_text(encoding='utf-8')
    applied: list[str] = []
    skipped: list[str] = []
    for name, new_text in improved.items():
        try:
            start, end = func_span(current, name)
        except (KeyError, ValueError):
            skipped.append(name)
            continue
        if current[start:end] != originals[name]:
            skipped.append(name)
            continue
        current = current[:start] + new_text + current[end:]
        applied.append(name)
    if applied:
        source_path.write_text(current, encoding='utf-8', newline='\n')
    return applied, skipped


def format_results_table(rows: Sequence[tuple[str, float, float]]) -> str:
    """Format `(name, start_penalty, best_penalty)` rows as an aligned summary table."""
    lines = [f'{"Function":34} {"Start":>8}    {"Best":>8}']
    for name, start_pen, best_pen in rows:
        lines.append(f'{name:34} {start_pen:8.1f} -> {best_pen:8.1f}')
    return '\n'.join(lines)


def run_search(
    ctx: ProgramContext,
    names: Sequence[str],
    minutes: float,
    workers: int,
    apply_changes: bool = False,
    seed: int = 7,
) -> list[tuple[str, float, float]]:
    """Run the parallel hill climb for `names` and return `(name, start, best)` rows."""
    full_source = ctx.source_path.read_text(encoding='utf-8')
    base = ctx.baseline_words(full_source)

    if names:
        target_names = list(names)
    else:
        defined = set(source_functions(full_source))
        target_names = [
            n for n in ctx.retail_words
            if n in defined and n in base
            and penalty(ctx.retail_words[n], base[n], ctx.retail_norm[n]) > 0
        ]

    state: dict[str, dict] = {}
    originals: dict[str, str] = {}
    for name in target_names:
        if name not in ctx.retail_words:
            raise SystemExit(f'{ctx.program}: {name!r} is not in the retail split')
        start_off, end_off = func_span(full_source, name)
        orig_text = full_source[start_off:end_off]
        start_pen = penalty(ctx.retail_words[name], base[name], ctx.retail_norm[name])
        originals[name] = orig_text
        state[name] = {
            'span': (start_off, end_off),
            'pool': [(start_pen, orig_text)],
            'seen': {orig_text},
            'start': start_pen,
        }

    deadline = time.time() + 60.0 * minutes
    rng = random.Random(seed)
    log_path = ctx.search_dir / 'log.txt'

    with log_path.open('a', encoding='utf-8') as log, cf.ThreadPoolExecutor(max_workers=workers) as pool_ex:
        while time.time() < deadline:
            live = [n for n in target_names if state[n]['pool'][0][0] > 0]
            if not live:
                break
            for name in live:
                if time.time() >= deadline:
                    break
                st = state[name]
                best_pen, best_text = st['pool'][0]
                todo = [(k, x) for k, x in generate_mutations(best_text) if x not in st['seen']]
                if not todo:
                    todo = _sample_multistep(st['pool'][:25], st['seen'], rng)
                rng.shuffle(todo)
                todo = todo[:300]
                st['seen'].update(x for _, x in todo)
                scored = list(pool_ex.map(
                    lambda kx: (ctx.score_variant(name, kx[1], full_source, st['span']), kx[0], kx[1]),
                    todo,
                ))
                good = sorted((p, hunk(best_text, x)) for p, _k, x in scored if p < best_pen)[:14]
                if len(good) > 1:
                    combos = {merge_hunks(best_text, [h for _, h in good])} | {
                        merge_hunks(best_text, [h for _, h in good if rng.random() < 0.6])
                        for _ in range(30)
                    }
                    scored += list(pool_ex.map(
                        lambda x: (ctx.score_variant(name, x, full_source, st['span']), f'merge of {len(good)}', x),
                        combos,
                    ))
                merged_pool = {x: p for p, x in st['pool']}
                for p, _k, x in scored:
                    if p < INF_PENALTY:
                        merged_pool[x] = min(p, merged_pool.get(x, INF_PENALTY))
                st['pool'] = sorted(((p, x) for x, p in merged_pool.items()), key=lambda v: (v[0], len(v[1])))[:60]
                new_best, new_text = st['pool'][0]
                if new_best < best_pen:
                    label = next((k for p, k, x in scored if x == new_text), '?')
                    (ctx.search_dir / f'{name}.c').write_text(new_text, encoding='utf-8', newline='\n')
                    log.write(f'{time.strftime("%H:%M")} {name} {st["start"]} : {best_pen} -> {new_best}  {label}\n')
                    log.flush()

    rows = [(n, state[n]['start'], state[n]['pool'][0][0]) for n in target_names]
    print(format_results_table(rows))

    if apply_changes:
        improved = {
            n: state[n]['pool'][0][1]
            for n in target_names
            if state[n]['pool'][0][0] < state[n]['start']
        }
        if improved:
            applied, skipped = apply_improvements(ctx.source_path, originals, improved)
            print(f'applied {len(applied)} function(s) to {ctx.source_path.name}')
            if skipped:
                print(f'skipped (modified since start): {", ".join(skipped)}')
    return rows


def _sample_multistep(
    top_pool: Sequence[tuple[float, str]],
    seen: set[str],
    rng: random.Random,
    count: int = 150,
) -> list[Mutation]:
    """Generate random 1-3 step rewrite chains from `top_pool` when 1-step moves are exhausted."""
    out: list[Mutation] = []
    for _ in range(count):
        _p, cur = rng.choice(top_pool)
        labels: list[str] = []
        for _step in range(rng.choice((1, 2, 2, 3))):
            moves = generate_mutations(cur)
            if not moves:
                break
            label, cur = rng.choice(moves)
            labels.append(label)
        if cur not in seen:
            out.append(('+'.join(labels), cur))
    return out


def build_parser() -> argparse.ArgumentParser:
    """Build the command-line argument parser."""
    parser = argparse.ArgumentParser(
        description='Hill-climb C spellings to match PsyQ CC1PSX 2.95.2 retail code.',
    )
    parser.add_argument('program', help='Program key in bag2_decomp.PROGRAMS (e.g. game_flow_retail)')
    parser.add_argument('names', nargs='*', help='Function names to search (default: all non-exact in source)')
    parser.add_argument('--minutes', type=float, default=10.0, help='Search time budget in minutes (default: 10)')
    parser.add_argument('--workers', type=int, default=8, help='Parallel compiler threads (default: 8)')
    parser.add_argument('--source', type=Path, default=None, help='C source file to search (default: derived)')
    parser.add_argument('--apply', action='store_true', help='Write improved functions back into the C source')
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    """CLI entry point."""
    args = build_parser().parse_args(argv)
    ctx = ProgramContext(args.program, source=args.source)
    run_search(ctx, args.names, minutes=args.minutes, workers=args.workers, apply_changes=args.apply)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
