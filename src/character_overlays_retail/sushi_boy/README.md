# Sushi Boy (character 13)

All of Sushi Boy's overlay: 49 routines (17,964 bytes), its data block and its variables. All 49 give retail's exact bytes
with the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `sushi_boy.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; 39 of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 121 child 1 (P1, loaded at `801CC510`) and row 122 child 0 (P2, `801D3B64`). The second
costume's files (rows 193 and 194) hold the same bytes.

## The attack: Comet's cage

His 34 routines of the attack are Comet's, word for word, and so are the two that draw pictures in the stage and the two that
find the dancers. They are in `../shared/`; `../comet/README.md` tells what happens. Only these things are his own:

- the two sounds (`0x1D02`, `0x1D03`),
- the texture, number 1 of his records (Comet's is number 2 of hers),
- the node the sparkles come from: the one his second hand shows.

Even the numbers in the data block are hers.

## The rest

- **The glow.** A red picture of 32 x 32 texels hangs over him and pulses: its brightness is half a sine wave, 0 to 128 and
  back in about 85 frames. It is there only while he is shown.
- **Its trail.** Six more of the same picture follow. They are a chain: each one goes to where the one before it was a frame
  ago, so the trail is the glow's path of the last frames. The UFO of Capoeira moves its beam the same way.
- **A palette that cycles.** Every 32 frames of the match another of eight palettes is copied over his first one, so those
  colours change all the time. What is painted with them was not looked at.
- **Hands:** the events 1 and 2301 choose between two shapes for one hand, 4 and 2300 for the other.
- **Face:** 101..103 show one of three shapes of the eyes, 201 and 202 one of two of the mouth. The mouth changes every 120
  frames. A blink starts by chance, 1 in 256 for each frame; it is Columbo's (`../shared/blink_plain.c`).

## Worth knowing

- **Body parts are listed by node.** `SushiBoy_NodeMap` fills `part[]` in the order of the nodes (5, 6, 7, 8, 12, ...), not of
  the parts. In the order of the parts 31 of its 58 words differ.
- **The palette's number is compared as a byte** with an `int`: a number above 255 would be copied again in every call. No
  caller passes one.
- **Left over:** one word of the data block (`sushi_boy_unused`) belongs to no routine, as in Comet's.

What it looks like was read from the code only.
