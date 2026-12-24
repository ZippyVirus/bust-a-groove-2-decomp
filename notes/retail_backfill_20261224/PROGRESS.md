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

## Step 3: options and title menus (done as far as BAG2CE has retail C)

- 11 options routines in `src/title_retail/options.c` (popup, cursor, panel flash, input, sound page):
  `python tools/overlay_diff.py title` passes 11/11 (2,000 states each). CC1PSX: 0 exact, 11 `NONMATCHING`.
- Not moved: `Title_MenuUpdate` (`8009996C`): BAG2CE's `title_menu.c` mixes the CE mode box into the retail body
  with no `BAG2CE` guard; `ce_pages.c` is CE; `Options_Init`, `Options_Update` and the other pages exist only as
  CE rewrites or raw decompiler output.

## Step 4: endings (done as far as BAG2CE has compilable retail C)

- `Ending_Init`, `Ending_RunOutro`, `Ending_ExitToTitle`: `python tools/overlay_diff.py endings` passes 3/3
  (3,000 states each). CC1PSX: 0 exact, 3 `NONMATCHING`.
- Not moved: `Ending_Update`, `Ending_DirectorCommand`, `EndingBank_Load`, the outro steps, subtitle and picture
  passes (summaries or fragments in BAG2CE, `NOT recompilable source`); `ending_identity.c` is CE.
