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
- Sizes: the retail function inventory (BAG2CE `notes/vanilla_inventory_20261102/functions.csv`,
  `instruction_bytes`); `PadIrq_VblankPending` is not in it (64 bytes, every address up to its `jr ra` executes).
- Changed denominator: the main program counted as 0x4E800 bytes (the whole loaded image, data included) before;
  it now counts its text range 80011700..8004ED8C (251,532 bytes), as the title row does with its code range.
- The `gemini-chat` MCP server is not available in this session, so no helper pieces or outside review were used.
