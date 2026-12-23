# Main program backfill: progress

## Step 1: proof tool (done)

- `tools/main_exe_diff.py` + `tools/main_exe_units/`: retail reference only. `tools/gte_model.py` copied from BAG2CE
  (unicorn has no GTE).
- It can fail: changing `u + w - 1` to `u + w - 2` in `sprite_mirrored.c` gave
  `Sprite_DrawMirrored FAIL state 0: 2 bytes differ, first at 8017800C (87/86), 8017801C (87/86)`, exit code 1.
  Restored: pass, exit code 0.

## Step 2: batch 1 (done)

- The 19 sources without a CE part (62 functions) are in `src/main_executable_retail/`, their units in
  `tools/main_exe_units/`, their names merged into `decomp/main_executable/annotations.json`. No header was needed.
- `python tools/main_exe_diff.py`: 62 of 62 units passed, 300 states each.

## Step 3: ledger and progress table (done)

- `decomp/main_executable/retail_ledger.csv` (70 functions, 27,512 bytes: batch 1 plus pad judgement and the mesh
  packet builder), `coverage.md`, "Main program" row in `tools/progress.py` with tests, README text.
- Sizes: function ranges splat 0.50.1 finds in the retail bytes. The BAG2CE function inventory was not used:
  five of its sizes are wrong (8 or 12 bytes for Effect_UpdateBurst11/12/13, MemCard_ClearHwEvents,
  PadIrq_ResetJoyCtrl, where it splits a function in two).
- Changed denominator: the main program counted as 0x4E800 bytes (the whole loaded image, data included) before;
  it now counts its text range 80011700..8004ED8C (251,532 bytes), as the title row does with its code range.
- The `gemini-chat` MCP server is not available in this session, so no helper pieces or outside review were used.

## Step 4: scores (done)

- `tools/main_exe_score.py` writes `decomp/main_executable/byte_match.csv`: 7 of 70 byte-exact, 0 not scored (all
  compile under CC1PSX). The other 63 carry `NONMATCHING` comments. No C was rewritten to match.
- Burst effects 15-19 share a helper here while retail repeats the loop in each routine, so they cannot match as is.
- Fixed on the way: `compile_psyq` now gives maspsx no stdin. maspsx reads stdin when it is not a terminal, so a
  shell with an open pipe made every PsyQ build hang.

## Step 5: batch 2, files with a CE part (in progress)

- `mesh_prims.c` (30 functions), then `sound_core`, `actor_core`, `archive_core`, `memcard_retry`, `frame_core`,
  `draw_helpers` and `xa_control` (35 functions): ledger now 135 functions, proof 127 of 127 units, 17 byte-exact.
- `actor_core.c`'s ModelNode_ComposeTree (80013430) was not copied: `pose_tree.c` already has that routine as
  `Object_BuildMatrices`. The ledger script now rejects two names for one address.
