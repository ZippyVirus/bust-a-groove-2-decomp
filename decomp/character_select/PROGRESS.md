# Byte-exact match of Character Select (PROGRESS)

Goal: each function in `src/character_select_retail`, compiled with the retail compiler (PsyQ CC1PSX GCC 2.95.2,
`-O2 -G0`, assembled through maspsx), gives the retail bytes. Score: `python tools/overlay_score.py character_select`;
per function in `byte_match.csv`. The general method is in `decomp/game_flow/PROGRESS.md`, "How it works".

## Patterns that turned near misses into exact matches

- **Globals are `extern` symbols, never casts of constant addresses.** `*(T *)0x80096CBC` is a number to the compiler: it
  builds the whole address with `lui` + `ori` before the access. For a symbol it emits `lui %hi` and folds `%lo` into the
  load or store, and it can share the high half between fields. Changing the header alone made three functions exact.
- **The address constant shows the variable's boundaries.** Retail loads `80096F3C` with its own `lui`/`addiu` beside
  `g_SelectCursor` (`80096EFC`). For one array of three cursors the compiler would derive one from the other
  (`addiu a2,s0,-64`), so the stage cursor is a separate variable, `g_StageCursor`.
- **Index the table at each use** (`SelectUiSprites[2].u`), without a record pointer. With a pointer to element 2 the
  base becomes `table + 96` and the offsets shrink; retail keeps the table's own address and large offsets.
- **Reloading after a call tells a field from a local.** `c->index` is loaded twice around `LoadImage` in
  `Portrait_Upload` (the source reads the field twice); `StagePreview_Upload` loads `stage_id` once (a local).
- **Parameter widths come from the prologue and the callers.** `lw` from the stack for a value stored as a byte means an
  `int` parameter; `lh` means `s16`; no `sll`/`sra` pair at the call means the parameter is `int`.
- **`char` is unsigned to this compiler, text buffers here are signed** (`lb`): declare them `s8 *`.
- **A constant loaded into its own variable changes operand order.** `mode = 0xE1000600; mode |= (semi - 1) * 0x20;`
  gives `or a1,v0,a1`; the same value in one expression gives `or v0,v0,a1`.
- **A walking packet pointer** (`p = g_PrimNext; t = p; p += 4; g_PrimNext = p`) gives the extra `move` that
  `Tile_Draw` and `LineG2_Draw` have; `PolyFT4_DrawRect` has none and takes the pointer directly.
- **Named partial sums stop reassociation.** The compiler regroups `dx + side * 184 + 0x74` to its liking;
  `x0 = side * 184 + 0x74` followed by `dx + x0` keeps retail's grouping (`PlayerTag_Draw`).
- **`x - (1 - s)` is not `x - 1 + s`** here: only the first computes `x - 1` early, in the branch delay slot.
- **`(bits & 2) >> 1` became `andi` + `sltu`,** and `(bits & 2) != 0` became `srl` + `andi`: the compiler swaps the two.
- **Early `return 0` first** (`if (bad) return 0; work; return 1;`) puts the short exit in the middle of the function.
