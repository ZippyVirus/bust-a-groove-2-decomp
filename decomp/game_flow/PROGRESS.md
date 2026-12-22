# Byte-exact match of Game Flow (PROGRESS)

STATUS: IN PROGRESS. Branch `opencode/game-flow-psyq-20261221`.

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

## Left
- Match or mark `NONMATCHING` the remaining functions.
- Behaviour proof of both builds with `game_flow_diff` and the captures being recorded on
  `opencode/game-flow-capture-20261221`. Until then `link/build.sha256` still names the build verified before this
  branch, and `compiler` stays `gcc`.
- Score one main-executable function under CC1PSX 2.95.2.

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
