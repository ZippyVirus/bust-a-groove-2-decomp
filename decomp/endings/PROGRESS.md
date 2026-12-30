# Byte-exact match of the endings (PROGRESS)

Result: 7 of 7 functions in `src/endings_retail` give the retail bytes. `Ending_ExitToTitle` matched first
and confirms the compiler for this overlay: PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`, as in the other components.
The method and more patterns: `decomp/title/PROGRESS.md`, `decomp/character_select/PROGRESS.md`.

## Patterns

- **`extern` symbols instead of `RAM(type, address)` casts** made `Ending_ExitToTitle` exact at once and took `Ending_Init`
  from 5 matching words to 24 differing rows. For a number the compiler builds the whole address first; for a symbol it puts the
  low half into the load or store itself.
- **Read a value before the statement that precedes its use.** `s32 step = *state; g_EndingOutroCounter++; *state =
  g_OutroStep[step]();` lets the counter's store move into the delay slot of the call. Without the local, the compiler must
  assume that the counter's store could change `*state`, because both are `s32` in memory, and reloads after it.
- **A test written in both branches.** `Ending_Init` computes `winner + (costume == 1 ? 0x20 : 0)` inside each arm of the
  side test. The compiler merges the equal ends of the arms but leaves the `1` loaded once in each, as retail has it.
- **Count up, let the compiler count down.** `for (i = 0; i < 16; i++)` became retail's loop from 15 to 0. The same loop
  written downwards loads its two constants in the other order.
- **A pointer that is advanced last.** `Ending_PlanCreditShots` stores through `cue`, but `cue++` is the last statement of
  the loop, after `last = &g_CreditShots[shot]`. With `cue++` right after the stores, 8 words stayed in another order.
- **Statement order among independent stores** still shows: clearing `801C9E91` before setting `801C9E92` was the last
  difference (4 rows to 0), found by trying all 120 orders of five stores.
