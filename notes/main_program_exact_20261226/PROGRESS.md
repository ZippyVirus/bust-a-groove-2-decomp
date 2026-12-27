STATUS: DONE

# Byte-exact main program, first batch (PROGRESS)

Byte match: Main program 115/197 (baseline 22/197, 2026-12-26, `main` 15bd51a)

The scorer lists 198 functions, because `Stage_DrawNode` is now scored on its own; the README table counts them the same way.

Branch `dev/main-program-exact-20261226`, pushed to `origin`, not merged. The source patterns are in
`decomp/main_executable/PROGRESS.md`; every function that is not exact has a `NONMATCHING` comment with its score and reason.

## What was done

- 93 more functions exact: sound and CD audio, memory card, pad reading and judging, sprites, text, dialog, stage drawing, model matrices, TIM
  tables, archive loading, the fever loader, the main loop.
- `tools/main_exe_score.py` scores in parallel (about 3 s) and links nested helpers, jump tables and constant data at their retail
  addresses. Before, a `jal` or `lui` that names one could never match.
- `tools/main_exe_diff.py` compiles with `-fwrapv` (the retail compiler wraps signed arithmetic). A stub whose name starts with `_` is run but not
  compared: `memset` in `Archive_OpenToc`, which GCC 12 expands in place.
- `Stage_DrawNode` and `Sprite_DrawMirrored` are GNU C nested functions, now inside `Stage_DrawNodeList` and `Scene_LoadStep`. They are tested through
  these; `sprite_mirrored.c` and its unit are gone.

## Checks at the end

- `tools/main_exe_diff.py` units: 189 of 189 pass, 300 states each. Pad judgement 6 of 6, mesh packets 1 of 1.
- `pytest tests tools`: all pass. Game Flow builds to its recorded hash.
- Other components keep their exact functions: Character Select 57 of 58, Title 30 of 30, Endings 3 of 3, character
  overlays 7 of 50, stage overlays 8 of 81. Behaviour: Character Select 58, Endings 3, Title 11 units and all 19 ranking routines pass.
- Title's `ranking.c` needs `bag2_decomp.py split title_retail`, then `report title_retail`; `overlay_score.py title` only covers
  `options.c` and rewrites `byte_match.csv` without the other 19 rows, so pass `--sources options.c` and check the file.

## Tried and failed

| Function | Rows that differ | What was tried |
| --- | ---: | --- |
| `Sound_CloseBanksFrom` | 3 | loop forms, index or pointer: `v0` and `v1` stay swapped |
| `Effect_StartHitA` | 6 | value variables, `switch`, struct access: the constant 11 stays outside the loop |
| `PadJudge_MatchBackward` | 7 | declaration order, types, loop forms: two masks swap registers |
| `Sound_OpenBankGroup` | 11 | one or three table variables |
| `Effect_DancerPoint` | 16 | struct access, temporaries |
| `Clip_SeekFrame` | 20 at equal size, 8 with an `int` argument | step and count variables, loop bounds |
| `Font_DrawText` | 26 | pointer to the sheet, argument order |
| `Clip_Open` | 34 | length and value types, store order, shared counters |
| `Dialog_DrawYesNo` | 39 | variable order; four saved registers are dealt out differently |

`Model_ScreenMatrices` is a nested function; its outer function is not reconstructed. The hand-written and library routines are listed in
`decomp/main_executable/PROGRESS.md`.

The chat helper server named in the brief was not available in this session, so no work went there.

## Next step

The 28 functions marked `open` (from `Camera_UpdateAttackTarget`, 784 bytes, up to `Mesh_BuildPackets`, 7,720). Start with a real struct for the actor and
effect records: it halved the difference each time it was tried. `EffectActor` in `hit_effects.c` is a start for `Effect_UpdateHitA`,
`Effect_UpdateHitB` and `Effect_StartBurst`. After that the two overlay batches.

Retail listing: Ghidra project `MainExact` (task-owned, untouched `SLUS_011.59` text, port 50240, PID 43960); saved and closed. The project was scratch and is deleted: import the retail text again for the next batch.

## Questions for the user

None.

## Baseline scores, smallest first

| Function | Retail bytes | Built bytes | Matching words | Exact |
| --- | ---: | ---: | ---: | --- |
| `IsBpeMagic` | 24 | 24 | 6/6 | yes |
| `Archive_GetChild` | 36 | 36 | 8/9 | no |
| `Model_CountNodes` | 40 | 40 | 9/10 | no |
| `Xa_RequestFade` | 40 | 40 | 10/10 | yes |
| `Model_BuildPackets` | 44 | 44 | 10/11 | no |
| `Actor_GetAnimStatus` | 48 | 48 | 12/12 | yes |
| `Sound_Init` | 48 | 48 | 12/12 | yes |
| `ModelNode_DrawIfInFront` | 56 | 56 | 14/14 | yes |
| `Match_LoadSharedArchive` | 60 | 60 | 15/15 | yes |
| `Sound_SetCdReverb` | 60 | 52 | 1/15 | no |
| `PadIrq_VblankPending` | 64 | 52 | 8/16 | no |
| `Sfx_StopAll` | 68 | 68 | 15/17 | no |
| `TimTable_DecompressUpload` | 68 | 68 | 15/17 | no |
| `Copy32Bytes` | 72 | 68 | 0/18 | no |
| `PadJudge_ResetSides` | 72 | 72 | 16/18 | no |
| `Actor_SendClipEvent` | 80 | 80 | 20/20 | yes |
| `Frame_EndCleanup` | 84 | 84 | 19/21 | no |
| `Gte_Dot` | 84 | 88 | 5/22 | no |
| `MemCard_SaveRetry` | 84 | 88 | 11/22 | no |
| `MemCard_ClearHwEvents` | 88 | 80 | 2/22 | no |
| `MemCard_ProbeRetry` | 88 | 88 | 22/22 | yes |
| `PadJudge_OpenWindow` | 88 | 92 | 1/23 | no |
| `Xa_ApplyCdMixVolume` | 88 | 88 | 14/22 | no |
| `Sound_SetReverbDepth` | 92 | 92 | 23/23 | yes |
| `Archive_LoadEntry` | 96 | 96 | 24/24 | yes |
| `Dialog_OpenYesNo` | 96 | 96 | 7/24 | no |
| `Model_ScreenMatrices` | 96 | 80 | 2/24 | no |
| `Sfx_StopVoice` | 96 | 96 | 18/24 | no |
| `Clip_Rewind` | 100 | 124 | 1/31 | no |
| `PadIrq_ResetJoyCtrl` | 104 | 68 | 1/26 | no |
| `Side_SetBaseMatrix` | 104 | 104 | 26/26 | yes |
| `Xa_ApplyTrackVolume` | 104 | 104 | 26/26 | yes |
| `Xa_Stop` | 104 | 104 | 24/26 | no |
| `_remove_ChgclrPAD` | 104 | 96 | 1/26 | no |
| `Vec_ScaleToShort` | 108 | 160 | 0/40 | no |
| `Pose_CopyValidMatrices` | 112 | 112 | 17/28 | no |
| `Xa_SeekFile` | 112 | 112 | 28/28 | yes |
| `_patch_pad` | 112 | 108 | 2/28 | no |
| `Effect_UpdateBurst10` | 116 | 116 | 29/29 | yes |
| `Shadow_InitCircle` | 116 | 116 | 29/29 | yes |
| `Exe_8004BD18` | 120 | 108 | 8/30 | no |
| `Frame_ResetGraphics` | 124 | 124 | 31/31 | yes |
| `Font_Init` | 128 | 128 | 32/32 | yes |
| `Sound_SetReverb` | 132 | 132 | 33/33 | yes |
| `Sound_UpdateVoiceSlots` | 132 | 136 | 7/34 | no |
| `Stage_DrawNodeList` | 132 | 148 | 4/37 | no |
| `ModelNode_InitMatrices` | 136 | 140 | 1/35 | no |
| `MemCard_Format` | 140 | 164 | 7/41 | no |
| `Clip_NextKey` | 144 | 144 | 28/36 | no |
| `FlatMesh_Draw` | 144 | 144 | 36/36 | yes |
| `Effect_RingPhaseConstant` | 148 | 148 | 31/37 | no |
| `Sound_OpenBankGroup` | 148 | 156 | 5/39 | no |
| `MemCard_WaitHwEvent` | 156 | 136 | 10/39 | no |
| `Sound_SetMixLevel` | 160 | 124 | 0/40 | no |
| `ModelTree_ScaleY` | 164 | 164 | 41/41 | yes |
| `Sfx_Play` | 172 | 136 | 1/43 | no |
| `Xa_Init` | 172 | 200 | 0/50 | no |
| `Actor_SendEvent` | 180 | 180 | 45/45 | yes |
| `Archive_StartRead` | 180 | 180 | 23/45 | no |
| `Matrix_ScaleByVector` | 180 | 100 | 0/45 | no |
| `MeshPrim_Type10` | 180 | 236 | 0/59 | no |
| `MeshPrim_Type16` | 180 | 236 | 0/59 | no |
| `MeshPrim_Type22` | 180 | 244 | 0/61 | no |
| `MeshPrim_Type24` | 180 | 236 | 0/59 | no |
| `MeshPrim_Type26` | 180 | 236 | 0/59 | no |
| `MeshPrim_Type30` | 180 | 244 | 0/61 | no |
| `Pad_RecordSample` | 184 | 184 | 46/46 | yes |
| `Effect_UpdateBurst12` | 188 | 112 | 0/47 | no |
| `Pad_Read` | 188 | 180 | 2/47 | no |
| `Effect_DancerPoint` | 192 | 192 | 36/48 | no |
| `MeshPrim_Type28` | 192 | 268 | 0/67 | no |
| `Actor_StartEffect` | 196 | 196 | 47/49 | no |
| `Effect_UpdateBurst11` | 200 | 108 | 0/50 | no |
| `FlatMesh_BuildPrims` | 200 | 208 | 20/52 | no |
| `Mesh_TransformVertices` | 204 | 260 | 1/65 | no |
| `Campaign_InitNewRun` | 208 | 208 | 49/52 | no |
| `MeshPrim_Type17` | 208 | 256 | 1/64 | no |
| `MeshPrim_Type23` | 208 | 264 | 0/66 | no |
| `MeshPrim_Type25` | 208 | 256 | 1/64 | no |
| `MeshPrim_Type31` | 208 | 264 | 0/66 | no |
| `Effect_RingPhaseScaled` | 212 | 212 | 44/53 | no |
| `Sfx_SetSlotVolume` | 212 | 204 | 34/53 | no |
| `Mode_LoadOverlay` | 216 | 216 | 6/54 | no |
| `MeshPrim_Type11` | 220 | 264 | 1/66 | no |
| `MeshPrim_Type27` | 220 | 264 | 1/66 | no |
| `Actor_ClampRootTravel` | 224 | 236 | 33/59 | no |
| `MeshPrim_Type0` | 224 | 292 | 0/73 | no |
| `MeshPrim_Type18` | 224 | 292 | 0/73 | no |
| `MeshPrim_Type29` | 224 | 288 | 1/72 | no |
| `SharedArchive_LoadEntry8` | 224 | 224 | 29/56 | no |
| `Font_TextWidth` | 228 | 228 | 17/57 | no |
| `MeshPrim_Type2` | 228 | 292 | 1/73 | no |
| `Shadow_BuildPrims` | 228 | 232 | 3/58 | no |
| `Effect_StartHitB` | 236 | 256 | 4/64 | no |
| `Pad_SetVibration` | 240 | 268 | 2/67 | no |
| `Font_DrawNumber` | 248 | 260 | 3/65 | no |
| `Pad_ReadPressedCheckConnected` | 248 | 252 | 3/63 | no |
| `MeshPrim_Type1` | 252 | 316 | 2/79 | no |
| `MeshPrim_Type19` | 252 | 316 | 2/79 | no |
| `MeshPrim_Type3` | 252 | 316 | 1/79 | no |
| `MemCard_Load` | 256 | 224 | 32/64 | no |
| `Sound_CloseBanksFrom` | 256 | 276 | 34/69 | no |
| `MeshPrim_Type14` | 260 | 360 | 0/90 | no |
| `Pose_SampleMatrices` | 260 | 260 | 13/65 | no |
| `ModelTree_FinishWorld` | 264 | 196 | 10/66 | no |
| `Pad_Init` | 264 | 264 | 58/66 | no |
| `Effect_UpdateBurst18` | 268 | 32 | 0/67 | no |
| `MulMatrix0` | 268 | 40 | 0/67 | no |
| `Clip_RootOffset` | 272 | 248 | 3/68 | no |
| `MeshPrim_Type4` | 272 | 344 | 0/86 | no |
| `PadJudge_MatchBackward` | 272 | 272 | 31/68 | no |
| `MeshPrim_Type20` | 276 | 344 | 0/86 | no |
| `MeshPrim_Type6` | 276 | 344 | 0/86 | no |
| `Effect_UpdateBurst15` | 284 | 32 | 0/71 | no |
| `Effect_UpdateBurst16` | 284 | 32 | 0/71 | no |
| `Effect_UpdateBurst17` | 284 | 32 | 0/71 | no |
| `Effect_UpdateBurst19` | 284 | 32 | 0/71 | no |
| `MeshPrim_Type12` | 284 | 372 | 0/93 | no |
| `Tile_AddRect` | 284 | 288 | 25/72 | no |
| `Model_LinkNodes` | 288 | 164 | 0/72 | no |
| `MeshPrim_Type15` | 292 | 384 | 0/96 | no |
| `Effect_DrawRingSprite` | 296 | 288 | 2/74 | no |
| `Pad_SendActuator` | 304 | 296 | 2/76 | no |
| `Prim_FillRect` | 304 | 252 | 13/76 | no |
| `Effect_UpdateBurst13` | 308 | 308 | 76/77 | no |
| `Xa_Update` | 312 | 316 | 31/79 | no |
| `MeshPrim_Type21` | 316 | 392 | 1/98 | no |
| `MeshPrim_Type5` | 316 | 392 | 1/98 | no |
| `MeshPrim_Type7` | 316 | 392 | 1/98 | no |
| `RotMatrixZYX` | 320 | 388 | 4/97 | no |
| `Anim_FitStep` | 332 | 336 | 74/84 | no |
| `MeshPrim_Type13` | 332 | 416 | 0/104 | no |
| `CompMatrix` | 352 | 252 | 0/88 | no |
| `MeshPrim_Type8` | 352 | 464 | 0/116 | no |
| `Xa_Play` | 360 | 324 | 5/90 | no |
| `Clip_Open` | 368 | 412 | 0/103 | no |
| `Camera_InitMatch` | 372 | 372 | 89/93 | no |
| `ModelTree_ComposeWorld` | 372 | 308 | 11/93 | no |
| `Object_BuildMatrices` | 380 | 328 | 0/95 | no |
| `PadJudge_FinishBar` | 388 | 436 | 0/109 | no |
| `Archive_OpenToc` | 404 | 408 | 4/102 | no |
| `Bpe_Decompress` | 412 | 488 | 0/122 | no |
| `PadJudge_CountCommandSteps` | 412 | 412 | 11/103 | no |
| `Sprite_DrawMirrored` | 412 | 428 | 3/107 | no |
| `Pose_BlendMatrix` | 416 | 688 | 3/172 | no |
| `MeshPrim_Type9` | 424 | 544 | 0/136 | no |
| `CampaignMap_Load` | 428 | 428 | 93/107 | no |
| `Frame_Begin` | 476 | 488 | 62/122 | no |
| `PointList_Project` | 476 | 568 | 5/142 | no |
| `PolyFT4_DrawScaledCentered_Exe` | 476 | 508 | 2/127 | no |
| `Sfx_PlayInSlot` | 480 | 464 | 9/120 | no |
| `Prim_DrawTexturedQuad` | 500 | 440 | 37/125 | no |
| `Actor_PoseAndDraw` | 516 | 2324 | 24/581 | no |
| `Mesh_LightNormals` | 516 | 644 | 4/161 | no |
| `Clip_SeekFrame` | 532 | 500 | 2/133 | no |
| `Actor_DrawShadow` | 552 | 544 | 55/138 | no |
| `PadJudge_RecognizeCommand` | 568 | 528 | 7/142 | no |
| `Model_DrawReflection` | 596 | 460 | 3/149 | no |
| `Dialog_UpdateYesNo` | 620 | 564 | 6/155 | no |
| `Effect_StartHitA` | 620 | 348 | 0/155 | no |
| `MemCard_Save` | 636 | 552 | 2/159 | no |
| `Sprite3D_DrawFT4` | 640 | 640 | 54/160 | no |
| `Sprite3D_DrawFT4Mirror` | 640 | 640 | 54/160 | no |
| `ModelTree_ComposeRoot` | 644 | 600 | 5/161 | no |
| `Effect_UpdateBurst14` | 652 | 676 | 8/169 | no |
| `Sprite3D_DrawFT4Base` | 668 | 668 | 63/167 | no |
| `Sprite3D_DrawFT4Cam` | 668 | 668 | 66/167 | no |
| `PadJudge_ReadBar` | 708 | 640 | 3/177 | no |
| `Dialog_DrawYesNo` | 716 | 440 | 0/179 | no |
| `Font_DrawText` | 728 | 740 | 3/185 | no |
| `TimTable_Resolve` | 752 | 588 | 2/188 | no |
| `Fever_LoadStep` | 768 | 752 | 15/192 | no |
| `Camera_UpdateAttackTarget` | 784 | 804 | 30/201 | no |
| `Actor_RequestClip` | 796 | 5720 | 1/1430 | no |
| `Exe_FrameUpdateB` | 828 | 808 | 48/207 | no |
| `Actor_LoadCompanion` | 840 | 844 | 11/211 | no |
| `TimTable_LoadCore` | 844 | 684 | 2/211 | no |
| `Camera_BuildView` | 920 | 1016 | 55/254 | no |
| `Game_Main` | 936 | 928 | 120/234 | no |
| `Effect_DrawBurstFan` | 992 | 784 | 45/248 | no |
| `Sprite3D_DrawFT4Rotated` | 1004 | 964 | 10/251 | no |
| `Match_ReplayReset` | 1036 | 576 | 4/259 | no |
| `Mesh_Draw` | 1068 | 612 | 0/267 | no |
| `Actor_LoadModelPackage` | 1132 | 1972 | 4/493 | no |
| `Camera_StartResultShot` | 1164 | 1196 | 25/299 | no |
| `Stage_BuildModel` | 1244 | 1268 | 20/317 | no |
| `Actor_BindData` | 1280 | 1172 | 14/320 | no |
| `Effect_StartBurst` | 1696 | 964 | 3/424 | no |
| `Dialog_DrawFrame` | 1788 | 860 | 2/447 | no |
| `Effect_UpdateHitB` | 2100 | 2132 | 17/533 | no |
| `Exe_FrameUpdateA` | 2100 | 1888 | 51/525 | no |
| `AutoSave_Run` | 2468 | 1844 | 6/617 | no |
| `AutoSave_Enable` | 2508 | 1904 | 38/627 | no |
| `Effect_UpdateHitA` | 2676 | 2356 | 2/669 | no |
| `Effect_DrawBurstRing` | 2980 | 1296 | 5/745 | no |
| `Scene_LoadStep` | 7332 | 5364 | 82/1833 | no |
| `Mesh_BuildPackets` | 7720 | 7324 | 137/1930 | no |
