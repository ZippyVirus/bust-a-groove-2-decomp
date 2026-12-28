STATUS: DONE
Byte match: Stage overlays 74/81 (baseline 8/81)

# Byte-exact stage overlays, first batch (PROGRESS)

Branch `dev/stage-overlays-exact-20261227`, base `71f592b`. Retail listing: Ghidra project `StageOvlExact` (task-owned, the untouched
overlay bodies of BUST2.BIN entries 242 and 233, item 0), port 58074, PID 32700, read through the Ghidra MCP server. Closed and
deleted at the end of the task, with its dump script.

## Questions for the user

None.

## Result

66 more functions are exact, in steps of 26, 38, 51, 59 and 74 of 81. The open seven, with score and reason, the source patterns and
the errors found in the old C are in `decomp/stage_overlays/PROGRESS.md`.

Checks on the final source:

- `python tools/overlay_score.py stage_overlays`: 74 of 81.
- Behaviour: Shorty's 77 routines and Comet's four pass, and the four deliberately broken versions are caught. File comments changed
  after this run; the code did not.
- `python -m pytest tests`: 27 pass. The seven `tools/test_*.py` files pass.
- `python tools/bag2_decomp.py build game_flow_retail`: reproduces the verified build.

Changed besides the functions:

- `shorty_billboard_body.h` and `comet_billboard_body.h` are gone. Each had one user, which now holds the code.
- Two of the four broken versions in `tools/shorty_stage_diff.py` edit a source line that was rewritten. They now make the same mistake
  in the new line (a wrong width divisor, an ordering-table slot off by one).
- `tools/main_exe_score.py` knows the retail address of the jump table in `shorty_stage_core.c`.

## Tried without success

- `ShortyFx_FeverFx`: about 590 spellings of the scale pulse, the loop and the `switch`. Only the register numbers differ.
- `ShortySprite_Draw`: 48 orders of the preamble, all at 18 rows or more.
- `ShortyStage_SetLightPreset`: index, pointer and cast forms of the preset address.
- `ShortyFloor_Draw`: 32 forms with the scratchpad as a struct, from 123 differing rows to 60.
- The two floor helpers and `ShortyStage_Update` contain assembler code in retail, and inline assembly is not used here.

## Next step

Review and merge the branch. For another pass, start with `ShortyStage_SetLightPreset` (2 rows). The "deleted work still counts"
patterns are the most promising for `ShortyFx_FeverFx`.

## Baseline

- Ledger correction: four rows said 8 bytes, because the function range had been cut after its first two instructions. The listing gives
  `ShortyStage_SetupNodes` 656, `ShortyMover_Step` 616, `Shorty_ToRigSpace` 96 and `ShortyFloor_Draw` 788 bytes (one `jr ra` each).
  With its real size `Shorty_ToRigSpace` was already exact.

"Rows" counts the differing rows after the two listings are aligned; exact functions are left out.

| Function | Retail bytes | Built bytes | Matching words | Rows |
| --- | ---: | ---: | ---: | ---: |
| `ShortyFx_InitDoors` | 28 | 36 | 1/9 | 6 |
| `ShortyFx_InitGateSwing` | 48 | 64 | 1/16 | 14 |
| `ShortyFx_InitFeverFx` | 52 | 68 | 4/17 | 10 |
| `ShortyFx_InitFireflies` | 56 | 64 | 2/16 | 10 |
| `ShortyFx_ResetFireflies` | 76 | 76 | 10/19 | 6 |
| `ShortyFloor_LightRow` | 104 | 120 | 5/30 | 25 |
| `ShortyMover_Heading` | 108 | 80 | 0/27 | 31 |
| `ShortyFx_InitBalloon` | 144 | 128 | 6/36 | 26 |
| `ShortyChain_Follow` | 152 | 160 | 4/40 | 36 |
| `ShortyMover_StepPlatform` | 152 | 152 | 37/38 | 1 |
| `ShortyStage_Update` | 168 | 176 | 1/44 | 40 |
| `ShortyFx_SpawnConfetti` | 188 | 176 | 34/47 | 10 |
| `ShortyFx_LiftBob` | 192 | 192 | 22/48 | 34 |
| `ShortyFx_InitBeacons` | 204 | 172 | 1/51 | 56 |
| `ShortyFx_Fans` | 232 | 232 | 53/58 | 4 |
| `ShortyFloor_ProjectRow` | 248 | 320 | 3/80 | 67 |
| `ShortyFx_SpawnFirefly` | 248 | 244 | 1/62 | 45 |
| `ShortyFx_ResetFlock` | 304 | 304 | 29/76 | 56 |
| `ShortyFx_FlockMove` | 312 | 320 | 28/80 | 23 |
| `ShortyMover_InitPlatform` | 320 | 280 | 15/80 | 34 |
| `ShortyFx_InitCurtain` | 324 | 264 | 0/81 | 93 |
| `ShortyFx_DrawFireflies` | 328 | 340 | 10/85 | 36 |
| `ShortyFx_InitConfetti` | 328 | 308 | 4/82 | 33 |
| `ShortyFx_Trails` | 328 | 304 | 13/82 | 54 |
| `ShortyTex_Scroll2` | 336 | 328 | 11/84 | 13 |
| `ShortyFx_DrawConfetti` | 340 | 336 | 22/85 | 53 |
| `ShortyStage_Setup` | 340 | 328 | 10/85 | 16 |
| `ShortyFx_InitSigns` | 344 | 200 | 1/86 | 89 |
| `Stepper` | 344 | 320 | 7/86 | 100 |
| `ShortyFloor_Init` | 360 | 364 | 40/91 | 34 |
| `ShortyFx_SpawnSpark` | 364 | 364 | 86/91 | 5 |
| `ShortyFx_InitSparks` | 376 | 352 | 4/94 | 34 |
| `ShortyMover_InitLift` | 396 | 364 | 27/99 | 24 |
| `ShortySky_AddSprite` | 396 | 424 | 1/106 | 84 |
| `ShortyFx_DrawSparks` | 400 | 416 | 9/104 | 60 |
| `ShortyFx_InitRibbons` | 432 | 436 | 33/109 | 60 |
| `ShortyFx_Curtain` | 444 | 420 | 11/111 | 68 |
| `ShortyStage_SetLightPreset` | 448 | 400 | 15/112 | 97 |
| `ShortyFx_Doors` | 468 | 484 | 5/121 | 112 |
| `ShortyStage_SetNodeFlags` | 468 | 456 | 11/117 | 97 |
| `ShortyFx_GateSwing` | 492 | 532 | 0/133 | 108 |
| `ShortyStage_ScrollTextures` | 516 | 492 | 1/129 | 104 |
| `ShortyFx_Beacons` | 520 | 500 | 12/130 | 125 |
| `ShortyFx_SignQuads` | 520 | 532 | 5/133 | 121 |
| `ShortyFx_Flock` | 540 | 488 | 2/135 | 115 |
| `Shorty_StageEventCamera` | 560 | 556 | 22/140 | 74 |
| `ShortyTex_Scroll4` | 576 | 612 | 2/153 | 201 |
| `ShortyBillboard_Base` | 596 | 588 | 2/149 | 157 |
| `CometBillboard_Base` | 608 | 588 | 3/152 | 180 |
| `ShortyBillboard_BaseXY` | 608 | 588 | 3/152 | 162 |
| `ShortyMover_Step` | 616 | 528 | 15/154 | 73 |
| `CometBillboard_BaseH` | 640 | 656 | 0/164 | 182 |
| `ShortyFx_Balloon` | 652 | 632 | 15/163 | 114 |
| `ShortyStage_SetupNodes` | 656 | 640 | 10/164 | 48 |
| `ShortyFx_InitTrails` | 720 | 556 | 9/180 | 163 |
| `ShortyFx_Ribbons` | 744 | 740 | 15/186 | 166 |
| `ShortyFx_Lanterns` | 752 | 748 | 5/188 | 167 |
| `ShortyFloor_Draw` | 788 | 732 | 22/197 | 123 |
| `ShortyFx_FeverFx` | 864 | 820 | 4/216 | 195 |
| `ShortyStrip_DrawWorld` | 868 | 736 | 21/217 | 169 |
| `CometBillboard_Turned` | 928 | 836 | 4/232 | 307 |
| `ShortyPanel_Draw` | 936 | 968 | 14/242 | 191 |
| `CometBillboard_TurnedCam` | 956 | 872 | 8/239 | 325 |
| `ShortyBillboard_Rolled` | 1012 | 1032 | 5/258 | 279 |
| `ShortyStrip_DrawRigged` | 1072 | 924 | 76/268 | 173 |
| `ShortySky_Draw` | 1092 | 948 | 8/273 | 193 |
| `ShortyFx_Panels` | 1136 | 1048 | 4/284 | 230 |
| `ShortyLift_Update` | 1140 | 1072 | 26/285 | 165 |
| `ShortyStage_StepDispatcher` | 1212 | 1204 | 101/303 | 98 |
| `ShortySprite_Draw` | 1428 | 1372 | 10/357 | 289 |
| `ShortyStrip_Draw` | 1796 | 1768 | 23/449 | 367 |
| `ShortyFx_InitPanels` | 2044 | 1472 | 5/511 | 676 |
