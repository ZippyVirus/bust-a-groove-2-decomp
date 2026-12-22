"""Capture real inputs for the retail Game Flow differential tests.

    python tools/game_flow_capture.py --port PORT --pid PID --emu-dir DIR [--out DIR] [--per-function 3] [--minutes 30] [--attach]

Cold-boots the original USA disc (roms/Bust A Groove 2 (USA).cue, read only) and puts an execute breakpoint on
every Game Flow routine entry. Other mode overlays share 8008F6C0, so a hit counts only while Game Flow is
installed (overlay id 4; Title 8, Stage Play 7, Select 6, Dance View 5). On each armed hit, it records CPU
registers (GPR, COP0, GTE), all 2 MB of RAM, and the scratchpad under <out>/<name>/ (<n>.ram.z, <n>.spad,
<n>.json), rearming after --rearm frames until --per-function captures exist.

Menus are driven through <out>/queue.txt (one command per line: tap BUTTON [N] [SLOT], hold BUTTON [SLOT] [FRAMES],
shot NAME.png, state, missing), with replies written to <out>/answers.txt. This script must be the only MCP client
of the emulator. Captures contain game data and must never be committed.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from duckstation_http import NativeMCP          # noqa: E402
from game_flow_diff import entry_kind, retail_symbols   # noqa: E402  genuine-entry check, retail entries
import bag2_decomp as D                         # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument('--port', type=int, required=True)
ap.add_argument('--pid', type=int, required=True)
ap.add_argument('--emu-dir', required=True)
ap.add_argument('--cue', default=None)
ap.add_argument('--out', default=os.environ.get('GAME_FLOW_CAPTURES') or str(ROOT / 'BAG2_build/decomp/game_flow_retail/captures'))
ap.add_argument('--per-function', type=int, default=3)
ap.add_argument('--rearm', type=int, default=600, help='frames before a captured routine is armed again')
ap.add_argument('--minutes', type=float, default=30)
ap.add_argument('--speed', type=float, default=2)
ap.add_argument('--attach', action='store_true')
ap.add_argument('--only', default='', help='comma list of routine names (default: all)')
a = ap.parse_args()


CUE = Path(a.cue) if a.cue else D.project_file('roms/Bust A Groove 2 (USA).cue')   # worktrees: primary checkout
OUT = Path(a.out).resolve(); OUT.mkdir(parents=True, exist_ok=True)   # DuckStation MCP wants absolute paths
def require_own(port, pid, emu_dir):
    if port == 2346:
        raise SystemExit('refusing port 2346')

    def ps(cmd):
        return subprocess.run(['powershell', '-NoProfile', '-Command', cmd],
                              capture_output=True, text=True, check=False).stdout.strip()

    raw = ps(f'(Get-NetTCPConnection -State Listen -LocalPort {int(port)}).OwningProcess')
    owners = {int(x) for x in raw.splitlines() if x.strip().isdigit()}
    if owners != {pid}:
        raise SystemExit(f'port {port}: expected sole owner pid {pid}, got {sorted(owners)}')
    exe = ps(f'(Get-Process -Id {int(pid)}).Path')
    if not exe:
        raise SystemExit(f'pid {pid}: could not read process path')
    exe_p, emu_p = Path(exe).resolve(), Path(emu_dir).resolve()
    if exe_p == emu_p or not exe_p.is_relative_to(emu_p):
        raise SystemExit(f'pid {pid}: exe {exe_p} is outside {emu_p}')
    return dict(port=port, pid=pid, exe=str(exe_p))


print('emulator', require_own(a.port, a.pid, a.emu_dir), 'disc', CUE, flush=True)

# Retail entry addresses from the split itself: the ledger's start column is the BUILT layout once routines relink.
FUNCS = {address: name for name, (address, _size, is_func) in retail_symbols().items()
         if is_func and not 0x8008F6C0 <= address < 0x8008F864}          # 8008F6C0..: strings and jump tables
if a.only:
    keep = set(a.only.split(','))
    FUNCS = {k: v for k, v in FUNCS.items() if v in keep}
GAME_FLOW_ID, MODE_BASE = 4, 0x8008F6C0
URL = f'http://127.0.0.1:{a.port}/mcp'
c = NativeMCP(URL, timeout=120, client_name='game-flow-capture').__enter__()


def call(n, **k):
    global c
    try:
        r = c.call(n, k)
    except RuntimeError as e:
        if 'MCP-Session-Id' not in str(e):
            raise
        c = NativeMCP(URL, timeout=120, client_name='game-flow-capture').__enter__()
        r = c.call(n, k)
    if r.get('isError'):
        raise RuntimeError((n, k, r))
    return json.loads(r['content'][0]['text'])


def u32(addr):
    return int.from_bytes(bytes.fromhex(call('read_memory', address=hex(addr), size=4)['data']), 'little')


hits = {}
saved = {name: n for name in FUNCS.values()
         if (OUT / name).is_dir() and (n := len(list((OUT / name).glob('*.json'))))}
armed = {pc for pc, name in FUNCS.items() if saved.get(name, 0) < a.per_function}
log = dict(cue=str(CUE), started=time.strftime('%Y-%m-%d %H:%M:%S'), captures=[])
T0 = time.monotonic()


def capture(pc, name):
    folder = OUT / name
    folder.mkdir(exist_ok=True)
    n = taken.get(name, len(list(folder.glob('*.json'))))     # continue numbering across runs
    regs = call('read_registers', group='all')
    ram = OUT / '_ram.bin'
    call('read_memory', address='0x80000000', size=0x200000, path=str(ram))
    spad = bytes.fromhex(call('read_memory', address='0x1F800000', size=0x400)['data'])
    (folder / f'{n}.ram.z').write_bytes(zlib.compress(ram.read_bytes(), 6))
    (folder / f'{n}.spad').write_bytes(spad)
    meta = dict(name=name, pc=f'{pc:08X}', hit=hits[name], frame=call('get_status')['internal_frame_number'],
                t=round(time.monotonic() - T0, 1), regs=regs)
    (folder / f'{n}.json').write_text(json.dumps(meta, indent=1), encoding='utf-8')
    saved[name] = saved.get(name, 0) + 1
    taken[name] = n + 1
    log['captures'].append(dict(name=name, n=n, hit=hits[name], frame=meta['frame']))
    print('CAPTURE', name, n, 'hit', hits[name], 'frame', meta['frame'], flush=True)
    if live:
        call('breakpoint', action='remove', type='execute', address=hex(pc))
    if saved[name] >= a.per_function:
        armed.discard(pc)
    else:
        sleeping[pc] = meta['frame'] + a.rearm                # spread samples over the match, no per-frame pauses


STATE33, AFTER_LOAD = 0x8002A798, 0x8002A7B8          # mode change: entry, after ModeOverlay_Load
live = []


taken, sleeping = {}, {}


def wake():
    if not live or not sleeping:
        return
    now = call('get_status')['internal_frame_number']
    for pc in [p for p, f in sleeping.items() if f <= now]:
        del sleeping[pc]
        if pc in armed:
            call('breakpoint', action='add', type='execute', address=hex(pc))


def arm(on):
    for pc in sorted(p for p in armed if p not in sleeping):
        call('breakpoint', action='add' if on else 'remove', type='execute', address=hex(pc))
    live[:] = [1] if on else []


def on_break():
    r = call('read_registers', group='gpr')
    pc = int(r['pc'], 16)
    if pc == AFTER_LOAD:
        if u32(MODE_BASE) == GAME_FLOW_ID and not live:
            arm(True); print('ARMED', len(armed), flush=True)
        return
    if pc == STATE33:
        if live:
            arm(False); print('DISARMED', flush=True)
        return
    if pc not in FUNCS:
        log.setdefault('other', []).append(r['pc'])
        return
    if u32(MODE_BASE) != GAME_FLOW_ID:
        return                                           # another overlay's code at this address
    kind = entry_kind(pc, int(r['ra'], 16), u32)
    if kind == 'fall-through':                           # stop after the previous routine's jr ra: not an entry
        log.setdefault('fall_through', []).append(dict(pc=r['pc'], ra=r['ra']))
        return
    name = FUNCS[pc]
    hits[name] = hits.get(name, 0) + 1
    capture(pc, name)


QUEUE, ANSWERS = OUT / 'queue.txt', OUT / 'answers.txt'
done = len(QUEUE.read_text().splitlines()) if QUEUE.exists() else 0


def pump():
    global done
    if not QUEUE.exists():
        return
    lines = QUEUE.read_text().splitlines()
    for line in lines[done:]:
        done += 1
        f, ans = line.split(), 'ok'
        try:
            if f[0] == 'tap':
                for _ in range(int(f[2]) if len(f) > 2 else 1):
                    slot = int(f[3]) if len(f) > 3 else 0
                    while call('get_status')['state'] == 'paused':   # a press sent while stopped would be lost
                        on_break(); call('continue')
                    call('press_button', button=f[1], slot=slot, duration_frames=3); time.sleep(.12)
                    call('release_button', button=f[1], slot=slot); time.sleep(.35)
            elif f[0] == 'hold':
                call('press_button', button=f[1], slot=int(f[2]) if len(f) > 2 else 0, duration_frames=int(f[3]) if len(f) > 3 else 30)
            elif f[0] == 'shot':
                call('take_screenshot', path=str(OUT / f[1]))
            elif f[0] == 'state':
                ans = json.dumps(dict(state=u32(0x8005E7B4), overlay_id=u32(MODE_BASE), phase=u32(0x8005E7B8),
                                      step=u32(0x8005E7BC), frame=call('get_status')['internal_frame_number'],
                                      captured=len(saved), done=sum(1 for v in saved.values() if v >= a.per_function)))
            elif f[0] == 'cop0':                            # exception state (EPC, Cause, BadVaddr) and pc
                call('pause')
                c0 = call('get_cop0_state'); r = call('read_registers', group='gpr')
                ans = json.dumps(dict(pc=r['pc'], sp=r['sp'], epc=c0.get('EPC'), cause=c0.get('cause', {}).get('Excode_name'),
                                      badv=c0.get('BadVaddr')))
                call('continue')
            elif f[0] == 'peek':                            # peek ADDR N
                ans = call('read_memory', address=f[1], size=int(f[2]))['data']
            elif f[0] == 'poke':                            # poke ADDR HEXBYTES (test setup only; never on captures)
                call('write_memory', address=f[1], data=f[2])
            elif f[0] == 'missing':
                ans = ' '.join(sorted(n for n in FUNCS.values() if saved.get(n, 0) == 0))
        except Exception as e:
            ans = f'error {e}'
        with ANSWERS.open('a') as fh:
            fh.write(f'{done} {ans}\n')


try:
    if not a.attach:
        if call('get_status')['state'] != 'shutdown':
            call('shutdown_system', save_resume_state=False)
        call('boot_game', path=str(CUE), fast_boot=True)
    call('breakpoint', action='clear')
    for pc in (STATE33, AFTER_LOAD):
        call('breakpoint', action='add', type='execute', address=hex(pc))
    if a.attach and u32(MODE_BASE) == GAME_FLOW_ID:
        arm(True)
    if call('get_status')['state'] == 'paused':
        call('continue')
    call('set_speed', speed=a.speed)
    end = time.monotonic() + a.minutes * 60
    while time.monotonic() < end:
        pump()
        wake()
        if call('get_status')['state'] == 'paused':
            on_break()
            call('continue')
            continue
        time.sleep(.15)
finally:
    try:
        call('breakpoint', action='clear')
        if call('get_status')['state'] == 'paused':
            call('continue')
    except Exception:
        pass
    log['saved'] = saved
    log['missing'] = sorted(n for n in FUNCS.values() if saved.get(n, 0) == 0)
    (OUT / 'capture_log.json').write_text(json.dumps(log, indent=1), encoding='utf-8')
    print('saved', len(saved), 'routines; missing', len(log['missing']), flush=True)
