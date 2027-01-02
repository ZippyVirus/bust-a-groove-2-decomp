# Robo-Z Gold's stage (stage kind 11): retail overlay reconstruction, partial

BUST2.BIN entry 241 item 0, 46,100 bytes at 801DB1B8 (sha1 `9dbf7b82008579bfc033d4bb766d256279dfb9aa`). 45 routines
so far; the rest of the overlay is not reconstructed.

| Routine | Address | File | CC1PSX 2.95.2 -O2 -G0 |
| --- | --- | --- | --- |
| GiantFootsteps_Update | 801E5570 | `giant_footsteps.c` | exact, 151 words |
| DustRings_Reset | 801E57CC | `giant_footsteps.c` | exact, 9 words |
| DustRing_Spawn | 801E57F0 | `giant_footsteps.c` | exact, 190 words |
| DustRings_Update | 801E5AE8 | `giant_footsteps.c` | NONMATCHING, 99 of 101 words |
| DustRing_Draw | 801E5C7C | `giant_footsteps.c` | exact, 245 words |
| Scenery_Draw | 801DE26C | `scenery.c` | NONMATCHING, written for behaviour |
| GroundGrids_Update | 801DF2E4 | `scenery.c` | NONMATCHING, written for behaviour |
| Stage11_Setup | 801DB290 | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_Place | 801DB7CC | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_PostDrawBody | 801DBD18 | `helicopter.c` | exact |
| Heli_Reset | 801DC0E4 | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_HeliUpdate | 801DC22C | `helicopter.c` | NONMATCHING, written for behaviour |
| AttackSmoke_Spawn | 801DD430 | `helicopter.c` | NONMATCHING, written for behaviour |
| AttackSmoke_Draw | 801DD534 | `helicopter.c` | NONMATCHING, written for behaviour |
| Heli_Approach | 801DDA4C | `helicopter.c` | NONMATCHING, written for behaviour |
| Heli_FaceCamera | 801DFD84 | `helicopter.c` | NONMATCHING, written for behaviour |
| Heli_ScrollTextures | 801E1790 | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_SetLightPreset | 801E3A5C | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_AttackStart | 801E3C1C | `helicopter.c` | exact |
| Stage11_AttackStep | 801E3C78 | `helicopter.c` | NONMATCHING, written for behaviour |
| EngineSmoke_Reset | 801E3F20 | `helicopter.c` | NONMATCHING, written for behaviour |
| EngineSmoke_Spawn | 801E4008 | `helicopter.c` | NONMATCHING, written for behaviour |
| EngineSmoke_Draw | 801E40D8 | `helicopter.c` | NONMATCHING, written for behaviour |
| Path_Follow | 801E428C | `helicopter.c` | NONMATCHING, written for behaviour |
| Path_ReadKey | 801E4450 | `helicopter.c` | exact |
| Stage11_UpdateCallback | 801E6050 | `helicopter.c` | exact |
| Stage11_PreDrawCallback | 801E6070 | `helicopter.c` | NONMATCHING, written for behaviour |
| Stage11_PostDrawCallback | 801E6098 | `helicopter.c` | exact |
| Stage11_InitCallback | 801E612C | `helicopter.c` | exact |
| HoverCraft_Update | 801DBEE0 | `movers.c` | exact |
| MissileShips_Update | 801DCBA8 | `movers.c` | exact |
| Missiles_Update | 801DD1E8 | `movers.c` | NONMATCHING, 26 of 123 words, written for behaviour |
| MissileSmoke_Draw | 801DD838 | `movers.c` | NONMATCHING, 3 of 133 words, written for behaviour |
| Launch_Update | 801E06AC | `movers.c` | NONMATCHING, 3 of 350 words, written for behaviour |
| Runner_Start | 801E1078 | `movers.c` | exact |
| Runners_Update | 801E10D8 | `movers.c` | NONMATCHING, 4 of 259 words, written for behaviour |
| LightRings_Update | 801E1D44 | `movers.c` | exact |
| SceneryLights_Draw | 801E229C | `movers.c` | NONMATCHING, 5 of 184 words, written for behaviour |
| SearchBeams_Update | 801E2730 | `movers.c` | exact |
| Cars_Update | 801E319C | `movers.c` | exact |
| SirenCar_Update | 801E3408 | `movers.c` | NONMATCHING, 12 of 405 words, written for behaviour |
| Debris_Update | 801E45E8 | `movers.c` | NONMATCHING, 54 of 116 words, written for behaviour |
| DebrisFires_Update | 801E4A94 | `movers.c` | exact |
| Planes_Update | 801E4FD8 | `movers.c` | NONMATCHING, 29 of 210 words, written for behaviour |
| PlaneSmoke_Draw | 801E5404 | `movers.c` | exact |

Each routine was run beside the untouched retail bytes on 200 generated states with equal memory, events and rand()
calls (BAG2CE's `tools/test_giant_footsteps_decomp.py`, GCC 12 build). The harness stays in the BAG2CE repository for
now. The overlay has no splat config yet, so `bag2_decomp.py` does not build it and the progress table does not count it.

## What it does, in plain words

The full-size dancer's feet send a stomp event when they touch the ground and raise rings of dust: a pool of 15 rings,
each a short cone of 8 see-through quads that swells, fades and widens over half a sine wave.

`Scenery_Draw` draws the lines, rails, boards and lights around the dancers. `GroundGrids_Update` draws six coloured
grids and runs a ripple over one of them: each inner point moves towards the mean of its eight neighbours.

`helicopter.c` seats the two dancers. One side is a full-size giant in the sea; the other is 1/14 size on a helicopter
that hovers beside him, flies a camera path during its rider's solo or Fever, and is thrown about by attacks. 21 of its
22 routines were run beside the retail bytes on 60 generated states each (BAG2CE's
`tools/test_stage11_helicopter_decomp.py`); `Stage11_PreDrawCallback` is two calls and was only read. 801E1864 (320
bytes) and 801E60B8 (116 bytes) are never called.

`movers.c` holds what moves by itself: runners and cars in the street, the siren car, hovering craft, the ships that fire two missiles,
the launch that breaks the ground open, debris, planes, beams and lights. Each routine was run beside the retail bytes on 300 generated
states (BAG2CE's `tools/test_stage11_movers_decomp.py`). Loop counters are `short`, the record pointer moves on before the counter
(`p++, i++`) and states are `switch`es: with that, eight routines match byte for byte.
