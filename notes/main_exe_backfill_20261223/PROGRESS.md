# Main program backfill: progress

## Step 1: proof tool (done)

- `tools/main_exe_diff.py` + `tools/main_exe_units/`: retail reference only. `tools/gte_model.py` copied from BAG2CE
  (unicorn has no GTE).
- It can fail: changing `u + w - 1` to `u + w - 2` in `sprite_mirrored.c` gave
  `Sprite_DrawMirrored FAIL state 0: 2 bytes differ, first at 8017800C (87/86), 8017801C (87/86)`, exit code 1.
  Restored: pass, exit code 0.
