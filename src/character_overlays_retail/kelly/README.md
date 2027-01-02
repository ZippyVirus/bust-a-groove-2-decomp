# Kelly (character 4)

All of Kelly's overlay: 42 routines (21,260 bytes), its data block and its variables. All 42 give retail's exact bytes with the
retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `kelly.h` | types, variables and routines, each with its offset in the overlay, and the names the shared files ask for |
| `overlay.c` | the routines, 20 of them from `../shared/`. Her own are in retail's order; `props.c` and `chain_follow.c` stand together where retail has them in between |
| `data.c` | the module number and the data block |
| `sqrt_table.c` | the table of 1 / square root for the hair |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 97 child 1 (P1, loaded at `801CC510`) and row 98 child 0 (P2, `801D3B64`). The second costume's
files hold the same bytes.

## The attack: McLoad's seven props

It is described in `../mcload/README.md`, and most of it is in `../shared/props.c`. What is different:

| | Kelly | McLoad |
|---|---|---|
| First sound | after 5/6 of the props' wait | when the first prop sets off |
| The three sounds | 0, 20 and 40 frames after that | 0, 35 and 55 frames |
| A sparkle | one picture, 48 to 95 in size by chance | several pictures |
| A counter starts the props | 500 over the head of the one who countered | 100 over it |
| The sparks of a hit | drawn | started, but never drawn |

## The hair

Four nodes hang one from another behind her head. The executable does not pose her itself: it calls `Pose`, which does the same as
its own routine, and also works out each hair node right after the node is posed. So the next one hangs from the new place.
For one node:

1. **Where the tip was** in the frame before is remembered, in the stage's space (`kelly_hair_tip`).
2. **Wind** moves it, if the stage has any: between half and all of the wind, up and down once in 32 frames.
3. **The floor** stops it at height 0.
4. **Her body** stops it. Behind her neck, her back and her hips there is an invisible wall, 85 or 128 units behind the node. A tip
   on the wrong side of it is moved back onto it.
5. **The node turns** so that its own "up" points from the tip to its place. 32 units more up stand for the hair's weight. A part of the
   direction of the node before it is added: 1/4, 1/8, 1/12 and 1/16 for the four nodes. So the hair is stiffest at the head.
6. **The matrix is put right:** its axes get the length 1.0 again and stand at right angles (`../shared/matrix_normal.c`).
7. **The new tip** is 196 units down the node from there, and is kept for the next frame.

There is no speed anywhere. The hair swings only because each node aims at an old place.

## The ribbon

Only in the first costume. Event 1410 starts it and 1411 ends it. It hangs from the second hand, as eight lines, each with two ends.
In each frame the first line goes to the hand, and each other one to where the line before it was. So the ribbon shows where
the hand was in the last eight frames. Between two lines there is a red quad, added to what is behind it. The red goes down by 32
for each line: 224, 192, ... 32.

## The rest

- **Hands:** events 1, 2, 3, 1400 and 1401 give the first hand another shape, 4 to 6 the second one.
- **Eyes:** 101..103 show one of three pictures of the first eye, 104..106 of the second: open, half shut, shut. A blink of both starts
  by chance, 1 in 256 for each frame, and keeps them shut for 6 frames. Events 303 and 304 are a wink, which keeps one eye shut for 24 frames.
- **Mouth:** it changes between two pictures every 120 frames.
- **Pad:** 901..903 are the events that shake the pad of a player in a match.

## Worth knowing

- **The ribbon starts black at the hand.** Its first line has red 256, which does not fit in a colour's byte and becomes 0. So the
  first quad goes from black to 224, and only then does the red fade.
- **`PropsUpdate` reads the opponent before its loop and does not use it.** The load is gone from the code, but the choice of
  registers still shows it.
- **`VecNormalize` can read outside its table:** for a vector of length 0 it takes the number 128 bytes in front of it. The test needs the
  table at retail's address for that reason.
- **`SparksClear` clears the first spark ten times,** as McLoad's does. Here the sparks are drawn, so the other nine can go on from
  an attack before.

What it looks like was read from the code only.
