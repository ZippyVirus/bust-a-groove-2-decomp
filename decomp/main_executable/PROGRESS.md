# Byte-exact match of the main program (PROGRESS)

Goal: each function in `src/main_executable_retail`, compiled with the retail compiler (PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`,
assembled through maspsx), gives the retail bytes. Score: `python tools/main_exe_score.py` (about 3 s); per function in
`byte_match.csv`. The general method is in `decomp/game_flow/PROGRESS.md`, "How it works"; more patterns are in
`decomp/character_select/PROGRESS.md` and `decomp/title/PROGRESS.md`.

Terms: a *register* is one of the CPU's 32 fast storage cells. `v0` holds a function's result, `a0`-`a3` its first four
arguments, `s0`-`s8` survive a call. The *delay slot* is the instruction after a jump; it runs before the jump takes effect.
`lui` + `addiu` build a 32-bit address in two halves.

## Patterns that turned near misses into exact matches

### What the data looked like

- **One symbol or several?** Retail loads both halves of the address for each variable that is its own symbol, and reaches the
  fields of one array or struct from one base. `MemCard_ClearHwEvents` builds four addresses with four `lui`: four separate
  event variables, not `g_CardEvents[4]`. The same showed that the two vibration counters and the two packed player bytes
  are separate variables.
- **A struct assignment copies in blocks.** `g_Save = *use` for the 132-byte save record became retail's loop of four loads
  and four stores (`MemCard_Load`). Three words loaded, then three stored, is a 12-byte copy (`Clip_Rewind`), and
  `lwl`/`lwr`/`swl`/`swr` is a copy of a struct of 16-bit fields, for which the compiler only knows 2-byte alignment.
- **A 32-bit constant stored at a colour's address** (`lui` + `ori` + `sw`) sets r, g, b and code at once
  (`Shadow_BuildPrims`).
- **`addPrim` is PsyQ's 24-bit bitfield macro** (`Prim_FillRect`), as in Game Flow.

### Types

- **`void` functions leave a result by accident.** `Anim_FitStep` seemed to return the key, because `v0` held it at the end. As a
  `void` function it is exact: the compiler had only used `v0` as a scratch register for the store before.
- **An unsigned counter gives `sltiu`,** a signed one `slti` (`Campaign_InitNewRun`).
- **`s16` results of a shift.** `(a * b * c) >> 19` already fits 16 bits, so storing it in an `s16` costs nothing where it is
  computed; the maximum of two such values is then sign-extended again, which retail does (`Sfx_SetSlotVolume`).
- **A row address computed from the index first.** `index * 8 + (u32)base` gives `addu a1,a1,a0`; `base + index * 8` gives
  `addu a1,a0,a1`. The compiler puts the pointer first when it knows which operand is one (`Archive_GetChild`).

### Loops

- **Index, do not walk.** `for (i = 0; i < 24; i++) g_SfxSlots[i][0] = 0xFFFF;` made the compiler count down and step its own
  pointer, exactly as retail. The same loop with a hand-written pointer or count-down loads its constants in another order
  (`Sfx_StopAll`, `Pose_CopyValidMatrices`, `Sound_UpdateVoiceSlots`, `Pad_Read`).
- **A search loop from 0.** A separate test of element 0 followed by a loop from 1 was the compiler's own copy of the first round,
  not something in the source (`Sound_CloseBanksFrom`).
- **The step belongs in the body or in the header.** `p += 0x14` as the last statement of the body lets the counter's `addiu`
  move into a load delay (`FlatMesh_BuildPrims`).
- **`continue` instead of `if (...) return`.** `MemCard_SaveRetry` needed `if (failed) { if (tries++ < 6) continue; return r; }
  return 0;`: one shared exit with the result prepared in a delay slot.

### Statements and temporaries

- **A value read before a store.** `step = g_FrameStep; phase += step << 5;` loads 32 bits; `phase += g_FrameStep << 5` narrows
  the load to 16 bits, because only 16 bits are stored (`Effect_UpdateBurst13`).
- **One variable, reused.** In `Sound_OpenBankGroup` one register takes three table entries in turn: one variable assigned three
  times. Three variables let the compiler load all of them first.
- **One variable per job.** The reverse in `Pad_ReadPressedCheckConnected`: the `else` arm needs its own `status`, or it shares
  the register of the first arm.
- **Post-increment in an argument:** `Archive_GetChild(archive, next++, &child)` increments before the call.
- **`if` / `else` instead of `?:`** keeps a store in each arm (`Sound_SetCdReverb`, `Pad_SendActuator`).
- **An `if` chain, not a `switch`,** when every test is a `beq` on the same register in source order (`Frame_Begin`).
- **The order of independent stores** shows in the bytes. All orders of the five statements in question were compiled
  (`Camera_InitMatch`, `Dialog_OpenYesNo`, `Prim_FillRect`).

### Nested functions

GNU C lets a function be defined inside another one and use its variables. The compiler then passes a hidden pointer to the outer
function's stack frame, on MIPS in `v0`. A routine that reads `v0` on entry, although nothing returned a value there, is a nested
function. `Stage_DrawNode` looked as if it took a hand-made work area in `v0`; written inside `Stage_DrawNodeList`, both are exact, and
the offsets give the outer function's locals in order: two shared arrays of 0x1E00 entries, 10,000 lit colours, the node index, the
packet pointer and the saved ordering table.

### The scorer

A `jal` or a table address only matches if its target sits at the retail address. `main_exe_score.py` therefore links
a nested or static helper at the address in its comment and a jump table at the address in `RODATA`. That alone made three
functions exact.
