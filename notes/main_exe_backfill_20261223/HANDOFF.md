# Bring the main program's proven retail C into this repository

effort:high
Model: claude-sonnet-5-6. Worker session: no Concepts section. Decide yourself; never end a turn on a question.

Start command (run by the orchestrator):
`powershell -File ~/.config/opencode/gpan-launch.ps1 -Dir C:\bust-a-groove-2-decomp\.worktrees\main-exe-backfill-20261223 -Brief notes/main_exe_backfill_20261223/HANDOFF.md -Model claude-sonnet-5-6 -Effort high`

## Goal

This repository has two C files for the main program (`SLUS_011.59`). BAG2CE has readable C for 197 of its functions
in 61 files. On 2026-12-23 every one of them passed BAG2CE's retail proof (`tools/prove_exe.py --modes retail
--states 300`: 398 of 398 units, 196 of them below 0x80070000 and the rest in overlays). Copy the retail part here,
with a proof that runs in this repository, and count it in the progress table.

## Where things are

- This worktree: branch `gpan/main-exe-backfill-20261223`, from `main` 3725437. You are its only writer.
- Source, READ ONLY: `C:\Bust a Groove 2 CE\.worktrees\exe-retail-backfill-20261223` (BAG2CE at b41bdffd).
  - C: `decomp/main_executable/readable/`; names and evidence: `decomp/main_executable/annotations.json`
  - proof: `tools/prove_exe.py` (635 lines) and `tools/proof_units/*.py` (one `UNITS` list per routine family)
- `inventory.csv` beside this file: source, address, function, and `has_ce_part`. That column is a text search for
  `BAG2CE`, `CE_`, `#if`, so `yes` can also mean only a comment; look before you decide.
- Two rows are not main program sources: `game_flow_finish.c` and `hud_draw_name_label.c`. Leave them out if Game Flow
  or another component here already has the function.
- Environment: `BAG2_PROJECT=C:\Bust a Groove 2 CE` (retail files, CC1PSX). `tools/bag2_decomp.py` finds the toolchain.
- Pattern to follow: commit 2e95ae3 (`mesh_packets.c`) and `decomp/title/` (ledger, byte_match.csv, coverage).

## Rules

- Retail USA only: no BAG2CE branch, hook, CE constant, BAG1 port code or game data. For a file with
  `#if BAG2CE`, keep only what `-DBAG2CE=0` compiles and remove the conditionals.
- Merge into files that exist here (`pad_input.c`, `mesh_packets.c`, `annotations.json`, `include/`); never keep two
  copies of a function.
- Behaviour proof and byte match are separate claims. Never report one as the other.
- Do not rewrite functions to match bytes in this task. Only score them.
- Nothing here is game code for the mod, so BAG2CE's "decompile first" rule is met: this task IS the retail baseline.
  Read MIPS only in Ghidra over MCP, and only if a proof fails. Ghidra instance: none needed. No emulator, no Blender.

## Steps (commit after each, with PROGRESS.md updated)

1. **Proof tool.** `tools/main_exe_diff.py`: the retail half of `prove_exe.py` (drop the ce, final and built modes and
   everything only they use) plus `tools/main_exe_units/` with the units of the functions moved so far. Same comparison:
   all RAM outside stack, blob and stub slots, v0, saved registers, ordered stub calls with arguments. Keep the reason
   why the stack sits below the overlay windows (comment in `prove_exe.py`). Exit code 1 on any failure.
   Show that it can fail: change one constant in one function, see it fail, undo it. Record that in PROGRESS.md.
2. **Batch 1:** the 19 files with `has_ce_part` = no (62 functions). C to `src/main_executable_retail/`, headers they
   need to `include/`, annotations merged. All units pass with 300 states.
3. **Ledger and progress table.** `decomp/main_executable/retail_ledger.csv` and `coverage.md`; a "Main program" row in
   `tools/progress.py` with its test, so `python tools/progress.py --write README.md` counts these functions. Take
   function sizes from the retail bytes or existing size data, not from the C. Say in the README what the row means.
4. **Scores.** Compile each moved file with CC1PSX 2.95.2 -O2 -G0 and write `decomp/main_executable/byte_match.csv`.
   Exact ones count as exact. The others get a `NONMATCHING` comment with the score. If a file is not C89 or needs GTE
   inline assembly that CC1PSX does not take, record "not scored" and why.
5. **Batch 2:** the files with a CE part, largest groups first (`mesh_prims.c` 30, `sound_core.c` 8, `actor_core.c` 8,
   `archive_core.c` 7, `mesh_draw.c` 7, `hit_effects.c` 7), one commit per family, each with steps 3 and 4.
   Stop cleanly between families when the usage window gets tight.

The 199 proven overlay setup routines (`decomp/character_overlays/`) are a later task. Do not start them.

## Checks before every commit

```
python tools/main_exe_diff.py
python -m unittest discover -s tools -p "test_*.py"
python -m unittest discover -s tests -p "test_*.py"
python tools/progress.py --write README.md
```

`game_flow_diff.py`, `ranking_diff.py` and `dance_view_diff.py` only if you change a shared header or tool; then
`GAME_FLOW_CAPTURES=C:\bust-a-groove-2-decomp\BAG2_build\decomp\game_flow_retail\captures`.

## Helpers

Use the `gemini-chat` MCP server for each coding piece that can be checked offline (`work`, `root` = this worktree,
`apply: true`, at most 6) and for a review of a diff or an outside fact (`ask`, at most 10). Good pieces: the
`progress.py` row with its test, and the ledger writer. Then read the diff and rerun the check yourself. Anything that
needs the MIPS toolchain or the retail program runs here.

## Finish

Commits: subject of at most 72 characters naming the component, single author, no co-author trailers. Push the branch
to `origin` only. Do not merge into `main`; the orchestrator reviews and merges. Delete scratch files you created.
PROGRESS.md in this folder starts with `STATUS: DONE` or `STATUS: BLOCKED: <question>` and says: functions moved,
proof result, exact / scored / not scored counts, what is left, and a short "How it works" for a person learning this.
