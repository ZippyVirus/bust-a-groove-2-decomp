# Byte-exact match of Title and Options (PROGRESS)

Result: 70 of 70 functions in `src/title_retail`, compiled with the retail compiler (PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`,
assembled through maspsx), give the retail bytes. Per function: `byte_match.csv`. The general method is in
`decomp/game_flow/PROGRESS.md`, "How it works"; the first list of patterns is in `decomp/character_select/PROGRESS.md`.

Terms: a *register* is one of the CPU's 32 fast storage cells; `s0`-`s8` keep their value across a call, so the compiler
gives them to variables that live long. When they run out, a variable is *spilled*: it lives on the stack. `lui` + `addiu`
build a 32-bit address in two halves. The instruction after a jump, its *delay slot*, runs before the jump takes effect.

## Patterns that turned near misses into exact matches

### An unsigned factor keeps a sum together

- In `Title_LogoDropUpdate` the row height `y + dy + (drop * 2 + 0x3F)` came out in another order (101 rows), because the
  compiler moved the constant into the first sum. With `drop * 2u + 0x3F` the inner sum is unsigned, the outer one is not,
  and the compiler leaves the brackets alone (0 rows).
- The Ghidra export of this routine has CE's logo height, 74. Retail's is 50. Score against the disc, not the export.

### Who gets which register

- **The name of a global can decide the registers.** `NameEntry_Update` differed in 4 rows: two address halves sat in each
  other's register. Renaming the variable at `8005E7B4` made it exact, with no other change. The compiler's search for
  repeated expressions keeps them in a hash table keyed by the symbol's name, so the name sets the order in which they are
  numbered, and the numbering breaks ties when registers are handed out. The variable is `g_GameState` here and
  `g_GlobalState` in the other components. This shows that the lost name was another one, not that it was `g_GameState`.
- **The same rule in `Logos_DrawOne`:** the frame counter at `8005E7C0` is `g_FlowSubStep` elsewhere. Under that name two addresses
  swap their registers (8 words); under 8 of 20 other names, `g_FlowTime` among them, they do not.
- **A pointer set before a loop is kept over it.** `Logos_Init` passes `&info` to one call behind a loading loop. Written in the
  call, the address is made there. With `info_at = info;` before the loop it gets `s2` and a saved register, as in retail.
- **One assignment per branch raises a variable's weight.** In `Ranking_DrawTable` retail keeps `light` in `s4` and spills
  `y`. The compiler ranks variables by how often they are used against how long they live. With `light = glow; light +=
  0x50;` written in each branch, `light` counts more uses, wins `s4`, and the compiler merges the equal code afterwards.
  Written once after the branches, the same work left it in `s5`.
- **`light = glow; light += 0x50;` is not `light = glow + 0x50;`** Two statements make `light` its own variable from the
  start; one statement first computes the sum in a temporary.
- **A copy of a parameter is a second variable.** `Ranking_DrawNumber` needed `s32 rest = value;`, with the loop dividing
  `rest`. That moved one load in the prologue (2 rows to 0).
- **A constant in a variable is loaded where retail loads it.** `Ranking_DrawText` was exact once the sprite size was
  `s32 w = 0x1A, h = 0xC;` with `u0` stored before `v0` (11 rows to 0). More than 1,200 orders of the stores with literal
  constants had not helped.
- **A function-scope variable set twice** (`int mode;`, `int palette;` in `options.c`) keeps its own register. In a block of
  its own the compiler sees one value and puts the constant in its place.

### Addresses and data

- **`extern` symbols, never casts of constant addresses.** Changing `include/bag2_options.h` from macros over numbers to
  `extern` variables was the largest step for the 11 options routines (0 exact before).
- **One struct where retail works from one base.** `g_Options` (`80191AB8`) is a struct because retail reaches its fields
  from one address; variables that get their own `lui` each are separate symbols.
- **`(&table[0])[i]` is not `table[i]`.** Both read the same element, but the first takes the table's address before the index
  and so swaps the two `lui` (`Logos_DrawOne`, 2 words to 0). `(&table[1])[i]` instead of `table[i + 1]` gives one moved base address.
- **`w * 3 << 6`, not `w * 192`,** keeps the factor with the strip's width (`STRIP_WORDS` in `movie_player.c`).
- **Parameter types come from the callee's prologue.** Colours are `u8`, sizes `int` or `s16`; a wrong width adds or removes
  a sign extension at every call.
- **A named partial sum keeps the grouping.** `top = g_RankingSlide + 0x42; y = i * 0x14 + top;` keeps retail's extra
  `addiu`; in one expression the compiler folds the constant into the loop counter's own walking value.
- **`y - (16 - x)` is not `y - 16 + x`:** the subtraction order survives into the instructions.
- **`&bank` of a local pointer** in `Ranking_LoadAssets`: a real local passed by address, not a slot of an array.

### Repeated code

- **Repeated code was a macro.** Sprite, menu-move and input blocks occur in full at each use, so they are macros
  (`SPRITE_ADD`, `MENU_MOVE`, `MENU_INPUT`); a helper function would leave a call that retail does not have.
- **Retail quirks stay.** Holding Left in the BGM test checks track 11 before track 6, the reverse of the pressed case.

### Order of independent stores

- **A run of stores can come out dealt into two rows.** In `Title_Init` 16 variables are set and then `g_GlobalState` is
  counted up. The scheduler (the compiler pass that reorders instructions) places the load of `g_GlobalState` in the
  middle, with some stores before it and the others after it. Each row keeps the order of the source, but neighbours in
  the source land in different rows. Reading the retail order as the source order gave 18 wrong rows, and random search
  from there stopped at 6. What worked: compile any order once, note which *positions* land in which row, put the retail
  rows back into those positions, and search from there (0 rows after 964 variants).
- **The order around a quad** in `Options_DrawScaled` is the one of `Title_DrawLogoWobble`: colours, texture corners,
  page, palette, then x and y corner by corner. Try a sister routine's order before searching.

### Addresses of packets

- **Link a second packet through the first one's pointer.** In `Options_DrawBlendRect` the draw-mode packet lies behind the
  rectangle. Retail builds its address from the rectangle's: `OT_LINK(ot, p + 1)`, not `OT_LINK(ot, mode)` (25 rows to 0).
- **The same link written in both branches** (`if (on_top == 0) OT_LINK(back, p) else OT_LINK(front, p)`) is merged by the
  compiler, and only its first instructions stay double. One link after choosing a table in a variable gives other code.

### Values read early

- **Sums taken before the first test.** `Options_SliderInput` reads both pads for both directions into four variables first.
- **A 1 that is already in a register.** `Options_PopupOnOff` sets `on = 1` before the button test. Literal ones are loaded at
  each use (19 rows to 0).
- **A retry with `goto` loads its constant at every turn;** a `do ... while` keeps it in a register (`Movie_Start`).
- **A loop that clears bytes runs backwards.** `for (i = 0; i < 20; i++) row[i] = 0;` counts down from 19 in the binary, so a
  descending loop in the listing can be an ascending one in the source.

## How a function was matched

1. Compile it and list the retail and built instructions side by side.
2. Compare the operations without the registers first. If they agree, only the register choice is wrong: change variables,
   not logic. If they differ, look for a temporary, a type or a statement order that explains the first difference.
3. Write each idea as a variant and score all of them at once; keep one only if fewer rows differ.
4. Run the behaviour test again (`ranking_diff.py`, `overlay_diff.py title`), since equal bytes and equal behaviour are
   separate claims in this repository.
