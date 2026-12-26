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

### Data layout

- **A struct array instead of index arithmetic.** `g_PadWords[side].pressed` scales the index once and puts the field
  offset in the load; `g_PadWords[side * 4 + 1]` on a flat array does the sum in registers. The same holds for the save
  flags (two tables that are fields of one struct at `8004F650`) and the route table (a 2-D `s8` array).
- **Copying a struct whose fields are bytes gives `lwl`/`lwr`/`swl`/`swr`.** The compiler only knows byte alignment, so
  it uses the unaligned load and store pair. `*(SelectIconUV *)&ic->u = uv[n];` is one such copy; four byte assignments
  are four `lbu`/`sb` pairs. A local array with values computed at run time is built in a temporary and copied the same way.
- **A repeated read of a table is repeated in the source.** `Profile_Draw` computes
  `g_ActiveSide * (0xBD - SelectUiSprites[7].w)` again for each of its 18 texts, because a call may change both globals.
  A local for the sum removes the loads. A helper function retail did not have changes the order: write its body at each use.

### Registers and instruction order

- **The return type of a called function matters even when the result is dropped.** `int Sfx_Play()` reserves `v0` at the
  call, so the next value goes to `v1`; `void` leaves `v0` free. Fixing the types of `Sfx_Play` and `Font_DrawText` made
  `CharacterSelect_Update` exact and removed 53 of 60 differing rows in `Profile_Draw`.
- **Where a loop pointer is set decides where its address is loaded.** In the `for` header it is loaded right before the
  loop, at its declaration in the prologue. A second loop over the same table had its own pointer.
- **The order inside the `for` header is the order of the instructions.** `for (ic = icons, n = 0; n < 18; ic++, n++)` was
  the only one of the orders tried that made `IconGrid_Initialize` exact; `uv[n]` left the compiler to make its own
  walking pointer for the second table.
- **A block-scoped set of variables per sprite.** `IconGrid_DrawCursor` and `StagePanel_DrawPreview` draw several sprites;
  with `s`, `mode` and `tpage` declared once per function each variable lives across all of them and gets another register.
- **A local set exactly once is scheduled late, a changed parameter early** (`x = dx + origin.x` against `dx += origin.x`,
  `Heading_Draw`).
- **`wave++; wave &= 31;` and `wave = (wave + 1) & 31;`** compute the same value but rank the variable differently when
  registers are handed out.
- **The order of a comparison is kept:** `old == st->stage_id` gives `beq s2,a0`, the reverse gives `beq a0,s2`.

### Expressions

- **Stopping the constant folder.** The compiler gathers constants of a signed sum (`a + 0xA2 + b - c`). Retail sometimes
  kept them apart; an unsigned step (`(int)((u32)a + 0xA2) + b - c`), `- -(...)`, or an `(s16)` cast around a part keeps
  the grouping. The cast probably stands for a type in the lost source, so these spellings are a means, not evidence.
- **`-w * 5` is not `w * -5`:** the first negates once (`subu t1,zero,t1`) and reuses the negative value for all three
  colour channels.
- **`home_x = x = value;`** stores one register twice; two statements compute it twice.

### Control flow

- **`switch` against an `if` chain:** `switch` compares against constants in a decision tree and puts the bodies after all
  the tests; an `if` chain puts each body right after its test.
- **Repeated code was repeated in the source.** `StageCursor_Input` contains the "next slot, skip locked stages" loop four
  times. One helper for all four was 165 words, retail is 425; writing it out four times was one word off at the first try.
- **`return 1;` in both arms** keeps `li v0,1` in each arm; one shared `return` merges them.

### Spilled variables: the two scaled sprite functions

When more values live across a call than the nine saved registers can hold, the compiler ranks each variable by its
number of uses divided by the length of its life; the losers go to the stack ("spilled").

- **One temporary for two jobs.** `PolyFT4_DrawScaledCentered` computes a scaled width and then a scaled height in the same
  register (`t1`), although lower ones are free. Two variables would each take the lowest free register; one variable used
  twice has to avoid everything live during both uses. `t = scale * w >> 12; ... t = scale * h >> 12;` took the function
  from 51 differing rows to 9.
- **Stores decide the ranking.** `p->u1 = p->u3 = u + w;` counts one use where two statements count two. Chained stores for
  the texture corners and separate stores for the positions gave the retail choice of what is spilled.
- **Statement order among independent sums.** In `PolyFT4_DrawRotScaled` the four rotated half-sizes do not depend on each
  other, but only one group of orders matches: `ax` finished first, then the texture width and `ay`, then `bx`, the packet
  pointer, `by`. The hill climb of `tools/match_search.py` found it in 689 variants after the variables were right (95
  differing rows to 0).

## Not matched yet

`SelectCursors_Setup` (28 differing rows of 244 words, 8 bytes shorter). Retail loads the high half of `&g_ActiveSide`
into `s7`, copies it to `s8` and uses `s8` in most places; it also builds `&g_SelectScreen` again for `decide_time`. Our C
gets one register for the first and shares the second. About 400 spellings (order at entry, `switch`, side and index in
locals, pointers) did not change this; neither did 46 other names for the three globals (names decided the registers in
`NameEntry_Update`, see `decomp/title/PROGRESS.md`) nor about 200 mixes of inlined helpers and `volatile` or unsigned
reads (27 rows at best). A separate symbol for the `state` word at `80096CBC` does give the second part, but nothing else
supports two variables at one address, so it is not used.
