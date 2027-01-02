# Bust a Groove 2 (SLUS-01159) Decompilation

This repository contains retail decompilations of Bust a Groove 2 for PlayStation (USA, SLUS-01159). Game Flow covers matches, scoring, HUD, pause, continue, game over, and the hand-off to the ending, with all 109 routines written in C. Its behavior was checked by a differential harness and a cold-booted disc that plays to the credits; the build does not yet match the retail bytes.

The retail [Dance View setup routines](decomp/dance_view/coverage.md) and [pad-judgement routines](decomp/main_executable/coverage.md) have standalone behavioral checks under GCC 12.3. The [high score screen and name entry](decomp/title/coverage.md) are in C too, and so are the title screen, the options, the logos and the movie player: all 70 routines are byte-exact, which is the whole component apart from the movie decompression library.

You need your own copy of the game; this repository contains no game data.

## Progress

<!-- progress:start -->
| Component | Functions | Code bytes | In C | Differential (captured) | Differential (synthetic) | Byte-exact (original compiler) | PsyQ library, identified (not C) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Game Flow | 109 | 58,404 | 100.0% | 77.4% | 9.8% | 91 of 102 functions, 63.3% of bytes | - |
| Dance View | 4 reconstructed | 10,212 | 16.2% | 0.0% | 16.2% | not scored | - |
| Title and Options | 70 reconstructed | 49,952 | 94.4% | 0.0% | 94.4% | 70 of 70 functions, 94.4% of bytes | - |
| Main program | 358 reconstructed | 251,532 | 63.7% | 0.0% | 63.7% | 294 of 358 functions, 53.0% of bytes | 461 functions, 36.3% of bytes |
| Character Select | 58 reconstructed | 26,960 | 100.0% | 0.0% | 100.0% | 57 of 58 functions, 96.4% of bytes | - |
| Endings | 8 reconstructed | 24,148 | 42.9% | 0.0% | 42.9% | 7 of 8 functions, 14.0% of bytes | - |
| Character overlays | 416 reconstructed | 274,400 | 65.6% | 0.0% | 65.6% | 416 of 416 functions, 65.6% of bytes | - |
| Stage overlays | 509 reconstructed | 443,012 | 51.0% | 0.0% | 51.0% | 479 of 509 functions, 47.0% of bytes | - |
| Whole game | - | 1,138,620 | 62.4% | 4.0% | 57.8% | 55.8% | 8.0% |
<!-- progress:end -->

The retail [Character Select routines](decomp/character_select/coverage.md) are all in C and pass the
same kind of test (`python tools/overlay_diff.py character_select`).

The [character overlays](decomp/character_overlays/coverage.md), the [stages of Bi-O, Capoeira,
Comet, Kelly, Shorty and Tsutomu](decomp/stage_overlays/coverage.md), the
[options menu](decomp/title/coverage.md) and parts of the [endings](decomp/endings/coverage.md) are in C too, each with a
differential proof named in its coverage note.

**Main program** is the resident `SLUS_011.59`. Its code bytes are the whole text range `80011700..8004ED8C`, PsyQ
library code included. "In C" counts the retail functions written in C in `src/main_executable_retail/` whose
behaviour was checked against the retail bytes on generated states (`tools/main_exe_diff.py`; pad judgement and the
mesh packet builder have their own tests). It does not mean those bytes are rebuilt; the column "Byte-exact" says that.
The last column is code identified as PsyQ 4.7 library by comparing it with the SDK's object files
([how](decomp/main_executable/coverage.md#the-psyq-library)). It is not C and is not part of any other column.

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

`game_flow_retail` is built with CC1PSX. 91 of its 102 functions give the retail bytes; the other 11 carry a
`NONMATCHING` comment in the source with their best result and the reason. The whole build, exact or not, behaves like
retail in every recorded state (`game_flow_diff.py`). `--compiler gcc` no longer links this program: GCC 12 makes
`HudPopup_JitterGlyph` 4 bytes longer than its slot.

One command scores it function by function:

```
python tools/bag2_decomp.py split game_flow_retail
python tools/bag2_decomp.py report game_flow_retail
```

`report` compiles with CC1PSX, links every function at its own retail address, and compares each one with the split
bytes, relocations included. A function of the wrong length would otherwise move the ones after it, and every call to
them would count as a difference. The current count is in the Byte-exact column of the progress table. The scores land in
`BAG2_build/decomp/game_flow_retail/match_report.json`.

`python tools/match_search.py game_flow_retail <function> --minutes 1` tries small C rewrites of one function against
the retail bytes. Use it for the last few words; it does not find a different source shape. Run `game_flow_diff.py`
after adopting anything it writes.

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

### Main program

```
python tools/main_exe_diff.py                      # every unit, 300 states
python tools/main_exe_diff.py --units Font_DrawText --states 2000
python tools/main_exe_score.py                     # byte comparison with CC1PSX GCC 2.95.2
```

It needs the retail `SLUS_011.59` and `BUST2.BIN` and the MIPS toolchain, and exits with code 1 on any difference.

## Layout

| Folder | Contents |
| --- | --- |
| `decomp/` | Retail ledgers, symbol tables, annotations, and splat/link metadata |
| `include/` | Shared C headers for types, globals, and external routines |
| `src/` | Decompiled C source files |
| `tools/` | Split, build, progress, differential testing, and disc scripts |

## Contributing

Contributions toward matching assembly, expanding differential test coverage, or decompiling additional overlays are welcome. Keep changes verified with `bag2_decomp.py build` and `game_flow_diff.py`, and regenerate the progress table with `python tools/progress.py --write README.md` when the ledger changes.
