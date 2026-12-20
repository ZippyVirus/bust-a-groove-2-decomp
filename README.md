# Bust a Groove 2 (SLUS-01159) Decompilation

This repository is a functional decompilation of the retail Game Flow overlay from Bust a Groove 2 for PlayStation (USA, SLUS-01159). Game Flow covers matches, scoring, HUD, pause, continue, game over, and the hand-off to the ending, with all 109 routines written in C. It behaves like the original, checked by a differential harness and a cold-booted disc that plays to the credits, but does not produce identical bytes yet.

You need your own copy of the game; this repository contains no game data.

## Progress

<!-- progress:start -->
| Component | Functions | Code bytes | In C | Differential (captured) | Differential (synthetic) | Byte-exact |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Game Flow | 109 | 58,404 | 100.0% | 77.4% | 9.8% | 0.0% |
| Whole game | - | 379,940 | 15.4% (upper bound: character and stage overlays not counted yet) | 11.9% | 1.5% | 0.0% |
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
   `build` checks its output against `decomp/game_flow/link/build.sha256`. `game_flow_diff.py` replays CPU and RAM states recorded from the running retail game; those recordings are game data and are not included, so point `GAME_FLOW_CAPTURES` at your own set. The disc lands in `build/disc/`.

## Layout

| Folder | Contents |
| --- | --- |
| `decomp/` | Retail ledgers, symbol tables, annotations, and splat/link metadata |
| `include/` | Shared C headers for types, globals, and external routines |
| `src/` | Decompiled C source files |
| `tools/` | Split, build, progress, differential testing, and disc scripts |

## Contributing

Contributions toward matching assembly, expanding differential test coverage, or decompiling additional overlays are welcome. Keep changes verified with `bag2_decomp.py build` and `game_flow_diff.py`, and regenerate the progress table with `python tools/progress.py --write README.md` when the ledger changes.
