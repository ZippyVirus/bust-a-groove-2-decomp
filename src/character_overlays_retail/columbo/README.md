# Columbo (character 12)

All of Columbo's overlay: 19 routines (6,016 bytes), its data block and its variables. All 19 give retail's exact bytes
with the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `columbo.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; seven of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | his button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 113 child 1 (P1, loaded at `801CC510`) and row 114 child 0 (P2, `801D3B64`). The second
costume's files (rows 185 and 186) hold the same bytes.

## What he does

**Something falls on the opponent.** The thing that falls is the third model of his package.

1. **It hangs high above the target** when the attack starts (0x1400 units, twice that on stage 11 for the dancer on the
   stage's own side). If the target has a companion on the floor, it hangs between the two.
2. **It falls** along the second quarter of a sine, so it gets faster, and lands when the attack's time is over. Half-way
   down it whistles (sound 0x1C09).
3. **It wobbles four times:** wider and lower, then back. Each wobble is faster than the one before and half as strong.
   Then it is gone.

What happens to the target is decided in the frame in which the bar is judged:

- **Hit:** sound 0x1C07. When the attack's time is over, the target and its companion are flat: their height scale drops to
  16 of 4096 and springs back along a quarter of a sine in 256 frames. Some dancers get 6, 8 or 4 instead of 16.
- **Counter:** attacker and target change places. The thing flies to above Columbo in half a bar and falls on him.
- **Miss:** it lands and wobbles, and nobody is squashed.

**His eye.** In 1 of 256 frames he starts to blink: half shut for 6 frames, shut for 6, half shut for 6, open. Each step
copies one of three 4 x 28 pictures to the place in VRAM where his model looks for the eye.

## Worth knowing

- **He shares seven routines with Shorty.** She dances with him and her attack is his, so her overlay has them too, word for
  word: `../shared/columbo*.c` and `../shared/actors.c`.
- **The speed of a wobble depends on a loop.** The loop runs once for each wobble up to the present one and normally just
  once. When a wobble ends inside it, it runs again at once for the next one.
- **Two squashes at the same time:** the actor counts them (`squashes`). If a second one arrives while the target springs
  back, the first attack ends there and leaves the rest to the second.
