"""Split PsyQ CC1PSX/maspsx assembly into one ELF section per function.

CC1PSX (GCC 2.95.2) has no -ffunction-sections flag and emits every routine into .text.
Splitting each routine into .text.<NAME> lets the linker script place functions individually.
"""


def split_text_sections(asm: str) -> str:
    """Place each .ent/.end function in its own .text.<NAME> section while keeping other lines verbatim."""
    if not asm:
        return ''
    trailing_nl = asm.endswith('\n')
    lines = (asm[:-1] if trailing_nl else asm).split('\n')
    out = []
    current = None
    start_line = 0
    for lineno, line in enumerate(lines, 1):
        tokens = line.split('#', 1)[0].split()
        first = tokens[0] if tokens else ''
        if first == '.ent':
            if len(tokens) < 2:
                raise ValueError(f'missing function name after .ent at line {lineno}')
            name = tokens[1]
            if current is not None:
                raise ValueError(f'nested .ent {name} inside {current} at line {lineno}')
            current = name
            start_line = lineno
            out.append(f'.section .text.{name},"ax",@progbits')
            out.append('.align\t2')
            out.append(line)
        elif first == '.end':
            name = tokens[1] if len(tokens) > 1 else ''
            if current is None:
                raise ValueError(f'.end {name} without matching .ent at line {lineno}')
            if name != current:
                raise ValueError(f'.end {name} does not match {current} at line {lineno}')
            out.append(line)
            out.append('.text')
            current = None
        elif current is not None and (tokens == ['.text'] or tokens == ['.section', '.text']):
            out.append(f'.section .text.{current},"ax",@progbits')
        else:
            out.append(line)
    if current is not None:
        raise ValueError(f'unterminated function {current} (started at line {start_line}, EOF at line {len(lines)})')
    result = '\n'.join(out)
    return result + '\n' if trailing_nl else result
