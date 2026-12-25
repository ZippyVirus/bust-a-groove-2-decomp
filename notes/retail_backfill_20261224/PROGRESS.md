STATUS: DONE

# Retail backfill: result

Branch `gpan/retail-backfill-20261224`, pushed to `origin`. Reviewed and merged into `main` on 2026-12-25. Source read: BAG2CE `3f2081b2`.

## Functions moved

| Component | Functions | Behaviour proof (retail vs C) | Byte-exact | Scored, not exact | Not scored |
| --- | ---: | --- | ---: | ---: | ---: |
| Character Select | 58 | 58/58, 2,000 states | 5 | 53 | 0 |
| Options (in Title and Options) | 11 | 11/11, 2,000 states | 0 | 11 | 0 |
| Endings | 3 | 3/3, 3,000 states | 0 | 3 | 0 |
| Character overlays | 50 | 199/199 per-copy units, 1,000 states | 7 | 43 | 0 |
| Stage overlays: Shorty | 77 | 77/77, 60 states | 8 | 69 | 0 |
| Stage overlays: Comet billboards | 4 | 4/4, 300 states | 0 | 4 | 0 |
| **Total** | **203** | all pass | **20** | **183** | **0** |

Whole game in C: 25.1% of 1,135,144 bytes (`python tools/progress.py`). All states are generated, not captured play.

Step 1 (title build) is fixed in `abf21a5`: `tools/bag2_decomp.py` lost the CE-only `select` program that needed the
missing Game Flow header, and `tests/test_build_sources.py` catches that kind of failure.

## Commands

```sh
python tools/overlay_diff.py character_select      # also: title, endings
python tools/overlay_copies_diff.py                # character overlays
python tools/shorty_stage_diff.py                  # Shorty's stage
python tools/comet_billboard_diff.py               # Comet's billboards
python tools/overlay_score.py <component>          # CC1PSX scores; then tools/overlay_ledger.py
python -m unittest shorty_stage_diff               # from tools/: the units plus 4 mutants that must fail
```

Each proof tool was shown to fail on one changed constant: `overlay_diff` (heading offset), `overlay_copies_diff`
(an event number), `comet_billboard_diff` (the width divisor), `shorty_stage_diff` (its 4 mutants).

## Not moved (no retail proof, or not retail code)

- **Title menu:** `Title_MenuUpdate` mixes the CE mode box into the retail body with no `BAG2CE` guard.
- **Options:** `ce_pages.c` is CE. `Options_Init`, `Options_Update` and the other pages are only CE rewrites or raw
  decompiler output.
- **Endings:** `Ending_Update`, `Ending_DirectorCommand`, `EndingBank_Load`, the outro steps and the subtitle and
  picture passes are summaries or fragments, not whole functions. `ending_identity.c` is CE.
- **Character overlays:** `heat_jammer_retail.c` and `kittyn_jammer_retail.c` have no proof unit.
- **Stage overlays:** `comet_sky.c` and `comet_floor_grid.c` (BAG2CE only tests their CE speed replacements against
  retail, not this C), `heat_camera_retail.c`, `heat_post_draw.c`, `shorty_camera_retail.c`.

## For the reviewer

- `tools/ce_c_functions.py`, `tools/bag2_decomp_status.py` and the `status` command are deleted (CE only).
- `build title_retail` runs, then exits 1 on one raw address (a jump-table word the split leaves as a number).
  `report title_retail` works (14 of 19). Not fixed here.
- BAG2CE's `tools/test_shorty_stage_decomp.py` has a stale mutant (the math moved into `BILLBOARD_X`). Fixed in the
  copy here; the BAG2CE file is unchanged.
- The `gemini-chat` MCP server was not available in this session, so no step used it.

## Questions for the user

None blocking. One choice to check: the overlay rows count each distinct C function once, not once per disc copy.
The denominators are one copy of each module: 271,136 bytes for character overlays (18 builds at P1, costume 1, plus
the shared ending host) and 443,012 bytes for the 13 stage overlays. Sizes come from BAG2CE's vanilla inventory.

## How it works

- **Differential test:** run the untouched retail machine code and the compiled C in an emulator (Unicorn) from the
  same memory. Compare every byte of RAM, the return value, the saved registers and the calls made, in order. Calls
  to other routines are usually replaced by stubs, so one function is judged at a time.
- **What it proves:** equal behaviour on the states tried. It can miss a path that no state reaches, which is why
  each tool was also given a deliberately wrong constant.
- **Byte match** is a separate claim: compile with the game's own compiler (CC1PSX 2.95.2) and compare instruction
  words. Two programs can behave the same and still differ in bytes.
- **Overlays:** code the game loads over a fixed RAM address when needed. Several overlays share an address, so an
  address alone does not identify a function.
- **Per-copy compilation:** a MIPS `jal` holds an absolute target, so the P1 and P2 copies of a character overlay are
  different bytes. One C file is compiled once per load address (`-DOVL_BASE`).

## Review before the merge (2026-12-25)

- All six proof commands were rerun from this worktree with `BAG2_PROJECT` set to the BAG2CE folder: all exit 0, with the
  default state counts (lower than some counts in the table above).
- What a pass means: the main memory outside masked areas, the saved registers, the masked return value and the
  sequence of stubbed calls agree on the generated states. It is not a proof for every possible input.
- Not compared: register v1, the contents of buffers passed on the stack to stubs, and v0 of routines declared void.
  `main_exe_diff.py` compares scratchpad and GTE state only for units that ask for it.
- `ShortyFloor_Draw` 801E2930 drew nothing in any state (`draws=False`), so its drawing path is not shown to be tested.
  It is dead code in Shorty's overlay. The other routines marked `draws=True` each drew in at least one state.
