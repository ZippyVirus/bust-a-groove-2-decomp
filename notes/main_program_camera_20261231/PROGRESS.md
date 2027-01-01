# Main program: the match camera (PROGRESS)

Byte match: 44 of 46 new functions exact (`tools/main_exe_score.py`, CC1PSX 2.95.2). Main program 159/253 (before: 115/207).
NONMATCHING: `Camera_UpdateRailGoal` (216 of 222 words), `Camera_FeverMode2Shots` (293 of 325).
Main program in C: 38.7% to 44.8% of the code bytes; byte-exact: 13.1% to 18.4%.

Branch `dev/main-program-batch-20261231`.

## What was done

- `80013FC4..80018794`, the whole match camera except the routines already in `battle_camera.c`, `camera_view.c` and `frame_core.c`:
  `camera_paths.c` (paths and shot slots), `camera_motion.c` (tracking, blends, shake, the rail, looking at a point), `camera_events.c`
  (stage events, the rig's frame, the screen fade) and `camera_director.c` (which shot comes next). `camera_state.h` holds their
  shared types and variables.
- `tools/main_exe_units/camera.py`: one generated match state for all 46 routines. Callees in other files and libgte run as
  retail bytes on both sides, with the GTE emulated; only `rand()` is scripted.
- 46 ledger rows, 46 routines and 96 variables in `annotations.json`. Names marked Speculative or Unknown are guesses from how the code
  uses the variable.

## How it works

The camera is three layers. The **director** watches the song: at a new section, a solo or Fever Time it picks a *slot*, a number for one
camera path of the stage. The **path player** turns the slot into motion. A path is a list of keys (eye, sometimes target and roll), and
time runs in fixed point with 12 fraction bits: 0x1800 is key 1.5. To play a path of 32 keys in 480 ticks the step is
`(32 << 12) / 480` = 273 per tick, so the shot ends on the beat. The lengths come from the song's own beat times,
`g_BeatTimes[now + 8] - g_BeatTimes[now]` for eight beats. The third layer moves the camera without a path: towards a goal
(each frame a fixed part of what is left), in a straight blend, or along the **rail**, a path whose position follows the score:
the leading dancer pulls the camera to his side.

Checks: each C routine ran beside the retail bytes on 300 generated states, comparing all memory, the result and the saved registers. A
run with 400 states showed which retail instructions had been executed; what was missed is almost only the compiler's traps for a
division by zero.

## What was learnt about the compiler

See "Third set of patterns" in `decomp/main_executable/PROGRESS.md`.

## Left

- The two NONMATCHING functions. Both behave like retail; what differs is the choice of registers.
- 202 functions below `80040000`, 77,552 bytes, are not in C yet.

## Checks at the end

- `tools/main_exe_diff.py`: 244 of 244 units, 300 states each.
