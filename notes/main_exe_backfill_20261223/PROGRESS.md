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
