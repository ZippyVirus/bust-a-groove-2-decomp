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
