from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import bag2_decomp


def _fake_toolchain(tmp_path):
    return {
        'gcc': tmp_path / 'bin/mipsel-none-elf-gcc.exe',
        'as': tmp_path / 'bin/mipsel-none-elf-as.exe',
        'ld': tmp_path / 'bin/mipsel-none-elf-ld.exe',
        'objcopy': tmp_path / 'bin/mipsel-none-elf-objcopy.exe',
        'objdump': tmp_path / 'bin/mipsel-none-elf-objdump.exe',
        'nm': tmp_path / 'bin/mipsel-none-elf-nm.exe',
    }


def test_default_compiler_is_psyq():
    assert bag2_decomp.COMPILER == 'psyq'


def test_compile_psyq_pipeline(monkeypatch, tmp_path):
    tools = _fake_toolchain(tmp_path)
    fake_cc1 = tmp_path / 'CC1PSX.EXE'
    fake_cc1.write_bytes(b'')
    source = tmp_path / 'src/unit.c'
    obj = tmp_path / 'build/unit.o'
    inc_a = tmp_path / 'include'
    inc_b = tmp_path / 'extra'
    maspsx_out = '.set noat\n.text\n\tjr $ra\n\tnop\n'

    monkeypatch.setenv('BAG2_PSYQ_CC1', str(fake_cc1))
    monkeypatch.setattr(bag2_decomp, 'toolchain', lambda: tools)

    calls = []

    def fake_run(cmd, **kwargs):
        calls.append((list(cmd), kwargs))
        stdout = maspsx_out if len(calls) == 3 else ''
        return subprocess.CompletedProcess(cmd, 0, stdout=stdout, stderr='')

    monkeypatch.setattr(bag2_decomp.subprocess, 'run', fake_run)

    bag2_decomp.compile_psyq(source, obj, [inc_a, inc_b], ['FOO=1'])

    assert len(calls) == 4
    unit_i = obj.with_suffix('.i')
    unit_s = obj.with_suffix('.s')
    unit_ms_s = obj.with_suffix('.ms.s')

    assert calls[0][0] == [
        str(tools['gcc']), '-E', '-P', '-undef', '-D__GNUC__=2', '-Dmips', '-D__mips__', '-DPSX',
        '-DFOO=1', '-I', str(inc_a), '-I', str(inc_b), str(source), '-o', str(unit_i),
    ]
    assert calls[1][0] == [
        str(fake_cc1), '-quiet', '-O2', '-G0', str(unit_i), '-o', str(unit_s),
    ]
    assert calls[2][0] == [
        sys.executable, str(bag2_decomp.ROOT / 'tools/maspsx/maspsx.py'),
        '--aspsx-version=2.86', '--expand-div', str(unit_s),
    ]
    assert calls[3][0] == [
        str(tools['as']), '-EL', '-march=r3000', '-mtune=r3000', '-no-pad-sections', '-O1', '-G0',
        '-I', str(inc_a), '-I', str(inc_b), str(unit_ms_s), '-o', str(obj),
    ]
    assert unit_ms_s.read_text(encoding='utf-8') == maspsx_out


def test_compile_psyq_cc1_failure_raises_system_exit(monkeypatch, tmp_path):
    tools = _fake_toolchain(tmp_path)
    fake_cc1 = tmp_path / 'CC1PSX.EXE'
    fake_cc1.write_bytes(b'')
    source = tmp_path / 'src/bad.c'
    obj = tmp_path / 'build/bad.o'

    monkeypatch.setenv('BAG2_PSYQ_CC1', str(fake_cc1))
    monkeypatch.setattr(bag2_decomp, 'toolchain', lambda: tools)

    calls = []

    def fake_run(cmd, **kwargs):
        calls.append(list(cmd))
        if len(calls) == 2:
            return subprocess.CompletedProcess(cmd, 1, stdout='', stderr='bad.c:42: parse error before }')
        return subprocess.CompletedProcess(cmd, 0, stdout='', stderr='')

    monkeypatch.setattr(bag2_decomp.subprocess, 'run', fake_run)

    with pytest.raises(SystemExit) as exc_info:
        bag2_decomp.compile_psyq(source, obj, [tmp_path / 'include'], [])

    assert 'bad.c:42: parse error before }' in str(exc_info.value)
    assert len(calls) == 2


def test_psyq_cc1_missing_message(monkeypatch):
    monkeypatch.delenv('BAG2_PSYQ_CC1', raising=False)

    def missing(_rel):
        raise FileNotFoundError('missing')

    monkeypatch.setattr(bag2_decomp, 'project_file', missing)

    with pytest.raises(SystemExit) as exc_info:
        bag2_decomp.psyq_cc1()

    msg = str(exc_info.value)
    assert 'psyq/bin/CC1PSX.EXE' in msg
    assert 'PsyQ 4.6' in msg
