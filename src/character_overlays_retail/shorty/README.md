# Shorty (character 5)

All of Shorty's overlay: 32 routines (17,620 bytes), her data block and her variables. All 32 give retail's exact bytes with
the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `shorty.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; eleven of them come from `../shared/` |
| `data.c` | the module number, the table of square roots and the data block |
| `commands.inc` | her button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 105 child 1 (P1, loaded at `801CC510`) and row 106 child 0 (P2, `801D3B64`). The second
costume's files (rows 177 and 178) hold the same bytes.

## What she does

**Something falls on the opponent,** as in Columbo's attack; the hit, the counter and the squash are his routines. What falls is
the third model of her package, seven nodes, and eight small pictures stand round it in a circle.

1. **It hangs high above the target,** falls faster and faster and whistles half-way down (sound 0x150A).
2. **It lands:** wide and flat once, then it hops, then it wobbles twice, the second time half as much or less. Its parts swell
   by numbers of their own (`shorty_part_width`).
3. **The eight pictures** go up and down once and swing to one side and to the other, each by a size drawn at random.

**Columbo starts on her hand.** He is her companion, a dancer of his own, but hidden at first: her model has a picture of him on
the hand. Event 1500 of her clip lets him go. He appears at the hand, jumps outwards in 64 frames (P1's to one side, P2's to the
other) and lands on the floor with sound 0x1509. In the second costume he turns round as he jumps.

**Her hair** hangs from two nodes. After the main program has posed her, each node is turned so that it points at a tip, and the
tip is late:

- Each frame the tip's speed grows by 1/32 of the way to where it would hang stiffly. The speed is at most 32 units, and the tip
  never goes below the floor.
- Wind from the stage pushes the strands, stronger and weaker in turn.
- When her head turns by 100 of 4096 or more in a frame, a counter goes up, to 10 at most. From 5 on the hair leans out by
  (counter - 4)^2 / 128 of the head's z axis.
- The turned node is no longer a clean rotation, so its three axes are made perpendicular and 4096 long again.

**Her eyes** blink in 1 of 256 frames, unless event 302 forbids it; events 303 and 304 shut one eye for longer. Columbo's eye
blinks by itself. A fourth picture changes every two seconds (120 frames).

## Worth knowing

- **Six of the routines in `../shared/` are in Columbo's overlay as well,** and two of those, `GetActors` and `SwapActors`, in
  that of every attack that can be countered. `sprite_turned.c` is in Comet's and Sushi Boy's overlays too.
- **Two routines are assembly in retail as well:** `MatrixNormal` and `VecNormalize` (`../shared/matrix_normal.c`) work on the
  graphics coprocessor by hand and hand a vector over in registers that C does not use for that.
- **A read past the end:** `Shorty_DrawDrops` takes `tex[i].u` for the even pictures, and there are three records. From `i = 4`
  on it reads the memory behind them.
- **Stage 11** has a size of its own: a fixed scale of 600 for the dancer on the stage's side, and 1/14 for the other.
