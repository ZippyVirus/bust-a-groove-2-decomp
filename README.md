# Bust a Groove 2 (SLUS-01159) Decompilation

This repository contains retail decompilations of Bust a Groove 2 for PlayStation (USA, SLUS-01159). Game Flow covers matches, scoring, HUD, pause, continue, game over, and the hand-off to the ending, with all 109 routines written in C. Its behavior was checked by a differential harness and a cold-booted disc that plays to the credits; the build does not yet match the retail bytes.

The retail [Dance View setup routines](decomp/dance_view/coverage.md) and [pad-judgement routines](decomp/main_executable/coverage.md) have standalone behavioral checks under GCC 12.3.

You need your own copy of the game; this repository contains no game data.

## Progress

<!-- progress:start -->
| Component | Functions | Code bytes | In C | Differential (captured) | Differential (synthetic) | Byte-exact |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Game Flow | 109 | 58,404 | 100.0% | 77.4% | 9.8% | 0.0% |
| Dance View | 2 reconstructed | 10,212 | 13.1% | 0.0% | 13.1% | 0.0% |
| Whole game | - | 390,152 | 15.3% (upper bound: character and stage overlays not counted yet) | 11.6% | 1.8% | 0.0% |
<!-- progress:end -->

## Building

1. Create a Python virtual environment (`.venv_decomp`) and install the dependencies:
   ```sh
   python -m venv .venv_decomp
   .venv_decomp/Scripts/pip install -r tools/requirements-decomp.txt
   ```
2. Install a `mipsel-none-elf` GCC toolchain (PSn00bSDK 0.24) and add its `bin` directory to `PATH` or set `BAG2_MIPS_BIN` to that directory.
3. Extract `SLUS_011.59` and `BUST2.BIN` from your retail disc into `extracted/USA/` under `BAG2_PROJECT` (or directly under the repository root).
4. Split, build, test, and package the overlay (disc creation requires `mkpsxiso`):
   ```sh
   python tools/bag2_decomp.py split game_flow_retail
   python tools/bag2_decomp.py build game_flow_retail
   python tools/game_flow_diff.py
   python tools/game_flow_retail_disc.py
   ```
   `build` checks its output against `decomp/game_flow/link/build.sha256`. Add `--compiler psyq` or
   `--compiler gcc` to override a program's compiler (see "Compiler" below).

### Compiler

Retail BAG2 was built with **PsyQ CC1PSX GCC 2.95.2 (19991024), `-O2 -G0`**. Of the four PsyQ compilers
tested (GCC 2.7.2.SN.1, 2.8.1, egcs 2.91.66, 2.95.2), only 2.95.2 rebuilt retail Character Select routines
byte for byte. `--compiler psyq` builds C with it: the mipsel preprocessor, then `CC1PSX.EXE`, then
[maspsx](https://github.com/mkst/maspsx) (MIT, vendored in `tools/maspsx`, which emulates the ASPSX 2.86 assembler
for GNU `as`), then the usual GNU link. Put `CC1PSX.EXE` from PsyQ 4.6 at `psyq/bin/` under `BAG2_PROJECT`
(or set `BAG2_PSYQ_CC1`); the SDK is not redistributed here. Each program picks its compiler with
`compiler=` in `PROGRAMS` (default `gcc`).

`game_flow_retail` links with GCC 12 (PSn00bSDK) by default. That reproduces the overlay's behaviour, not its
retail bytes. The same C also compiles with CC1PSX, and one command scores it function by function:

```
python tools/bag2_decomp.py split game_flow_retail
python tools/bag2_decomp.py report game_flow_retail
```

`report` compiles with CC1PSX, links every function at its own retail address, and compares each one with the split
bytes, relocations included. A function of the wrong length would otherwise move the ones after it, and every call to
them would count as a difference. Current result: **21 of 102 functions are byte-exact**. The scores land in
`BAG2_build/decomp/game_flow_retail/match_report.json`.

`build --compiler psyq` does not link yet: `VsMatch_Update` and `Practice_Update` come out 8 bytes longer than the room
before the next routine that must stay at its retail address.

`game_flow_diff.py` replays CPU and RAM states recorded from the running retail game; those recordings are game data and are not included, so point `GAME_FLOW_CAPTURES` at your own set. The disc lands in `build/disc/`.

### Recording captures

`tools/game_flow_capture.py` cold-boots the retail USA disc (read only) in a DuckStation that you own, stops at the
entry of every Game Flow routine while the game runs, and saves the CPU registers, the 2 MB of RAM and the scratchpad
(3 per routine by default). It never writes game memory and uses no save states.

Start a windowed DuckStation with its built-in MCP server on a free port, then:

```
python tools/game_flow_capture.py --port PORT --pid PID --emu-dir DUCKSTATION_DIR --minutes 60
```

The script must be the emulator's only MCP client, so play by writing commands to `queue.txt` in the output folder,
one per line (`tap Cross`, `tap Down 2 1`, `shot a.png`, `state`, `missing`); replies appear in `answers.txt`. Play the
attract demo, 1P, versus and practice, including pause, retry and quit, until `missing` stops shrinking.

Captures go to `BAG2_build/decomp/game_flow_retail/captures/<routine>/` (or `--out`, or `GAME_FLOW_CAPTURES`). They
are game data: never commit them. To test a build against a set recorded elsewhere (PowerShell):

```
python tools/bag2_decomp.py build game_flow_retail
$env:GAME_FLOW_CAPTURES = 'PATH\TO\captures'
python -B tools/game_flow_diff.py
```

A routine with no capture is still run, but only from generated states, so its `pass` is weaker evidence. Calls out of
the routine under test are stubbed and compared by target and arguments, so hardware, sound and drawing are not
checked.

## Layout

| Folder | Contents |
| --- | --- |
| `decomp/` | Retail ledgers, symbol tables, annotations, and splat/link metadata |
| `include/` | Shared C headers for types, globals, and external routines |
| `src/` | Decompiled C source files |
| `tools/` | Split, build, progress, differential testing, and disc scripts |

## Contributing

Contributions toward matching assembly, expanding differential test coverage, or decompiling additional overlays are welcome. Keep changes verified with `bag2_decomp.py build` and `game_flow_diff.py`, and regenerate the progress table with `python tools/progress.py --write README.md` when the ledger changes.
