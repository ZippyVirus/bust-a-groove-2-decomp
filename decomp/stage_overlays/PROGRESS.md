# Stage overlays: progress and source patterns

## State

Tsutomu's stage (BUST2.BIN entry 244 item 0) is complete in C: 75 routines, 27,512 bytes, 69 of them byte-exact. The six
near misses behave like retail (`tools/stage_near_miss_diff.py`). Shorty's, Comet's and the TV studio were finished before.

- **Why this stage was next:** it had the least code of the ten normal stages that were left. The others have 29,456 (Bi-O),
  29,644 (Capoeira), 29,720 (Pander), 34,060 (Strike), 36,424 (Hiro), 36,692 (Kitty-N), 40,812 (Heat), 44,704 (Robo-Z Gold)
  and 46,540 (Kelly). None shares much code with a finished stage: Strike most, 2,748 bytes.
- **Next:** Bi-O (entry 231) is the smallest left. Strike (entry 243) is the one that reuses most finished code.

Byte match: 267 of 282 functions (`byte_match.csv`, `python tools/overlay_score.py stage_overlays`).

| Open function | State | Reason |
| --- | --- | --- |
| `ShortyStage_SetLightPreset` | 110 of 112 words, equal size | Two address additions have their operands in the other order. Index, pointer and cast forms were tried. |
| `ShortySprite_Draw` | 337 of 357 words, equal size | Only the preamble differs: retail adds the base and the offset of the record after the matrix loads. The order of corners, matrix copy and pointer was varied without effect. |
| `ShortyFx_FeverFx` | 187 of 216 words, equal size | Same instructions; four address halves held through the loop sit in other saved registers. About 650 spellings were tried. |
| `ShortyFloor_LightRow` | 25 differing rows, 16 bytes longer | Dead code, hand-written assembly in retail (`$t` registers, a wait loop on `$at`). |
| `ShortyFloor_ProjectRow` | 67 differing rows, 72 bytes longer | Dead code, hand-written assembly like `LightRow`. |
| `StudioFloor_LightRow` | 25 differing rows, 16 bytes longer | Dead code, the same assembly with 31 in place of 19 as the last point. |
| `StudioFloor_ProjectRow` | 67 differing rows, 72 bytes longer | Dead code, as above. |
| `CometFloor_LightRow` | 25 differing rows, 16 bytes longer | In use, but the same hand-written assembly with 19 as the last point. Same results as retail on 150 states. |
| `CometFloor_ProjectRow` | 67 differing rows, 72 bytes longer | In use, as above. |
| `TsutomuMesh_Init` | 228 of 229 words, equal size | One `move` copies the argument from another register that holds the same value. About 300 orders of the first six statements were tried. |
| `TsutomuStage_DrawWall` | 293 of 297 words, equal size | Two stack slots change places: the loop counter and a product. 24 declaration orders and types were tried. |
| `TsutomuChain_Turn` | 34 of 36 words, equal size | `lui` for the list and `li` for the counter change places. About 150 loop forms were tried. |
| `TsutomuChain_Init` | 77 of 82 words, equal size | Retail copies the chain's address to a second register before the last loop. 70 forms were tried; the nearest adds the offset in the copy. |
| `TsutomuDragon_Rise` | 139 of 146 words, equal size | Retail reads the time again after it has formed the rest of the sum. About 220 forms of the sum were tried. |
| `TsutomuConfetti_Draw` | 224 of 236 words, equal size | Retail fills a branch delay slot with the packet pointer's address half and reads the CLUT later. |

## How C becomes these bytes

The compiler builds expressions, removes repeated ones, moves constant work out of loops, chooses registers and
reorders instructions. `decomp/character_overlays/PROGRESS.md` explains these steps and lists the patterns found
there. The ones below were confirmed by at least one stage function that became exact.

### Work that is deleted still counts

The compiler makes some decisions before it removes useless instructions, so C that leaves no trace in the output can
still change it. This solved the last large functions.

- **A field updated in two steps.** `phase += x; phase &= 0xFFF;` stores twice. The first store is removed, but its
  instructions made the loop longer when the compiler decided what to move out of it (`ShortyFx_Trails`).
- **Locals set in a loop that does not use them.** The second loop of `ShortyFx_Panels` reads `x`, `y` and `z` like the
  first and never uses them. No load remains, but without them the loop is compiled differently.
- **The same assignment repeated.** The mirrored branch of `ShortyBillboard_Rolled` sets the whole texture block again.
  The extra stores vanish, and the register priorities change.

### Loops

- **Counters are `s16`.** Two loops may use one counter or two, which decides whether it shares a parameter's register.
- **The record pointer steps in the last statement of the body**, with `i++` in the header.
- **The number of instructions in a loop** decides whether an address is computed before it and whether `i * size`
  becomes a moving pointer. A loop that differs only in this usually has a statement too many or too few.
- **Flat pointers:** `s16 *c = trail.shade[0]` with `c[i + 32]` differs from `shade[1][i]` (`ShortyStrip_Draw`).
- **A second counter for a second table.** `for (i = 63, k = 0; i < 81; i++, k++)` with `colour[k]`, not `colour[i - 63]`
  (`Studio_DrawLamps`).
- **Indexes, not pointers moved by hand.** `cur[i].vx` and `q[i].x0` in `for (i = 0; i < 32; i++)`. The compiler makes the
  moving pointers itself and turns the end test into a signed pointer comparison, which is the sign to look for. With
  pointers written by hand it keeps a value that retail reads twice (`StudioFloor_Draw`, `ShortyFloor_Draw`).
- **A loop that keeps `i + 1` from the top of its body** has a second local: `for (row = 0; row < 4; row = next) { next = row
  + 1; ... }`, with other counters in the loops before and after it. That also made the compiler share an address half
  through the whole function (`CometFirework_Step`, 91 rows to 0).
- **`i << 2 >> 2` as an index is a stand-in.** In the last loop of `Studio_DrawCone` it gives the exact bytes, and plain `i`
  does not. It has the same value, but the original source surely had something else there.
- **One moving pointer or two.** `p = &s->prop[i]` at the top of the body gives one pointer for the fields and the call.
  `s->prop[i]` written out each time gives two (`StoryComet_Update`).
- **A loop end tested with `sltu` on a moving pointer** comes from a `u32` counter that indexes the table: `for (i = 0; i < 30; i++)`
  with `channel[i]` (`CometRunner_PoseNodes`). A signed counter gives `slt`, and a pointer written by hand adds a test before the loop.
- **A variable kept in a register through a loop and stored once behind it** needs the other reads to be struct fields.
  `g_StageObject->clipFrames[n]` allows it, and the same read through a cast and an offset does not (`CometRunner_StepClip`).
- **The far branch first.** `if (i != 0) { ... } else { ... }` and its mirror give different layouts; retail's order of the
  two blocks shows which one was written.
- **A value set in the `for` header is set again at the end of the loop.** Written once above the loop, it stays there.
- **Counters 1 to 8 with `i * 8 + k`** keep their own start value. Counting from 0 and adding 8 is folded.
- **The record before:** `(g_ShortyFlock - 1 + i)->prim`, not `g_ShortyFlock[i - 1].prim`.

### Data

- **The state of an effect is one struct**, reached through one base address, usually a local pointer set at the top.
- **Where that pointer is set matters.** `ShortyFloor_Init` became exact when `s = &g_StageSheets[0]` moved below the
  first store.
- **The sheets are one table, `g_StageSheets[]`.** `ShortyStage_ScrollTextures` takes four row pointers at its top.
- **The scratchpad is a local pointer set at the top** (`FloorPad *pad = (FloorPad *)0x1F800000;`) and used for every field.
  With the constant in a macro, or the pointer set inside the loop, the compiler knows the address too early and forms the
  sums in another order. This solved both floors.
- **A table read many times in a loop is a local pointer set at the top** (`sprite = g_CometSkySprites`). Without it the compiler keeps
  one address per field (`CometSky_Draw`).
- **Screen points are `DVECTOR` read as one word** (`*(s32 *)&sxy[a][b]`). An `s32` array forms its addresses in another way.
- **`*array`, `array->f` and `array[0].f` are three different things** to the compiler when the array lies inside a struct
  (`TsutomuChain_Turn`). When one is close, try the other two.
- **An array with a variable length is one.** `SVECTOR v[n + 1][3]` gives the stack arithmetic at the top of
  `TsutomuStage_DrawWall`; three pointers then walk through it in steps of 3.
- **A local set to another address after its last use** is removed, but the compiler then no longer knows that the pointer
  stays away from the stack, and it loads stack values again inside the loop (`out = corner` in `TsutomuMesh_Init`).
- **Keep the mesh pointer** (`StageMesh *m = node->mesh`) and read `m->v[n]` each time.
- **An address used three times is formed once.** `VEC_SET(type, &p->lower[3], x, y, z)` takes a pointer, and the
  corners in `ShortyFx_InitPanels` then share one moving base.
- **Flags are `s8`** (`lb`). `x *= -1` loads with `lb`, and `x = -x` loads with `lbu`.
- **`u16` locals give `lhu`** where the same code with `s16` gives `lh` (`ShortyFx_Panels`).
- **`ot_bias[i] -= x` and `ot_bias[0] -= x`** give the compiler different knowledge about what else a store may change.

### Statements

- **Write an index or a table entry out each time** (`shade[(ring - 1) & 1]`, `table[person].vx`). A local for it lets the
  compiler keep the value (`Studio_DrawCone`, `Studio_DrawPerson`, `Studio_DrawBulbs`).
- **One packet pointer for the whole function** (`mode` in `Studio_DrawCone`) keeps its register when it is combined with a mask.
- **The order of the stack slots** depends on the number of instructions in the whole function.
- **A halfword copied to a byte through a `u16` local** stays `lhu`; written directly, it becomes `lbu`.
- **`ot - (n - 0xFFF)`** and `&ot[0xFFF - n]` are the same entry with other instructions (`StudioFloor_Draw`).
- **Packets come from a post-increment:** `p = (*(POLY_FT4 **)&g_PrimNext)++` (`NEXT_PRIM` in `shorty_stage.h`). It
  keeps the old value in `$v0` and copies it.
- **`setUVWH` and `setXYWH` are PsyQ's macros.** `u + (w - 1)` comes from `setUVWH(q, u, v, w - 1, h - 1)`, and `u + w - 1` written by
  hand adds in another order (`CometSky_Draw`).
- **`addPrim` uses PsyQ's bit fields** (24-bit address, 8-bit length), not masks written by hand.
- **`a = b = value`** stores into `b` first.
- **Three sums into a vector go through `VEC_SET`.** It forms all three before it stores the first (`VEC_ADD`, `VEC_SUB`,
  `MAT_PLACE` and `MAT_MOVE` in `tsutomu_stage.h`).
- **The matrix pointer for `COPY_ROTATION` is set right before the macro**, not at the top of the function.
- **`g_FrameStep << 1` is not `g_FrameStep * 2`**, and for a `u8` argument `u + 240` is not `u - 16`.
- **`otz = sz >> 2; otz += 304;`** keeps two statements apart that one expression would merge.
- **A sign as a step:** `((v >> 15) & 1) * 2 - 1` moves a halfword toward 0 without a branch.
- **`return 99;` inside the loop or right behind it**, not a closing `else`, gives the separate failure return of
  `TsutomuSpark_Add` and its relatives. Such a return can look like a function of its own (`801DF130`, 8 bytes).
- **A sine stored in an `s16` field is first an `s32` local.**
- **A local used in two `case` blocks is declared in each of them.**
- **`state = order[step]; step++;` is not `state = order[step++];`.** The first reads `step` twice (`CometRunner_Pace`).
- **The side of a comparison** can decide a register: `length * 2 <= time`, not `time >= length * 2` (`CometRunner_StepClip`).
- **A rotation copied as five words through `$t0`-`$t3`** is the macro `COPY_ROTATION` (`ShortyStage_Update`, `CometStage_Setup`).
- **Change the field, then test the field:** `f -= x; if (f < 1)`.
- **`a - (b - 2)` is rewritten to `(a + 2) - b`.** Where retail forms `b - 2` first, both halves are locals, `a` before `b`:
  `width = g.w; tuck = g.kern - 2; step = width - tuck;` (`Stage12_DrawCredits`).
- **Code that stands twice in retail was written twice.** `Stage12_DrawCredits` fills its packet in three places. One shared
  inline function gave 1,060 bytes against 1,512.
- **An index with its own local** (`i = c - 0xB1; &table[i + 1]`) keeps the subtraction. Written inside the brackets, it is
  folded into the table's address.
- **A byte read twice from memory** is a local that is assigned twice (`next = *s`), once before the calls and once after.
- **`-x + C` is not `C - x`.** The first makes a negation and an addition.
- **`sin * 0x400 >> 12` is not `sin >> 2`.** The first loads a signed halfword and shifts once. The second makes a
  pair of shifts.
- **`x * 0x400 >> 12` for a quarter** also shows in plain coordinates: `lh` and one shift, where `x >> 2` stored in an `s16`
  gives `lhu` and two shifts (`CometVisitors_Init`, `CometStage_Sway`).
- **`a + C + (w - x)`** keeps `(w - x) + C` together. `a + (w - x + C)` is rewritten to `(a + C) + (w - x)` (`CometTex_Scroll`).
- **A sheet used by a loop** is a pointer set at the top (`sheet = &g_CometSheets[4]`). Where retail forms the table's address
  a second time, a second pointer is set inside the loop (`CometSigns_Init`).
- **A record pointer declared before a matrix with an initialiser** is computed before the matrix is filled
  (`CometVisitors_DrawShadow`).
- **The order of a sum** decides which operand is loaded first: `sz[b] + ((sz[a] + sz[c]) >> 1)`.
- **The order of plain assignments shows in the machine code.** A search that moves one line at a time and scores each
  order found `CometRocket_InitCrash`, `CometRocket_InitLaunch` and `CometFirework_Init` within seconds.
- **`{ 0xF00, 0, 0 }` is not `{ 0xF00, 0, 0, 0 }`.** With three quarters of the written numbers zero, the compiler clears the
  local with `memset`. With two of three it copies it from a constant (`CometDebris_Step`).
- **A chain of `if` on a state is a `switch`.** Its jump table has to be linked at the retail address before the code
  that loads it can match (`RODATA` in `tools/main_exe_score.py`).
- **An event number is unsigned.** `sltiu` in a `switch`, or no range test at all before the values 0 to 3, is the sign
  (`StoryPander_Event`, `StoryKelly_Event`).
- **An empty `case` leaves a trace.** `case 2: break;` adds no code of its own, but the compiler then tests the middle value
  first (`StoryComet_DrawSprite`).
- **Two values picked by `if` chains are two locals.** With one local for both, two registers change places
  (`height` and `speed` in `StoryComet_DrawSprite`).
- **`x - 0x1C + 7` stored in a byte adds 0xEB**, and `x - 0x15` adds -21 (`StoryShorty_DrawSprite`).
- **Rotated billboards:** first the four products `>> 12`, then the four divisions. The main program's
  `Sprite3D_DrawFT4Rotated` has the same form.

### Functions and parameters

- **Billboards take** `u8 r, g, b, u, v`, `u16 clut, tpage`, `s16 w, h` and `s32 scale, semi`. A wrong width shows as
  extra or missing shifts at the top.
- **A narrow parameter is cut down by the called function**, so an `s8` parameter costs shifts there.
- **The return type counts even when the result is unused**, because it occupies `$v0`.
- **A changed copy gets its own variable.** `bw = w >> 4` leaves `w` in its register (`ShortyTex_Scroll4`).

## Not in C yet

- The other nine stages' overlays have no ledger rows. `robo_z_gold/` has its own evidence and is not counted here.

Comet's, Shorty's and Tsutomu's stages and the TV studio are complete: no function end lies outside their ledger rows
(2027-01-01). Tsutomu's 75 functions cover `801DB20C` to `801E1D84` without a gap.
Comet's 78 functions cover its 35,336 code bytes without a gap.

`comet_gate.c` and `comet_runner.c` read the same constant at `801DB240`. The compiler shares constants only inside one file, so
these two were probably one source file originally; the split here is ours.

**Open:** what calls the five `Story*_Update` routines. The executable, the endings overlay and BUST2.BIN hold no call of
them and no pointer to them; only the five event handlers are in a table (80099900).

## Oddities of the retail code

- `CometStage_Step`: while paused, a counter that is never counted draws only the first of the 11 parade figures.
- `CometDebris_Draw` (while paused) never moves its pointer on, so it draws the first of the ten pieces ten times.
- `CometStage_Setup` fills four firework shells, but the array has three. The fourth lies over the visitors' records, which
  are filled right after it.

- `TsutomuStage_DrawWall` computes a vector from an entry past the end of its list of three and never uses it.
- `TsutomuDragon_Rise` copies the unset fourth half of a local vector into the dragon's place.
- `CometRunner_Perform` plays its sound at most 15 times, and then never again until the stage is set up anew.

## Errors this work found

The behaviour tests had passed because their states did not show the difference. They now use random sheet rows and
camera bytes.

- The fireflies and sparks read their CLUT from `80056074`; retail reads `80056070`, a different sheet row.
- `g_StageEventShotType` was declared at `8005FBA0`; it is at `8005FBA8`.
- `g_ShortyTunnelLightAlt` is an `s16`, not a byte. `g_ShortyFeverLift` and `g_ShortyPlatformMoving` are signed bytes.
- `ShortySprite_Draw` turns its sprite with `RotMatrixZ` (`80046E2C`), not `RotMatrixY`.
- A supposed variable `g_RenderSeed` was `g_SinTable[0xC00]`.
- TV studio: the people with pictures 4 and 5 are the ones who do NOT raise their arms, and the cone sorts a piece by the
  depths of its diagonal (one corner of each ring). The first C had both wrong.
- Four sizes in `retail_ledger.csv` covered only the first two instructions of the function.
