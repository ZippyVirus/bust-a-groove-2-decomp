# Character overlays: progress and source patterns

Byte match: 416 of 416 functions (`byte_match.csv`, `python tools/overlay_score.py character_overlays`).

No function is open.

## How C becomes these bytes

A compiler turns C into instructions in steps: it builds expressions, removes repeated ones, moves constant work out
of loops, chooses registers, and reorders instructions so that the processor does not wait. Two C texts with the same
meaning can differ in any of these steps. To match retail, find the text that leads each step to the same choice.
Each pattern below was confirmed by at least one function that became exact.

### Data declarations

- **Neighbouring bytes can be separate variables.** Retail loads the upper half of the address (`lui`) again for each
  one. For an array the compiler loads it once and uses offsets. Seen in the node numbers of Shorty, Heat, Strike,
  Kelly and Comet, and in the "frame shown" bytes of every event handler.
- **A record often is an element of an array.** `CharTexSlots` points at arrays of 0x30-byte records: offset 0x3E is
  `tex[1].u` and 0x6E is `tex[2].u`. Shorty's loop reads `tex[i].u` for even `i`, past the three records from `i = 4` on.
- **Use the real struct instead of a cast.** `a->remap[i]` adds the base first (`addu v0,s0,v0`), and
  `((u8 *)a + 0x7EA)[i]` adds it last. `g_MatchSide[side].flags` keeps the offset in the load, and pointer arithmetic
  moves it into the address.
- **PsyQ's `ApplyMatrixSV` returns `SVECTOR *`.** A returned value occupies `$v0`, so the next temporary goes to
  `$v1`. Declared `void`, the registers of the following lines swap.

### Statements

- **Fill a `RECT` in the order x, y, w, h.** Every VRAM copy matched that way.
- **Code repeated in retail is a macro, not a function.** The face-cell copies stand in full in every `case`. Two
  blocks that end alike are merged from the end backwards ("cross-jumping"), so the shared tail appears once.
- **`case` blocks keep the source order.** Their addresses give it. The reset (`case 0`) comes last.
- **The compare tree of a `switch` shows the number of cases.** The compiler tests the middle case first and halves
  the rest. Strike's root is one place further on than its visible cases explain, so it had codes that do nothing.
  Cases with equal bodies count separately when each has its own copy.
- **`x == 1 || x == 2`** becomes `x - 1 < 2` unsigned (`addiu -1; sltiu 2`).
- **`a = b = value`** stores into `b` first, then into `a`. `old == g_X` and `g_X == old` give different operand orders.
- **`(v -= step) <= 0`** tests the value just computed. As two statements, the later test of the same variable was
  folded into the branch.
- **An empty `do { } while (0)`** makes no instruction, but the scheduler does not move code across it. `Pander_DrawGlow`
  needs one. The original probably had a debug macro there.
- **PsyQ's `addPrim`** matches with its bit-field struct (`addr:24, len:8`), and not with hand-written masks.

### Variables and registers

- **A variable used in one block gets its register early; one set in several blocks waits for the global step.** In
  `Hiro_SmokeAnimate` each arm needs its own `int u` and `int f`. In `ChichiSally_DrawLight` it is the reverse: `size`
  has to be built up in one variable over several statements.
- **The type of a temporary shows as shifts.** An `s16` variable costs `sll 16; sra 16`. No shifts means that the
  expression was written in place. `(s16)(h >> 2)` becomes `lhu; sll 16; sra 18`.
- **Reading a global directly or through a pointer matters.** The compiler joins repeated addresses inside a
  straight run of code and forgets them at a join. A pointer variable stays. `Pander_DrawRing` uses both.
- **Loops:** `for (i = 0; i < 8; i++)` counts down in the output when `i` is not used in the body.
  `d = &array[i]` at the top of the body gives one moving pointer.
- **Constants:** `(h << 1) / 14` divides by 14, while `h * 2 / 14` is reduced to `h / 7`. `/ 14` is a multiplication
  by 0x92492493. `(sin * 0x80) >> 12` is not `sin >> 5`: the first loads a signed halfword and shifts it by 5.

### From Strike, the first whole character

- **Locals lie on the stack in the order they are declared.** The offsets from `sp` in the listing give that order, which
  also decides what an array read past its end finds.
- **The primitive pointer:** `poly = (*(POLY_FT4 **)&g_PrimNext)++`. Reading and adding in two statements costs a register.
- **PsyQ's macros, in the order the stores show:** `setRGB0`, `setUV4`, `setXY4`, then `addPrim`.
- **No counter beside a counter.** A value that grows by 12 for each ring is `ring * 12` in the source; the compiler makes
  the second counter itself. A hand-written one gives other registers.
- **`for (s = array, i = 0; ...)`:** the order in the loop's head is the order of the two instructions.
- **A sign as 0 or 1:** `(x - 3) >> 15 & 1` for a halfword. `n += (over = (u32)(a - b) >> 31)`, tested in the next line,
  matched where `over = a - b < 0; n += over;` and some 50 other spellings stopped at 104 of 128 words.
- **`SVECTOR *p = v` beside uses of `v[0]`** keeps the array's address in a register over the calls.
- **The same assignment in both branches** stays twice in the source; the compiler merges the ends itself.

### From Columbo

- **Variables that retail reaches from one base address are one struct.** Thirteen loose variables of the falling prop gave
  8 of 57 words in one routine; as one `Prop` they matched at once. The other way round too: three bytes that each have
  their own `lui` are three variables (the blink).
- **The address of a global is loaded before the first `if`:** the source has `Prop *p = &prop;`. In one routine both forms
  can stand side by side: what goes through `p` keeps one register, and `prop.height` is addressed again after a join.
- **Store a divisor first.** `half = timer >> 1; p->angle = 0; p->step = 0x400 / half;` puts the store between the division
  and its result. With the shift inside the division the store moves away.
- **Three equal stores through `address + 0x30` and its own `lui`** are an inline function with a pointer argument
  (`SetVector(&prop.scale, s, s, s)`).
- **Look where the branches go, not only at the instructions.** A comparison that ignores branch targets showed two equal
  endings as one. The first test of an `if` went to the second ending, so the tests were nested, each with its own `else`.
- **Number the map in order.** `channel[0] = 0; channel[1] = 1; ...` in plain order gives the mixed order that retail shows:
  the scheduler writes constants that are used once first.

### From Shorty

- **No local copy of a global.** `Shorty_DrawDrops` stood at 263 of 277 words through 200 spellings with `t = drop_angle;`.
  With `drop_angle` written out at each use, every register behind it was right at once.
- **`x << 1` and `x * 2` differ** for a halfword that is then cut to 16 bits: `<< 1` gives two shifts (1, then 16), `* 2` gives
  one by 17.
- **The names of globals change registers.** The compiler keeps the addresses it moves to the top of a routine in a table that
  is ordered by a hash of their names. The last 6 words of `Shorty_DrawDrops` came with `attack_actors` for `attack_actor`. So
  when only such addresses have each other's registers, try other names before other code. Many names fit; a match does not
  show that a name is retail's.
- **A load used too early is a macro in assembly.** The identity matrix is copied with `lw; sw` of the same register side by
  side, which stores the old value. No compiler writes that (`COPY_ROTATION`).
- **The type of a global shows in a comparison.** `g_GameType == 4` needed `s16` (`lh`), and no other routine objected.
- **`*= -1`** for a change of sign, where `= -x` gives other registers.
- **A matrix for each block.** Blocks that each declare their own `MATRIX` get separate places on the stack; that gave the frame
  of `Shorty_HairSpring`.
- **Assembly routines through the same build:** all on one line, with `;`, beginning with a directive. The step after the
  compiler adds a `nop` behind a load where it thinks one is needed, and it leaves such a line alone.

### From Capoeira

- **A pointer tested in the table, then loaded into a variable:** `if (table[i] != 0) { c = table[i]; ... }` loads into one
  register and copies it to another (`lw v1; beq v1; move a2,v1`). `c = table[i]; if (c != 0)` has no copy, and
  `if ((c = table[i]) != 0)` has none either.
- **A call's result that goes into a global of another width:** `g_short = f();` works out the global's address before the
  call and keeps it in a saved register. `slot = f(); g_short = slot;` works it out after the call.
- **Two packets in a row:** `p = (*(POLY_GT3 **)&g_PrimNext)++; mode = (*(DR_TPAGE **)&g_PrimNext)++;` leaves one store; the
  compiler drops the first one.
- **`(x << 4) / 8` stays a shift and a division;** `x * 16 / 8` becomes `x * 2`.
- **A colour worked out inside the assignment,** `p->r1 = 255 - i * 25`, is byte arithmetic (`nor`). A variable for it costs a
  register or an `andi 0xff`.
- **A value used on both sides of stores to memory** is read again unless it is in a variable: `z = depth[1] = f();`, then `z`.

### From Chichi and Sally

- **A routine that takes a value in `$v0` and calls itself** is a GNU C nested function. Written that way, with the work areas as
  locals of the outer routine, both walks were exact at the first try.
- **The order of two pointers at the top of a routine** decides which address is worked out first: `Node *n` before `Head *h`
  in `ChichiSally_HeadEvent`, the other way round in `ChichiSally_HeadUpdate`.
- **A stack frame that nothing uses** is a local that only other characters' version of the routine needs (`RECT` in the event
  handler).
- **The same for a `case 0` that does nothing:** it changes the compare tree.
- **One shared routine, two orders of the same two stores.** The original text was not quite the same in both characters. A macro
  in each header holds the difference.

### From Comet

- **Score P2 too.** P1 was exact in all 49 routines while P2 missed words in five. P2's code starts from its own row of the
  texture table and uses P1's offsets, so each side's source named an array of its own. `table[P2][2]` puts the row into the
  offset instead.
- **`lw 8(base + i * 4)`** is an array inside a struct, `who.target[i]`. `who[2 + i]` adds the 2 to `i` first.
- **Loops that walk a pointer and fetch the next element:** `for (b = first, t = x[0], i = 0; i < 2; i++, t = x[i], b++)`. With
  `b++` before `t = x[i]` the test at the end gets the other register. Both orders occur in one attack.
- **All fields at a distance from one in the middle** (`-8(s0)`, `0(s0)`, `8(s0)`): a pointer to that field is a variable,
  `SVECTOR *speed = &b->speed;`. A scale that is reached through `address + 0x1504` is the same: `VECTOR *size = &t->scale_c;`.
- **A difference used twice stays an expression.** `time - start` in both places was exact after some 5,000 other spellings of
  `GlowDraw` with a variable for it were not. The compiler makes the common part itself and gives it another register.
- **`a[0] = a[1] = b[0] = b[1] = 0` in one statement** works out the addresses from the last to the first.
- **The same tail in both branches, again:** `NodeMap` keeps small constants in registers over the join only if the last four
  assignments stand in both branches.
- **A branch that the compiler moved to the end** comes back when the source has the test the other way round:
  `if (x == 2) { ...; return 2; } ...; return 0;`.
- **A walk past the end of an array is undefined C.** Retail's loops read `target[2]`. GCC 12 then drops the loop's test, and only
  the unit showed it. Declare what is read.

### From Sushi Boy

- **Body parts in the order of the nodes.** `NodeMap` matched with `part[9] = 5; part[10] = 6; ...; part[4] = 12;`, the values
  rising. In the order of the index 27 of 58 words were right. So a map has two natural orders; try both.
- **Look for the same job elsewhere first.** The trail is set up like the chain of Capoeira's beam. Her spelling
  (`p->leader = i == 0 ? 0 : p - 1;`, an `s16` counter, `p++` at the end of the body) was exact at once; `if` and `else` with
  an `int` counter gave 11 of 65 words.
- **Where the pointer is set counts.** `p = array;` after the calls is exact. In the head of the loop, `for (i = 0, p = array;
  ...; i++, p++)`, three words have another order.

### From Hustle Kong

- **PsyQ's macros read like the original.** `setVector(&array[i], x, y, z)` repeats the pointer in each store. The compiler then
  works out the array's address before the index. With a variable for the pointer the two stand the other way round.
- **A vector that starts with a value leaves a copy on the stack:** `DVECTOR round = { a, b };` builds the struct in a place of its
  own and copies it over (`lwl`/`lwr`/`swl`/`swr`). Sign of it: that place lies between `round` and the variable declared
  next. Several hundred spellings with a second variable and `round = step;` kept 14 of 126 words wrong.
- **A pointer to a local array, set late** (`at = screen;` just before the call), and used for everything after it, gave the whole
  rest of `CardDraw` at once.
- **A block with its own pointer for each corner:** one variable for all four gives other registers. So it was a macro.
- **`x *= -1` is not `x = -x`** for a 16-bit field: only the first gives retail's words in `CardMove`.
- **A constant that is put together in a variable** (`mode = 0xE1000600; mode |= n << 5;`) keeps the order of the two halves.
- **Body parts in the order of writing, a third kind:** `9, 8, 7, 12, 13, 10, 11` at the end of `NodeMap`. Retail's stores show it.

### From Hiro

- **A variable set at the top, or only where it is used.** `Node *prop = PROP_NODES;` as the first line loads the pointer before
  the first test. Retail loads it behind `if (g_GameType != 5)`, so the assignment stands inside the block.
- **Three equal fields from one variable.** `s = ...; if (...) s = ...; size.vx = size.vy = size.vz = s;` was exact. With `size.vx`
  itself as the variable every line stores to the stack: 124 instructions instead of 102.
- **No mask that the value does not need.** The card's picture is 0 or 1, and its place in the texture is `picture * 128`, not
  `(picture & 1) << 7`. Two characters can spell the same step differently, so the header has it as a macro.
- **Brackets in a sum count:** `clut + (picture * 192 + 64)` adds the 64 first.

### From McLoad

- **The order of statements can be searched.** `RingsUpdate`, `NodeMap` and part of `PropsUpdate` had the right instructions in the wrong
  order. A script moved one line at a time and scored each text (0.3 s). One moved line settled `NodeMap` (`head` before `hand_a`).
  First get the number of instructions right, since no order repairs a wrong expression.
- **`* 0x800 >> 12` once more.** In `RingsUpdate` and `SparkleScatter` the product with a power of two stays in the source, as in
  `(sin * 0x80) >> 12` above. With the short form 5,000 orders of the statements gave 47 of 102 words at most.
- **`x + (r % 800 - 400)`**, with the brackets, is another order of adding than `x - 400 + r % 800`.
- **`SVECTOR v = {0, 0, 0, 0};` is a call of `memset`** in retail. In an inner block its address is still worked out at the start of the
  routine. GCC 12 writes the zeros in place, so the unit lets `memset` work without comparing the call (`'_memset'`).
- **`vx = props[0].vx = expr;`** keeps the value in a register besides the store; two statements read it back.
- **One variable for one meaning.** `wait`, `flight = frames - wait` and `circle = wait - 2` gave the last three registers of `Retarget`.
  With `circle` used for both values they were wrong. In the same way each dancer has its own `head`.
- **Copies of the `s16` parameters** (`s16 x = from_x, dx = to_x - x, ...`) put the sign extension where retail has it, in `LineStep`.

### From Kelly

- **Look in `shared/` by shape, not by name.** `Blink` was written again here before the test showed that `shared/blink.c` is it, word for
  word. `test_a_routine_that_two_characters_have_is_written_once` finds that before any work: give it the offsets first.
- **A value that nobody reads leaves a trace.** `Kelly_PropsUpdate` stood at 392 of 396 words, and only the register of two address
  loads was wrong. `Actor *target = g_DancerObjects[a->side ^ 1][0];` at the top, read again in the loop, settled it. The load itself
  is deleted, but by then its address had been moved to the top of the routine, and that changes which registers are free.
- **The compiler tells why.** `-da` makes CC1PSX write a file after each of its steps. `.gcse` shows which addresses it moved to the
  top, `.lreg` and `.greg` which value lives in one block only and which got no register. That found the line above in one
  try, where guessing at the text had found nothing.
- **Another way to take a packet:** `next = g_PrimNext; mode = (DR_TPAGE *)next; next += sizeof(DR_TPAGE); g_PrimNext = next;` was exact in
  `Kelly_RibbonDraw`, where `(*(DR_TPAGE **)&g_PrimNext)++` and two statements without `next` were not.
- **Look for the original in the executable.** Her `Pose` and `PoseNodes` are the executable's `Pose_RootTree` and `Pose_NodeTree` with a
  counter and four calls more. Written from those two exact texts, both were exact at the first try.

### The last two

- **`Hiro_PropEvent`** has the same copy macro in assembly as Shorty's hair, now in `shared/copy_rotation.h`. Retail has a `nop`
  before it, because the pointer was loaded just before. The step after the compiler adds one only if the macro's first load
  is a line of its own.
- **`Comet_Setup`** stood at 481 of 491 words through about 230 orders of its statements. Other names for its 13 node numbers
  settled it: of 96 ways to name them, 10 give retail's bytes.

### Byte-exact is not enough by itself

`ChichiSally_DrawLight` with a `short` parameter was byte-exact and still failed its behaviour test. The original
compiler extends the sign inside the function. The compiler of the test (GCC 12) expects the caller to have done it. The
source therefore takes an `int` and copies it into an `s16`: the same bytes, and correct with both compilers. Run the
behaviour units after every change, exact or not.

`Pander_DrawGlow` tests a local variable that is never set, so retail sees whatever the caller left in `$v1`. The
original compiler reproduces that from plain C. The behaviour build reads the register explicitly (`__GNUC__ > 2`).
