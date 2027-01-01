# Main executable: retail functions in C

`retail_ledger.csv` lists every function of `SLUS_011.59` written in C here, with its retail size. They are not a
build of the program: the C is compiled alone and checked against the retail routine.

`python tools/main_exe_diff.py` runs each routine of `tools/main_exe_units/` beside the untouched retail bytes on
300 generated states and compares RAM outside the stack, the result, saved registers and the ordered calls to stubbed
routines (GTE routines: also the GTE commands and the scratchpad). This is synthetic behaviour evidence, not captured
game states and not a byte match. Byte-match scores (`python tools/main_exe_score.py`, CC1PSX 2.95.2
-O2 -G0) are in `byte_match.csv`; a function that is not exact carries a `NONMATCHING` comment. Words are compared
by position, so one extra instruction early makes the rest of a function count as different. Sizes are the function ranges splat
finds in the retail bytes. 263 of 358 are exact; the source patterns that made them so are in `PROGRESS.md`. The units compile with
`-fwrapv`, because the retail compiler lets signed arithmetic wrap.

## Pad judgement

This is the seven-routine pad-judgement cluster (`0x80011700` through
`PadJudge_ResetSides` at `0x80012084`), not a full `SLUS_011.59` build.
The C comes from BAG2CE `0f3aa0a16`,
`decomp/main_executable/readable/pad_input.c`. It uses the existing retail
Game Flow layouts for `SideAnim` and `MatchSide`. The alternate CE-building
implementation and remapping/timing-display hooks are excluded.

`python tools/test_pad_judge_decomp.py` compiles the C with PSn00bSDK GCC
12.3.0 and runs the original and reconstructed routines on the same seeded
states, comparing return values and memory below the stack (6/6 tests passed).
This is synthetic
behavioral evidence. Separately, six of the seven routines are byte-exact under CC1PSX
2.95.2 (`byte_match.csv`); `PadJudge_MatchBackward` has two registers swapped.

Each side keeps a 148-entry ring of 8-byte pad samples. The matcher scans
backward through the samples and compares newly pressed buttons to the
command's step masks. For example, the Normal entry mask `0xF06A` admits the
direction bits; the final mask `0x006A` selects the eligible final buttons.

## Mesh packet builder

`src/main_executable_retail/mesh_packets.c` is `Mesh_BuildPackets`
(`0x8001FF34` through `0x80021D5C`), which writes a model mesh's GPU packets
when the model is loaded. `python tools/test_mesh_packets_decomp.py` runs it
against the retail routine on 1,000 random meshes and compares the returned
cursor and all memory below the stack. Behavioral evidence only: it is
NONMATCHING under CC1PSX 2.95.2 -O2 (`byte_match.csv`).

| type | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| packet bytes | 20 | 24 | 32 | 40 | 40 | 52 | 28 | 36 | 64 | 88 | 32 | 40 | 60 | 76 | 52 | 64 |

| type | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| packet bytes | 20 | 24 | 28 | 32 | 36 | 44 | 28 | 32 | 28 | 36 | 40 | 52 | 68 | 88 | 36 | 44 |

## Match camera

`camera_paths.c`, `camera_motion.c`, `camera_events.c` and `camera_director.c` are 46 routines of the match camera
(`80013FC4` to `80018794`), 44 of them byte-exact. `tools/main_exe_units/camera.py` runs them on one generated match state; libgte runs as
retail bytes with the GTE emulated, and `rand()` is scripted. Story and method: `notes/main_program_camera_20261231/PROGRESS.md`.

## Start-up, counter ring, models, stage objects

32 routines, all byte-exact, plus `Match_ReplayReset`, which became exact with them: `display_boot.c` (reset, interrupt callbacks, the two display buffers), `triangle_tests.c`,
`counter_ring.c` and `actor_effect.c` (a ball of light with sparks around it), `model_load.c` and `model_draw.c` (a model file becomes a node tree and is drawn),
`stage_objects.c` (a stage back to its start, and the calls into its overlay) and a sixth billboard in `sprite3d.c`. Walkers that are nested functions in
retail have no entry of their own to test; they run through the function that holds them. Stage and character overlays are stubs in these tests, and so are
the GTE matrix routines, except in the billboard tests, which emulate the GTE.

## Clips and poses of the dancers

9 routines and the 2 node walks nested in them, all byte-exact: `animation_request.c` (`Actor_RequestClip`, which was 796 bytes long here and is 5,496), `clip_step.c` (a clip's frame, its events
and its end), `dancer_pose.c` (the joint matrices of a frame) and `dancer_draw.c` (pose, screen test, drawing, floor), and `ModeChange_Run` in `overlay_loader.c`.
`dancer.h` holds the types they share. The nested walks run through the function that holds them. The clip decoder, the GTE
matrix routines, the sounds and all overlays are stubs in these tests.

## Every range has an owner

Since 2027-01-01 no byte of the game's own code is without a row in the ledger: the 358 functions fill everything between the first routine and
the start code at `80038270`, behind which the PsyQ library begins. The last 21 ranges were 29 small functions, and the ends of two
functions whose size was wrong: `Mesh_Draw` is 1,764 bytes (not 1,068) and `Pose_BlendMatrix` 680 (not 416, with its helper `Pose_NormalizeRow`).

| Functions | Source | Exact |
|---|---|---|
| Copying, seeking, magic numbers, `Overlay_Install` | `archive_files.c` | 9 of 9 |
| `MemCard_BootLoad` (global state 1), `MemCard_CountBlocks` | `memcard_menu.c`, `memcard_card.c` | 2 of 2 |
| `Sound_Reset`, `Sound_RegisterBankSfx`, `Sfx_SetSlotPitch` | `sound_core.c` | 3 of 3 |
| `DanceViewState_Enter`, `DanceViewState_Update` (global states 24, 25) | `dance_view_state.c` | 1 of 2 (324 of 329 words) |
| `PolyFT4_DrawSpriteRotated`, `PolyG4_AddRect`, `PrimBuffer_Reset` | `draw_helpers.c`, `frame_core.c` | 3 of 3 |
| `Xa_StopNow`, `Xa_PollPosition`, `Players_SetDefaults`, `__main` | `xa_control.c`, `campaign_new_run.c`, `program_start.c` | 4 of 4 |
| `Matrix_ScaleColumns`, `Matrix_ScaleRows`, `Min3`, `Ratio_ScaleToShort`, `FlatMesh_LinkTris`, `FlatMesh_LinkQuads` | `model_matrix_math.c`, `actor_core.c`, `cast_shadow.c` | hand-written assembly |

Six of them have no caller in the program or in any code inside BUST2.BIN (calls, pointers and address pairs searched, nested archives
unpacked): `Archive_SeekEntry`, `func_8001F7A0`, `Cd_SeekFile`, `MemCard_CountBlocks`, `Sfx_SetSlotPitch` and `PolyFT4_DrawSpriteRotated`.
