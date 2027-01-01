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

## Second set of patterns

### Structs tell the compiler what cannot overlap

- **A real `struct` pointer instead of `*(s16 *)(p + 0x10)`.** The compiler must assume that a store through a cast pointer may change
  any global variable, so it reloads globals after it and keeps loads and stores in source order. A field of a struct cannot
  be a plain global variable, so it reorders freely, as retail did. This was the largest single win: `Pose_SampleMatrices`,
  `Effect_UpdateBurst14`, `Exe_FrameUpdateB`, and `Fever_LoadStep` (125 differing rows down to 22 in one rewrite).
- **PsyQ's `TIM_IMAGE`.** `TimTable_Resolve` and `TimTable_LoadCore` load the same values from the stack again and again. They are
  the fields of a local `TIM_IMAGE {mode, crect, caddr, prect, paddr}`: the header reader from the PsyQ samples, copied into the code.
- **The exception:** where retail adds a large offset only in the load itself (`lhu v1,0x3ec(a0)`), the source used a cast address,
  not a struct array, which would have put the offset into a register before the loop (`Clip_SeekFrame`).
- **Copying four aligned bytes at once** is a struct assignment (`MemCard_Format`); the card file is built from three struct
  assignments (`MemCard_Save`).
- **`volatile`** on a variable that an interrupt writes forces a new load at each use (`g_VBlankCount` in `Game_Main`).

### Prototypes

- **A `void` prototype frees `v0`.** After a call to a function declared to return a value, `v0` counts as written even when the result
  is ignored, so the next temporary goes to `v1`. The last three rows of `Fever_LoadStep` became exact when the BIOS memory copy
  was declared `void`; the last three of `TimTable_LoadCore` when `LoadImage` was declared to return `int`, as in PsyQ.
- **`(signed char)x != 0` is not enough for `lb`:** for a test against 0 the sign does not matter and the compiler loads unsigned. The
  pointer itself must point to signed characters.
- **`int` parameters copied into `s16` locals** keep the narrowing inside the function; the order of these locals is the order of the
  loads (`Sound_SetMixLevel`).

### Repeated code is a macro

GCC 2.95 at `-O2` does not expand an ordinary `static` function in place. Where retail repeats a calculation, the source had a macro or
wrote it out: sprite corners (`Sprite3D_*`), text sprites, ring steps, the effect anchor.

### Variables

- **One variable, several jobs.** In `MemCard_Save` the loop counter and the byte count of `write` and `read` share `s0`: one variable. The
  same holds for the accumulating `v` in `Xa_Update` and for the counter of both loops in `Clip_Open`.
- **Separate results.** `count += f();` without a temporary, when retail does not share a register with an earlier result.
- **The order of local declarations** sets the stack offsets of arrays and structs.
- **`{ int next = width + 1; width = next + glyph->width; }`** adds the 1 first; the compiler merges `width += 1; width += w` differently.
- **A byte kept in a local** (`step = clip[6]`) is loaded once; `clip[6]` at each use is loaded again after every store.

### Loops and branches

- **An unused counter runs backwards.** `for (i = 0; i < n; i++)` whose body never reads `i` becomes a count-down (`Font_DrawText`).
- **`switch` with two cases** compares in another order than `if` / `else if` and puts the bodies after the tests (`Fever_LoadStep`,
  `Dialog_UpdateYesNo`).
- **`goto retry`** inside a `for` gives retail's shape for "try this item again"; an inner `while` does not (`Xa_Init`).
- **Default inside each branch.** Where retail sets the same default in both arms, so did the source (`PadJudge_CountCommandSteps`).

### Arithmetic

- **`(x * 64) >> 12` and `x >> 6`** are equal, but the first loads signed and shifts once; the second loads unsigned.
- **`value % 10` stored in a `u8`** keeps the `andi` that a later use as `int` would drop (`Font_DrawNumber`).
- **`* 32 / 5`, `/ 2`:** plain division. The rounding correction for negative numbers in retail (`srl 31`, `addu`) proves it.

### Strings and tables

- **`u8 path[80] = "\\";`** copies 2 bytes and calls `memset` for the rest (`Archive_OpenToc`). The scorer needs the file's constant data
  address in `RODATA`.
- **A real 3-D table** `g_CommandTables[side][mode][kind]` gives retail's order of shifts and adds.

### Not output of this compiler

These stay behavioural reconstructions. Batch 7 read every listing again; 56 of the 64 functions that are not exact are of this kind.

| Kind | Functions | What shows it |
|---|---|---|
| Assembly of the game (47) | the 32 `MeshPrim_Type*` | `s0` and `s1` are saved in the caller's argument area, the stack pointer never moves; `t` registers first |
| | `Mesh_TransformVertices`, `Mesh_LightNormals` | `t` registers first, `at` as a wait counter, GTE instructions between |
| | `Pose_LerpRow`, `Gte_Dot`, `Matrix_ScaleByVector`, `Matrix_ScaleColumns`, `Matrix_ScaleRows`, `RotMatrixZYX` | the same signs, or values loaded for the GTE between other work |
| | `Bpe_Decompress` | saves `s0` and `s1` to the scratchpad, not the stack |
| | `Vec_ScaleToShort`, `FlatMesh_LinkTris`, `FlatMesh_LinkQuads` | return address in `t3`, or `t` registers used first |
| | `Min3`, `Ratio_ScaleToShort`, `Copy32Bytes` | results in `t` registers while `v0`, `v1` and `a3` are free |
| PsyQ library, assembly (4) | `MulMatrix0`, `CompMatrix`, `_patch_pad`, `_remove_ChgclrPAD` | GTE code; the two pad patches keep `ra` in a global and use `addi` |
| PsyQ library, C from another compiler setup (5) | `VSync`, `VSync_Wait`, `PadIrq_VblankPending`, `PadIrq_ResetJoyCtrl`, `Exe_8004BD18` | normal `v0`/`v1` use and stack frames, but every global is reached through an assembler macro (`lui at` before a store) |

`Pose_BlendMatrix`, `PointList_Project`, `Model_DrawReflection`, `Clip_SeekFrame` and `Camera_BuildView` once looked hand-written too. They are compiled C, some around one block
of inline assembly: a stack frame, `s` registers and compiler-made address loads in front of the block give it away. Look at the first 20 instructions before calling a function assembly.

## Third set of patterns (the match camera)

- **A value assigned once too often.** In `Camera_StartSectionShot` retail loads the upper half of `g_BeatTimes`' address at the top and uses it in 14
  places, yet the value it was loaded for is gone. `ticks = g_BeatTimes[0];` before the `switch`, overwritten in every case, does this: the
  late clean-up removes the load but keeps the half address, which the other uses already share. 42 exact words became 464.
- **A switch value kept in its own variable.** `turn = g_SectionTurn; switch (turn)` loads it once; the later array index loads it again.
- **One variable per job, again.** The opening shot of `Camera_FeverShots` needed its own `length` and `opening`, in the block that uses them. With the function's
  `ticks` the value sat in a saved register. The same for the random pick in `Camera_StartSectionShot` (`pick`, then `slot = pick`).
- **Repeat shared stores in every branch.** `count = 4;` after the beat time in both arms, not once after the `if`; the compiler merges equal tails
  (`Camera_Track`, `Camera_InitRailDeck`, `Camera_StartSectionShot`).
- **Header fields through scalar casts.** `*(u16 *)path` for a path's key count, not a struct member: this keeps loads and stores in source order.
- **A table walked in a loop** goes through a local pointer assigned just before the loop (`steps = g_CamLeanSteps`) and an index.
- **Reads first.** Where retail has loaded everything before it stores, so did the source: both values into variables, then the stores, then the call
  (`Camera_FeverShots`).
- **`(u16)((Random() & 1) + 0x100)`** stops the compiler from moving the constant into the later addition.

## Fourth set of patterns (clips, timer, memory card, stage events, attract demo)

- **The result of a call that nobody uses** still occupies `v0` at the call, so the next address goes to `v1`. `Attract_Start` was six words off in
  every order of its statements until `Sound_SetReverb` was declared `s32`; the routine does return a value. This is the opposite case of "A `void`
  prototype frees `v0`" above: when two registers are swapped right after a call, try both prototypes.
- **One variable through a whole function.** In `Attract_Setup` the random pick, player 1's character and the scene bytes share `a2`. With one `s32 n` for
  all of them the last 22 differing words disappeared.
- **Reading back a global of 16 bits.** `g_StageId = table[n]; character = g_StageId;` gives `lbu a1` and `move a0,a1`: the byte is loaded once and
  copied for its second, wider use. A local `s32` gives one register, reading the table twice gives two loads.
- **The width of an old value decides how the new one is loaded.** `s16 old = g_Cue; ... if (g_Cue != old)` keeps the new byte as `lbu`, `sll 24`, `sra 24`
  with the shifted half shared by a later compare; with `s8 old` the compiler loads `lb` once (`StageEvent_Update`).
- **A value computed in front of the `if`.** `k = n + 1;` before the test for a free slot, although only the free slot uses it
  (`StageEvent_QueueRequests`).
- **`switch` with two cases and `return` in each** lets the compiler merge the equal stores (`MemCard_Ready`).
- **An `lw` followed by an unfilled delay and `addiu`** on a variable that an interrupt writes: `volatile` (`Timer_OnOverflow`).
- **Two bytes next to each other, each with its own `lui`,** are two variables (`g_SceneCharP1`, `g_SceneCharP2`), as with the card events.

## Fifth set of patterns (start-up, counter ring, models, stage objects)

- **A function that saves `v0` at its entry is nested,** also when it never uses it. `Model_ResetRowScale` stores `v0` at `0(sp)` and only writes three
  words, so it belongs inside its caller. Moving it into `Match_ReplayReset` took that routine from 4 to 246 of 259 exact words: its frame and every
  `addiu v0,sp,0x10` before a call come from the nesting. Where several functions in a row save `v0`, look at the function that follows them.
- **A table through a local pointer.** `Actor **pair = g_DancerObjects[0]; a = pair[s * 2];` computes the address first and the index second;
  `g_DancerObjects[s][0]` does it the other way round, in every spelling tried. This was the last difference in `Match_ReplayReset`.
- **The result of a call through a table** counts too: `g_StageInitTable` holds functions that return the new cursor. With `void` the address
  went to `v1`, with a pointer result to `v0`.
- **An argument nobody mentions.** `a0` still holds the stage record when `Stage_RunUpdate` calls through its table, and the address is loaded into `a1`: the record
  is the argument.
- **`for (i = 0; i < a + b; i++)`** with an unused counter becomes a loop that counts down to 0 and ends in `bne`. Written as a countdown with `i > 0`
  it ends in `bgtz` (`Mesh_Fixup`).
- **`if (node != 0) { ... } return cursor;`** against an early `return cursor;`: only the first gives one exit with `move v0,s0` in front of it. The order of the
  `case` blocks in the source is their order in the code (`Model_BuildPackets`).
- **`2 * x * h` is folded to `x * (2 * h)`** when both products share `h`; `(x << 1) * h` is not (`Sprite3D_DrawFT4Standing`).
- **A mesh pointer in a saved register** before three calls: the source read it into a variable first (`Model_DrawReflection`'s walker).
- **`volatile`** on both counters of vertical blanks, which the interrupt writes (`display_boot.c`).
- **`s32` parameters** for values stored as 16 bits avoid a sign extension that retail does not have (`Display_SetSize`).
- **Loop pointers set by statements** (`s = sparks; point = points;`) just before the loop, not in their declarations (`Sparks_Draw`).

## Sixth set of patterns (clips and poses of the dancers)

- **A table through a pointer to a struct** loads the table's address before the index: `struct { Fn a[2][19]; } *t = (void *)Table; t->a[side][id](x);`. The plain
  `Table[side][id]` works out the index first. These few words were the last difference in `Actor_PoseAndDraw`.
- **A local pointer to the scratchpad** for the fields (`MATRIX *m = (MATRIX *)0x1F800000; m->m[0][2] = -m->m[0][2];`), while the calls around it get the constant itself.
  The constant in the field accesses folds into an absolute address, which retail does not have.
- **Write an address out at both uses.** `&actor->light` twice, not once into a variable: the variable changed the register and the order of the code around it.
- **A local that two `case` blocks share** is allocated for the whole function. That lets a divisor reuse the index register.
- **`while ((type = e->type) != 0) switch (type)`** with an unsigned `type` gives retail's event loop: one load, one test, then the jump (`Anim_StepClip`).
- **`if (a == 3 || a == 4)`** as a group of its own becomes one range check (`a - 3 < 2`, unsigned).
- **Nested again:** `Model_ScreenMatrices` in `Actor_RequestClip`, `Model_RefreshMatrices` in `Actor_PoseAndDraw`. Both save `v0` on entry.
- **Ghidra's function ends can be wrong.** `Actor_RequestClip` is 5,496 bytes, not 796, and `Actor_PoseAndDraw` 2,364, not 516. The "gaps" behind
  them were their own code.

## Seventh set of patterns (memory card pages, model package, lights, sparks)

- **Unused code can decide the stack.** Seven spilled values of `Light_Update` had the right registers and the wrong stack slots. Adding empty `asm` statements showed that
  the compiler saw a few instructions too few: the 12-bit angle is an inline function, `Angle12(x)`, not an expression. An inline function leaves instructions
  behind that are deleted later but still count. Try this whenever only stack slots differ.
- **Copy a struct of structs member by member.** `a.angle[0] = b.angle[0];` three times, not the 24 bytes at once.
- **`(u32)(x * t) >> 12`** into an `s16`: the shift is `srl`, although the value has a sign; only the low 16 bits are kept.
- **`sin * 128 >> 12`, not `sin >> 5`.** The compiler keeps both shifts, so the source had a scale (128, 96, 64) and a 4.12 value.
- **`for (i = 0; i < n; i++, p++)`:** the second pointer belongs in the loop's head when its addition comes after the counter's.
- **`r = (0x4000 - rand()) >> 7`** into an `s16` becomes `<< 9 >> 16`.
- **An array with one element:** the message table is read as `g_MsgTexts[0][id]`, and its declaration needs the `[1]`.
- **`if (a == 0) { if (b == 0) x = 1; else x = 7; } else x = 1;`** gives retail's shared tail.
- **A variable of its own for a second count.** Reusing `count` for another list cost 155 of 210 words in `Actor_LoadCompanion`.
- **Independent stores have an order.** Where only the order of stores differs, try the permutations by machine; each has one source order that fits.
- **Not solved:** `Actor_LoadModelPackage` (511/616: three registers rotated) and `Effect_BurstSpawnB` (76/212: one loop pointer that retail does not share).

## Eighth set of patterns (the last ranges, AutoSave, Mesh_Draw)

- **Write a state machine out.** `AutoSave_Run` went from 6 to 617 of 617 words in one step: a plain `switch (g_FlowPhase)`, every message written as three stores, no
  helper functions. The compiler itself merges equal ends of cases (*cross-jumping*); a helper in the source gives other code.
- **Stores before a call keep their source order.** In `AutoSave_Enable` only the order of two assignments before a call was left (`g_FlowPhase = 101;` first).
- **Write repeated calls out as well.** `Mesh_Draw` has 32 calls one after another, not a loop over a table: 0 to 429 of 441 words.
- **Two variables for one value.** The last 12 words of `Mesh_Draw` needed a second pointer (`z = z_stack; depths = z;` and `depths = C; z = C;`) and the first
  argument in a variable that is set before the `if`.
- **`i < sizeof(a.b)`** is an unsigned comparison (`sltiu`) although `i` is an `int`.
- **Copies:** a loop that copies 12 bytes and counts down from 5 is `for (i = 0; i < 6; i++) a.row[i] = b.row[i];` with a 12-byte struct. A loop that copies 16 bytes up to
  an end address is the assignment of one large struct.
- **Two statements for a long expression:** `x = e >> 10; x = x * 8 / 5 >> 10;` and `w = -w;` between the two pairs gave all 184 words of `PolyFT4_DrawSpriteRotated`.
- **A field's volume first:** `vol = tone.vol << 6` in a variable, then `(attr & mask) | vol`.
- **Inline assembly shows itself** by a `t` register in a function that otherwise looks compiled, and by a filled delay slot behind a load (`Memcpy_Fast`). The assembler
  tool needs a tab in `.set<tab>noreorder`, or it adds `nop`s.
- **Stack nobody uses** (16 bytes in `DanceViewState_Update`) is a local array that the source declares and never touches.
- **Not solved:** `DanceViewState_Update` (324/329): `v0` and `v1` are swapped where the menu's state is read. About 120 rewrites did not change that.

## Ninth set of patterns (effects, cameras, model set-up, packets)

- **One loop, one set of variables.** `Mesh_BuildPackets` has 32 loops. Its texture slot and blend mode are declared inside each loop, not once for the function; the packet
  pointer then gets retail's register by itself. Loop over structs, not byte offsets: 137 to 1,930 of 1,930 words.
- **A colour is a struct of four bytes.** `packet->c0 = record->c0;` gives `lwl`/`lwr`/`swl`/`swr`. Sign of it elsewhere: a spilled argument is loaded into a new register
  every time (`v1`, `a1`, `a2`, `a3`, `t0`, `t1`), because those copies need spare registers.
- **Index first in an address** (`addu a0,index,base`): `(T *)(i * sizeof(T) + (u32)base)`. `&base[i]` and `base + i` give the other order.
- **Separate buffers on the stack.** `Mode_LoadOverlay` has `u8 body[0xA820]; u8 file[0xA820]; u32 work;`. One big array gives other address code. The size of the last one
  decides the frame: 8 bytes instead of 4 was wrong by 8.
- **C around one block of assembly:** `__asm__ volatile` with the scratchpad pointer as input, `.set<tab>noreorder`, `.set<tab>noat` if `$1` is used, GTE commands as `.word`. A
  subroutine may stand inside the block (`Pose_BlendMatrix`). One `Scratch *s` set at the top, used in the C and passed to the block, fixed the registers
  (`Camera_BuildView`, `Pose_BlendMatrix`).
- **A macro in `do { } while (0)`** leaves marks that stop instructions from moving across it: `ADD_PRIM`, `BIND_CLIP`, the matrix-zeroing macro in `Actor_BindData`.
- **A cursor advanced in two steps:** `p += size; p = ALIGN4(p);`. And one variable per role (`end` for the last cursor) in `Stage_BuildModel`.
- **A pointer and its copy:** `prim = g_PrimNext; tp = prim; ...; prim += 8; g_PrimNext = prim;` (`Model_DrawReflection`). In the bursts: `(*(type **)&g_PrimNext)++`.
- **Packet links as a bit field:** `P_TAG.addr`, 24 bits (`Actor_DrawShadow`).
- **`for (i = 0; i < n - 2; i += 3)`** with `n - 2` in the condition, not in a variable (`PointList_Project`).
- **Return types of callees matter:** a callee that returns a value swaps `v0` and `v1` after the call (`RotMatrix` returns `MATRIX *`, `SsVabClose` an `int`).
- **`turn == 1 || turn == 2`** is `(u32)(turn - 1) < 2` where retail has one comparison.
- **`d = want - x; d /= 8; x += d;`** in three statements; raw and masked values in separate `int`s; globals written out at each use.
- **No `const`** on a table whose loads stay in order with stores.
- **Not solved,** after a bounded search by machine each: `Scene_LoadStep` 1832/1833 (one `addiu` that is an `ori` in ours), `Camera_FeverMode2Shots` 293/325, `Actor_LoadModelPackage`
  511/616, `Camera_UpdateAttackTarget` 180/196 (two pairs of registers swapped), `Camera_StartResultShot` 262/291 (29 words in another order), `Sound_OpenBankGroup` 26/37
  (registers only), `Effect_BurstSpawnB` 76/212, `Clip_Open` 44/92.
- **Units and frame layout.** The behaviour units build with another compiler, which orders locals its own way. A unit must not compare addresses of locals: `ModeOverlay_Load`
  now logs which buffer each call gets. Retail's addresses are proven by the exact match.
