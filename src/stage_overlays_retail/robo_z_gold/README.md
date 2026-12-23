# Robo-Z Gold's stage (stage kind 11): retail overlay reconstruction, partial

BUST2.BIN entry 241 item 0, 46,100 bytes at 801DB1B8 (sha1 `9dbf7b82008579bfc033d4bb766d256279dfb9aa`). Seven routines
so far, 6,640 bytes of code; the rest of the overlay is not reconstructed.

| Routine | Address | File | CC1PSX 2.95.2 -O2 -G0 |
| --- | --- | --- | --- |
| GiantFootsteps_Update | 801E5570 | `giant_footsteps.c` | exact, 151 words |
| DustRings_Reset | 801E57CC | `giant_footsteps.c` | exact, 9 words |
| DustRing_Spawn | 801E57F0 | `giant_footsteps.c` | exact, 190 words |
| DustRings_Update | 801E5AE8 | `giant_footsteps.c` | NONMATCHING, 99 of 101 words |
| DustRing_Draw | 801E5C7C | `giant_footsteps.c` | exact, 245 words |
| Scenery_Draw | 801DE26C | `scenery.c` | NONMATCHING, written for behaviour |
| GroundGrids_Update | 801DF2E4 | `scenery.c` | NONMATCHING, written for behaviour |

Each routine was run beside the untouched retail bytes on 200 generated states with equal memory, events and rand()
calls (BAG2CE's `tools/test_giant_footsteps_decomp.py`, GCC 12 build). The harness stays in the BAG2CE repository for
now. The overlay has no splat config yet, so `bag2_decomp.py` does not build it and the progress table does not count it.

## What it does, in plain words

The full-size dancer's feet send a stomp event when they touch the ground and raise rings of dust: a pool of 15 rings,
each a short cone of 8 see-through quads that swells, fades and widens over half a sine wave.

`Scenery_Draw` draws the lines, rails, boards and lights around the dancers. `GroundGrids_Update` draws six coloured
grids and runs a ripple over one of them: each inner point moves towards the mean of its eight neighbours.
