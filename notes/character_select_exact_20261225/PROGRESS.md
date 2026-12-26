STATUS: DONE

# Byte-exact Character Select, first batch (PROGRESS)

Byte match: 57/58 (baseline 5/58, 2026-12-25, `main` 69669ce)

- Behaviour at the baseline: `python tools/overlay_diff.py character_select`: 58 of 58 pass.
- Retail listing: read through the Ghidra MCP server from a task-owned project (`CharSelectExact`, port 56205, PID 50608)
  that holds the untouched entry-5 bytes. The shared Studio's Character Select program carries CE edits, so it is not a
  retail reference. The window was closed after all 58 functions were captured.

- Behaviour at 57/58: `overlay_diff.py character_select` 58 of 58 pass.
- Sharing `include/bag2_select_externals.h`: Title 11 of 11 and Endings 3 of 3 pass, their byte-match scores are unchanged.
  The main executable's score is unchanged (22 of 197) and `Font_DrawText` and `Font_TextWidth` pass; its other
  behaviour units and the high score screen (`ranking.c`) were not re-run, they do not include the changed headers.
- What was learned is in `decomp/character_select/PROGRESS.md`.

## Functions left

| Function | Retail bytes | Built bytes | Matching words |
| --- | ---: | ---: | ---: |
| `SelectCursors_Setup` | 976 | 968 | 59/244 (28 rows of the aligned listing differ) |

Next step: `SelectCursors_Setup` alone, starting from the "Not matched yet" section of
`decomp/character_select/PROGRESS.md`. Not merged; review the branch and merge it.

## Baseline scores, smallest first

| Function | Retail bytes | Built bytes | Matching words | Exact |
| --- | ---: | ---: | ---: | --- |
| `IconGroup_SetPosition` | 16 | 16 | 4/4 | yes |
| `SelectState_BeginExit` | 28 | 28 | 4/7 | no |
| `IconGrid_ClearCursorBits` | 32 | 32 | 8/8 | yes |
| `SelectState_Setup` | 32 | 32 | 8/8 | yes |
| `SelectState_EnterStageSelect` | 48 | 48 | 6/12 | no |
| `Motion_EaseToward` | 64 | 64 | 16/16 | yes |
| `CharacterCursor_Init` | 76 | 76 | 13/19 | no |
| `Motion_DecayVelocity` | 80 | 80 | 10/20 | no |
| `Cursor_MarkIcon` | 92 | 92 | 8/23 | no |
| `StageSelect_Cancel` | 92 | 92 | 1/23 | no |
| `SelectMusic_Start` | 96 | 96 | 23/24 | no |
| `StagePreview_Upload` | 96 | 120 | 2/30 | no |
| `Motion_AccelToward` | 108 | 108 | 27/27 | yes |
| `CenterEmblem_Draw` | 140 | 140 | 30/35 | no |
| `Selection_ApplyMirrorCostume` | 148 | 140 | 1/37 | no |
| `Portrait_Upload` | 184 | 140 | 1/46 | no |
| `PanelBackground_Draw` | 204 | 208 | 4/52 | no |
| `StageSelect_TryCommit` | 236 | 236 | 6/59 | no |
| `PlayerTag_Draw` | 248 | 240 | 8/62 | no |
| `IconGrid_Draw` | 268 | 276 | 2/69 | no |
| `SelectAssets_Load` | 268 | 268 | 2/67 | no |
| `ScreenFade_UpdateExit` | 316 | 324 | 3/81 | no |
| `FormatDecimal` | 324 | 344 | 13/86 | no |
| `Challenger_Begin` | 336 | 328 | 12/84 | no |
| `CharacterSelect_LoadUnlocks` | 360 | 244 | 2/90 | no |
| `Tile_Draw` | 364 | 288 | 9/91 | no |
| `Heading_Draw` | 368 | 372 | 2/93 | no |
| `SelectState_IconsFlyOut` | 368 | 364 | 5/92 | no |
| `PolyFT4_DrawRect` | 392 | 400 | 5/100 | no |
| `LineG2_Draw` | 412 | 340 | 2/103 | no |
| `StageSelect_Open` | 424 | 440 | 2/110 | no |
| `CharacterSelect_TryCommit` | 428 | 328 | 8/107 | no |
| `PlayerPanel_DrawDecided` | 440 | 440 | 4/110 | no |
| `SelectState_ExitFade` | 460 | 432 | 2/115 | no |
| `SelectState_StageSelect` | 468 | 484 | 1/121 | no |
| `PolyFT4_DrawScaledCentered` | 476 | 520 | 4/130 | no |
| `SelectState_Challenger` | 496 | 536 | 2/134 | no |
| `CharacterSelect_Update` | 504 | 508 | 3/127 | no |
| `PlayerPanel_DrawChoosing` | 504 | 352 | 1/126 | no |
| `PlayerPanel_DrawCommandMode` | 524 | 548 | 3/137 | no |
| `CommandMode_Input` | 544 | 332 | 0/136 | no |
| `Profile_FormatText` | 544 | 544 | 14/136 | no |
| `Sprite_DrawWaveStrips` | 544 | 520 | 1/136 | no |
| `StagePanel_DrawName` | 564 | 528 | 1/141 | no |
| `CharacterSelect_Init` | 580 | 596 | 6/149 | no |
| `SelectState_IconsReturn` | 612 | 632 | 2/158 | no |
| `SelectState_Choosing` | 644 | 504 | 2/161 | no |
| `CommandModeLabel_Draw` | 652 | 568 | 2/163 | no |
| `PolyFT4_DrawRotScaled` | 768 | 816 | 10/204 | no |
| `NameLabel_Draw` | 864 | 684 | 1/216 | no |
| `SelectCursors_Setup` | 976 | 980 | 7/245 | no |
| `PlayerPanel_Draw` | 1024 | 1000 | 10/256 | no |
| `IconGrid_DrawCursor` | 1052 | 880 | 1/263 | no |
| `CharacterCursor_Input` | 1080 | 860 | 2/270 | no |
| `IconGrid_Initialize` | 1088 | 1184 | 2/296 | no |
| `StagePanel_DrawPreview` | 1216 | 1360 | 3/340 | no |
| `StageCursor_Input` | 1700 | 660 | 5/425 | no |
| `Profile_Draw` | 1988 | 1724 | 8/497 | no |
