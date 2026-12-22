# Byte-exact match of Game Flow (PROGRESS)

STATUS: DONE (2026-12-22). 91 of 102 functions give the retail bytes with PsyQ CC1PSX GCC 2.95.2; 11 are marked
`NONMATCHING` in the source and belong to the byte-exact backfill.

Goal: `src/game_flow_retail` compiled with the retail compiler (PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`, assembled through
maspsx) gives the retail bytes, function by function. Score: `python tools/bag2_decomp.py report game_flow_retail`;
per function in `byte_match.csv`. A GCC 12 build of the same C can only show equal behaviour, never equal bytes.

## Patterns that turned near misses into exact matches
- **addPrim is PsyQ's bitfield macro.** `GF_ADD_PRIM` must assign a 24-bit bitfield (`P_TAG.addr`) in one comma
  expression, as LIBGPU.H does. Hand-written masks give the same result in another instruction order.
- **Packets are built with one walking pointer.** `p = g_PrimNext; mode = p; p += 8; g_PrimNext = p + size`. Two
  pointers computed from the first give other registers.
- **Repeated HUD sequences are macros, not inline functions.** With a macro a literal table index folds into the load
  (`lhu 0x76(base)`); an inline function computes the record address first.
- **A plain `{ }` block, not `do { } while (0)`.** GCC 2.95 weighs registers inside a loop higher, even a loop that
  runs once, so the wrapper changes register allocation.
- **Loops over records index the array** (`p->glyph[i]`). A pointer stepped in the `for` header is set up earlier.
- **Neighbouring records go through the array base** (`fx = g_ScorePanelFx; fx[1].effect`), not `&array[1]`.
- **Jump tables align relative to the object's own rodata,** as PSYLINK places them (`tools/bag2_decomp.py`).

## How it works

**Problem.** Two compilers turn the same C into different instructions, so a decompilation can behave like retail and
still not be the retail source. If the original compiler (CC1PSX GCC 2.95.2) gives the retail bytes, the C has the same
shape as the original: same types, statement order and data layout.

**Scoring.** `report` compiles each function with CC1PSX, assembles it through maspsx (which copies the original
assembler's quirks), links it at its own retail address and compares the 32-bit words. Linking each function alone
matters: one function of the wrong length would otherwise move all later ones and make every call look different.

**Matching one function.** Read the retail listing and ask which C makes the compiler do that, then compile a few dozen
spellings of it and keep the best. Worked example, `Hud_DrawButtonPopup`: retail stores icon and palette separately in
each of the 8 button cases, then tests a flag. Our C had one shared store after the switch. Writing the stores in each
case took the difference from 6,837 points to 94, and an unsigned switch value plus the order of one sum took it to 0.

**What the shape reveals.** `LampFinaleDelay` was declared `[2][3][3]`. Retail computes `(r * 3 + i) * 3`, which the
compiler only does for `[6][3]` indexed by `r * 3 + i`. `k * 12 + 0x24` added to a base means a pointer to the column
is held in a variable. `Hud_DrawScore` turned out to read the shake timer of the wrong side in the old C.

**Behaviour.** `game_flow_diff.py` loads RAM and registers recorded from the running retail game, runs the retail
routine and ours on them, and compares registers, memory and calls. It covers the recorded states only (27 per function
in most cases, 18 for `LampMeter_UpdateMatchFinale`), so it is evidence, not proof, for the 11 inexact functions.

## Checkpoint 2026-12-21 23:25: the CC1PSX build links and runs

- `build game_flow_retail --compiler psyq` links. Three things were needed: LampMeter_Update rewritten (it overran
  its slot by 12 bytes), the overlay ID word in its own section (`.overlay_id`: retail's jump tables start 4 bytes into
  the overlay, so the ID was in an earlier object), and the overlay's variables declared in address order in
  game_flow_data.c (CC1PSX places them in the order it first sees them).
- Behaviour of that build against the captures (`game_flow_diff.py`): 101 pass, 1 FAIL
  (HudPopup_DrawSpinningGlyph: one word at 801FFDE8, probably left-over stack), 7 without a symbol.
- The GCC 12 build no longer links (GameFlow_Update is 16 bytes over its slot), so `compiler='psyq'` is next.
- `compiler='psyq'` is set. The report counts 80 of 102 exact (the scorer now links .rodata at vram + 4).
- Open: the one failing word above, then record-build, NONMATCHING marks, README, merge.
- A text search (climb) that does not reach an exact match may change types and so behaviour: adopt only exact
  results, or run game_flow_diff.py first.
## Checkpoint 2026-12-22 03:10: 85 of 102 exact, every behaviour check passes

- Compiler: PsyQ CC1PSX GCC 2.95.2 `-O2 -G0` through maspsx. 85 of 102 functions give the retail bytes.
- Behaviour of the whole CC1PSX build against the captures: 102 pass, 0 fail, 7 `MatchFrame_*` pieces have no symbol.
  The failing word 801FFDE8 went away when HudPopup_DrawSpinningGlyph became exact.
- Nothing came out of the 3-hour text search (climb.py): none of its 12 functions reached 0. Reading the shape of the
  source from the retail listing and testing a few dozen variants did better on every function tried.
- Close: Hud_DrawCommandRow 267 of 271 words, LoopSfx_UpdateFade 156 of 158, Chart_Load 111 of 112,
  GameFlow_Init 48 of 50, Hud_DrawCommandFrame 144 of 152, Hud_DrawJitterWord 118 of 126.
- Then: record-build, NONMATCHING marks, README, review, merge.

### More patterns
- **Repeat the body in every `case` or `if` arm.** The compiler merges equal tails itself, and the merge point shows
  in the listing. One shared copy written by hand gives other registers.
- **Chained assignments** (`p->u0 = p->u2 = x`) set the store order.
- **Read `tpage` into a local right after `SetSprt`.**
- **Halving:** `sll 15 / sra 16` is an unsigned value halved and stored as `s16`.
- **`sltiu` in a switch** means the switch value is unsigned.

## Checkpoint 2026-12-22 03:45: 90 of 102 exact, every behaviour check passes

- New exact matches: `PolyFT4_DrawRotScaledCentered`, `Hud_DrawCommandFrame`, `Hud_ScoreColorForScore`,
  `Hud_DrawScore`, `Hud_UpdateScorePanelColors`.
- `game_flow_diff.py` on the CC1PSX 2.95.2 build: 102 pass, 0 fail, 7 `MatchFrame_*` entries have no symbol.
  That run is the behaviour evidence for the 12 functions that are not byte-exact yet.
- `Hud_DrawScore` read the shake timer of side 0 for both sides in the old C; retail uses the side being drawn.
- Bounded attempts finished without an exact match: `PolyFT4_DrawScaledCenteredY85` and `Command_SelectNext`
  (right size, 1,719 points left).

## Result 2026-12-22

- 91 of 102 exact. New: `Hud_DrawButtonPopup`. `game_flow_diff.py` on this build: 102 pass, 0 fail, 7 `MatchFrame_*`
  entries have no symbol.
- `LampMeter_UpdateMatchFinale` 376 of 572 words (was 31), `LampMeter_Update` 256 of 735, `Command_SelectNext` right size.
- `Match_UpdateFrame` (3,407 words) got no byte-matching attempt. Split its parts first; the 7 `MatchFrame_*` ranges are
  in it.
- The GCC 12 build no longer links (`HudPopup_JitterGlyph` is 4 bytes over its slot). Nothing uses it now.
- `tools/match_search.py` runs with the real compiler. In one minute it improved neither `GameFlow_Init` nor
  `Hud_DrawJitterWord`.

### More patterns
- **Index the global in every access** (`g_ButtonPopup[side].timer`), without a record pointer. The compiler shares the
  address itself, and in the retail registers.
- **A byte loaded twice** in one block was used once at 16 bits and once at 32: `(s16)(dir << 4)` and `dir * n`.
- **`x + n * 22 + 0x80` against `x + (n * 22 + 0x80)`** decides whether the constant becomes `-0x80`.
