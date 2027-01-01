# Capoeira (character 10)

All of Capoeira's overlay: 27 routines (11,516 bytes), its data block and its variables. All 27 give retail's exact bytes
with the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `capoeira.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; 18 of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | his button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 89 child 1 (P1, loaded at `801CC510`) and row 90 child 0 (P2, `801D3B64`). The second
costume's files (rows 161 and 162) hold the same bytes.

## What he does

**A flying saucer shrinks the opponent** (`../shared/ufo.c`). The saucer is the third model of his package.

1. **It comes in on a circle** round the target, 900 units wide at first and narrower in every frame, and goes up and down
   a little. Ten plates of light trail behind it. If the target has a companion on the floor, the circle's centre is
   between the two. This takes half of the attack's time.
2. **The beam goes on** for the other half, with a hum (sound 0x1A09). Its end swings round twice, and the beam hangs behind
   like a rope of 18 links. It is drawn as a fan of 16 see-through triangles.
3. **The target shrinks,** if it was hit, and the saucer flies off: up, and out on a widening circle.
4. **The target grows again:** first the head goes back to its size, then the body, a sixteenth of it in each frame.

What happens to the target is decided in the frame in which the bar is judged:

- **Hit:** sound 0x1A0A. The body goes to half its size and the head's own scale to 3.5. Some dancers are treated
  differently (table below).
- **Counter:** attacker and target change places. The saucer starts again, above Capoeira, and has half a bar for each part.
- **Miss:** the saucer does all it always does, and nobody shrinks.

| Target | What shrinks |
|---|---|
| most dancers | the body to 1/2, the head (`head`, node numbers differ) to 3.5; the companion the same |
| 6 Pander | the same, but the companion doubles |
| 11 Robo-Z Gold | the body to 1/2, nodes 13 and 24 instead of the head |
| 13 Sushi Boy | only node 4, to 1.75 |
| 14 Chichi and Sally | 7/8 as wide and 1.16 times as high; the companion 0.84 times as high |
| 16 McLoad | the body to 1/2, and it stands lower by a third |
| 17 Hustle Kong | the body to 1/2, node 11 to 3.5 |

**His palette flashes** between events 2000 and 2001 of a clip: one colour for the whole palette, dark for 4 frames of 16.

**His hands** have three shapes each. Events 1..3 show one of the first hand, 4..6 one of the other.

## Worth knowing

- **He shares the whole attack with Chichi and Sally,** 18 routines. The addresses, the sound bank and the beam's texture
  differ, and the order of one pair of stores (`SET_WHOLE`).
- **Two saucers at the same time:** the actor counts the hits (`shrinks`). While there are two, the first attack does not
  let the target grow and leaves that to the second.
- **A slip in retail:** when the companion grows again, the routine uses the number of the *target's* head node for it.
- **Left over:** the waits before the saucer comes and before the target grows are always 0. The colour of a link in a
  chain is set and never read.
