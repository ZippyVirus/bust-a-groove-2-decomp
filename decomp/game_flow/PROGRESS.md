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
### Where to continue (2026-12-21 23:35)

- Last commit with code: 406c58d. 80/102 exact, 101 behaviour checks pass, 1 fails, 7 MatchFrame_* pieces have no symbol.
- A search over 12 open functions runs until about 02:30 (climb.py in the temp folder ghidra-gfr, results in climb/).
  Adopt only functions that reached 0; anything else can change types and so behaviour.
- LampMeter_Update: the version in y3f.py with picks 4,4 is structurally closer in places (j + 1 kept in a register,
  px and y computed before the call) but 12 bytes too long, so it does not link; the committed one is 36 bytes short.
- Then: the failing word, record-build, NONMATCHING marks, README, review, merge.