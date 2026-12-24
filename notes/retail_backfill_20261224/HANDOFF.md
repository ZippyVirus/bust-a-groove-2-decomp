# Bring the remaining proven retail C into this repository

effort:high
Model: claude-sonnet-5-6. Worker session: no Concepts section. Decide yourself; never end a turn on a question.

Start command (run by the orchestrator):
`powershell -File ~/.config/opencode/gpan-launch.ps1 -Dir C:\bust-a-groove-2-decomp\.worktrees\retail-backfill-20261224 -Brief notes/retail_backfill_20261224/HANDOFF.md -Model claude-sonnet-5-6 -Effort high`

## Goal

Game Flow, Dance View, the ranking and name entry screens and the main program are already here. BAG2CE holds more
readable C for the retail USA game: Character Select, the options and title menus, the endings, and the stage and
character overlays. Copy the retail part of each here, with a proof that runs in this repository, and count it in the
progress table. This replaces the cut-off run of 2026-12-21, whose branch is fully merged; nothing is left on it.

## Where things are

- This worktree: branch `gpan/retail-backfill-20261224`, from `main` 92670f9. You are its only writer.
- Source, READ ONLY: `C:\Bust a Groove 2 CE\.worktrees\retail-source-20261224` (BAG2CE at 3f2081b2, detached).
  - C and names: `decomp/<component>/readable/`, `decomp/<component>/annotations.json`, for `character_select`,
    `options`, `endings`, `stage_overlays`, `character_overlays`.
  - Proof: `tools/prove_exe.py` and `tools/proof_units/*.py`. On 2026-12-23, `--modes retail` passed for the main
    program and for 199 overlay setup routines. Byte scores: `tools/psyq_match.py`.
- Pattern to follow: `tools/main_exe_diff.py`, `tools/main_exe_units/`, `decomp/main_executable/` (ledger, coverage,
  byte_match.csv) and `notes/main_exe_backfill_20261223/` (brief and PROGRESS.md with "How it works").
- Earlier inventory: `notes/retail_backfill_20261221/PROGRESS.md`. Its BLOCKED line is out of date: the captures exist
  (below).
- Environment: `BAG2_PROJECT=C:\Bust a Groove 2 CE` (retail files, CC1PSX). `tools/bag2_decomp.py` finds the toolchain.

## Rules

- Retail USA only: no BAG2CE branch, hook, CE constant, BAG1 port code or game data. For a file with `#if BAG2CE`,
  keep only what `-DBAG2CE=0` compiles and remove the conditionals. These folders mix CE and retail code, so decide
  per function, not per file.
- C existing in BAG2CE is not proof. A function moves only when it passes a differential test against the untouched
  retail bytes. List the ones without a proof in PROGRESS.md with the reason; do not move them.
- Merge into files that exist here; never keep two copies of a function.
- Behaviour proof and byte match are separate claims. Never report one as the other. Do not rewrite functions to match
  bytes in this task; only score them (the byte-exact pass is the next queued task).
- Decompile first: this task IS the retail baseline. Read MIPS only in Ghidra over MCP, and only if a proof fails. If
  so, call `list_ghidra_instances` and `get_program_info`, and pass your `instance` on every call; if the server does
  not answer, check its port and reconnect before any fallback. No emulator, no Blender.

## Steps (commit and push after each, with PROGRESS.md updated)

1. **Build fix.** `python tools/bag2_decomp.py build title_retail` stops because `tools/ce_c_functions.py` reads
   `decomp/game_flow/readable/game_flow_globals.h`, which is not in this repository. Fix it for good (retail-only
   declarations, or no dependency on that file) and add a test that would have caught it.
2. **Character Select.** Most used by the byte-exact pass, so it goes first.
3. **Options and title menus**, without the ranking and name entry routines already here.
4. **Endings.**
5. **Character overlays**, starting with the 199 proven setup routines, then **stage overlays**.

For each component: C to `src/<component>_retail/`, headers, annotations merged, ledger, `coverage.md`, a row in
`tools/progress.py` with its test, and CC1PSX 2.95.2 -O2 -G0 scores in `byte_match.csv` (`NONMATCHING` comment with the
score where not exact; "not scored" with the reason where CC1PSX cannot take the file). Show once per new proof tool
that it can fail: change one constant, see it fail, undo it.

Budget: about 6% of the weekly limit. Stop cleanly between components when that is used or a window gets tight, and
write in PROGRESS.md where the next worker starts. A finished component is worth more than two half-moved ones.

## Checks before every commit

```
python tools/main_exe_diff.py
python -m unittest discover -s tools -p "test_*.py"
python -m unittest discover -s tests -p "test_*.py"
python tools/progress.py --write README.md
```

Plus the proof of the component being moved. `game_flow_diff.py`, `ranking_diff.py` and `dance_view_diff.py` only if you
change a shared header or tool; then
`GAME_FLOW_CAPTURES=C:\bust-a-groove-2-decomp\BAG2_build\decomp\game_flow_retail\captures`.

## Helpers

Use the `gemini-chat` MCP server for each coding piece that can be checked offline (`work`, `root` = this worktree,
`apply: true`, at most 6; `thinking` low, medium or high to fit the piece) and for a review of a diff or an outside fact
(`ask`, at most 10; basic questions with `mode: "everyday"`). Good pieces: the `progress.py` rows with tests, the ledger
writer, the build-fix test. Then read the diff and rerun the check yourself. Anything that needs the MIPS toolchain or
the retail program runs here.

## Finish

Commits: subject of at most 72 characters naming the component, single author, no co-author trailers (leave out the
harness's default one). Push the branch to `origin` only. Do not merge into `main`; the orchestrator reviews and merges.
Delete scratch files you created. PROGRESS.md in this folder starts with `STATUS: DONE` or
`STATUS: BLOCKED: <question>` and says: functions moved per component, proof results, exact / scored / not scored
counts, what is left, and a short "How it works" for a person learning this.
