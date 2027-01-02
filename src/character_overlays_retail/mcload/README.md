# McLoad (character 16)

All of McLoad's overlay: 35 routines (11,688 bytes), its data block and its variables. All 35 give retail's exact bytes with
the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `mcload.h` | types, variables and routines, each with its offset in the overlay, and the names the shared files ask for |
| `overlay.c` | the routines, in retail's order but for ChainFollow; 19 of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 117 child 1 (P1, loaded at `801CC510`) and row 118 child 0 (P2, `801D3B64`). The second
costume's files hold the same bytes.

## The attack: seven props

Kelly has the same attack, so most of it is in `../shared/props.c`. The seven props are the seven nodes of the third model in
his package. Each one is in one of these states:

1. **Waits** over his head. The first one sets off when the attack is nearly due, the others 4 frames apart.
2. **Flies** to the opponent's head, a number of steps along a straight line in each frame, and more in each further one. It
   grows on the way.
3. **Tumbles**, once it is there: a little to one side by chance, and down faster and faster.
4. **Lies** on the floor for 120 frames at most and shrinks.
5. **Gone.** When the last one is gone or has no size left, the attack is over.

After a miss they shrink in flight instead. After a counter they start again from the head of the one who countered, and fly
the other way.

**When they set off.** Of `n` frames until the attack is judged, the flight gets `n % 4 + n / 32` and the wait the rest. For
120 frames that is 3 and 117.

**How fast.** The first frame has `distance / flight / 2` steps, and each further one `distance / flight^2` more. For a distance of
1000 and 3 frames: 166 steps, then 277, 388, 499. The sum passes 1000 in the fourth frame.

**The line** is drawn the way Bresenham drew lines on a plotter, without a division: one step along the longer side each time, and
the shorter side is added to a sum. When the sum reaches the longer side, there is a step along the shorter one as well.

**Around him,** four rings and seven sparkles circle while the props wait. Each sparkle has a trail of three, where each one goes to
the place its leader had a frame ago. When the first prop sets off, the sparkles fly apart.

His own part of it is in `overlay.c`: the start, the props' states, the sparkles' paths, and three sounds, 0, 35 and 55 frames
after the first prop.

## The rest

- **Head shake:** event 2600 starts it and 2601 ends it, the next time the head is in the middle. Node 18 then turns about x along
  half a sine wave, there and back in 64 frames.
- **Eyes:** 101..103 show one of three pictures: open, half shut, shut. A blink starts by chance, 1 in 256 for each frame; it is
  Columbo's, and so is what calls it (`../shared/blink_plain.c`, `post_pose.c`).
- **Pad:** 901..903 are the events that shake the pad of a player in a match.

## Worth knowing

- **The sparks are never seen.** A prop that hits starts a spark, but nothing calls `SparksDraw`.
- **`SparksClear` clears the first spark ten times.** Its pointer never moves on. Since no spark is drawn, it does no harm.

What it looks like was read from the code only.
