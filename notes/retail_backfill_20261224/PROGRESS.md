# Retail backfill: progress

## Step 1: title build (done, abf21a5)

- `tools/bag2_decomp.py` lost its CE-only `select` program (ce_c units, relink and disc install);
  `tools/ce_c_functions.py` and `tools/bag2_decomp_status.py` are deleted. `tests/test_build_sources.py` catches the
  missing-header failure and a tool that uses a removed function.
- `build title_retail` now runs, then reports 1 raw address (a jump table in the split's rodata keeps a case label's
  number). Unchanged by this task; `report title_retail` scores 14 of 19 as before.

## Step 2: Character Select (done, 0e207e5)

- 58 of 58 retail functions in `src/character_select_retail/`; `python tools/overlay_diff.py character_select`
  passes 58/58 (2,000 generated states each). Mutation check: `Heading_Draw` y offset 16 to 17 failed, exit 1.
- CC1PSX: 5 byte-exact, 53 `NONMATCHING`, 0 not scored.
