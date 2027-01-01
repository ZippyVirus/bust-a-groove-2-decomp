# Chichi and Sally (character 14)

All of their overlay: 36 routines (13,488 bytes), its data block and its variables. All 36 give retail's exact bytes with
the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `chichi_sally.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; the first 18 come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | their button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 111 child 1 (P1, loaded at `801CC510`) and row 112 child 0 (P2, `801D3B64`). The second
costume's files (rows 183 and 184) hold the same bytes.

## What they do

They are two dancers with one id. Chichi is the side's dancer, Sally the companion.

**Their attack is Capoeira's flying saucer** (`../shared/ufo.c`): it circles in, lowers a beam, shrinks a target that was hit,
and flies off while the target grows back. `../capoeira/README.md` describes it step by step. Their own are the sounds
(0x1E09, 0x1E0A) and the beam's texture.

**Their heads move.** Node 4 of each (the head, *Likely*) is drawn only while a motion runs. An event of a clip starts one, and it
repeats until the event that ends it:

| Event, Chichi | Event, Sally | Motion |
|---|---|---|
| 2400, 2401 | 2410, 2411 | grows from nothing to full size and back, half a turn of a sine |
| 2402, 2403 | 2412, 2413 | the same, to twice the size |
| 2404 | 2414 | grows, then stays at full size |
| 2405, 2406 | 2415, 2416 | as the first |
| 2407 | 2417 | the motion that runs goes on to the end of this round, then stops |

Only the height and depth of the node change. An odd number is twice as fast as an even one: 64 frames instead of 128.

**A light on each head** is on for 16 frames of every 128. When it changes, the routine copies another row into the texture's
palette. A sprite of 32 x 32 fades in and out at that place, 8 steps of 128 in each frame.

**The model is drawn here,** by two routines that are the same. The executable calls one in one place and the other in another.
Each walks over the tree of nodes and draws the fifth one it comes to 16 steps nearer to the viewer.

## Worth knowing

- **The walk is a function inside a function,** an extension of the GNU compiler. It uses the outer routine's variables, among
  them 86,080 bytes of work space on the stack, through a pointer that the compiler passes in `$v0`.
- **The shared attack differs in one place:** the two stores that set a grown target's width and height to 1.0 stand the other
  way round than in Capoeira's overlay (`SET_WHOLE`).
- **Left over:** they never blink. The blink is counted and its events (101 to 106) are sent, but their event handler does not
  know those numbers. The head's routine also turns the node for codes 2504..2506 and 2514..2516, which no event has.

What it looks like was read from the code only.
