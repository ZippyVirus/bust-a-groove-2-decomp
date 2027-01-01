<!-- MANUALLY MAINTAINED, except the per-function table, which was generated from
     annotations.json, raw/*/_index.csv and readable/ on 2026-10-22. -->
# Coverage and unresolved regions

Addresses: `symbols.csv` and the table below give retail addresses. `retail_ledger.csv` gives the places in our own C
build (`game_flow_retail`), which are different for most routines: `LampMeter_Init` is at 8008F864 in the retail
overlay and at 8008F7E8 in the build. Never use the ledger to find a routine in the retail game.

## Summary

| | Game Flow |
| --- | --- |
| Functions before this task (Studio) | 98, none named |
| Functions now | 99 (adds `HudPopup_JitterNone` `80091F38`, a table-referenced `jr ra`) |
| Named / commented / prototyped | 99 / 99 / 99 |
| Confidence of role | 11 Confirmed, 86 Likely, 2 Unknown |
| Decompile failures (Studio, linked) | 0, 0 |
| Code bytes inside function bodies | 61 604 of 61 628 (`8008F864..8009E91F`) |
| Data labels applied | 94 (jump tables, strings, glyph/route/command tables) |
| Globals named | 155 for this overlay (8 Confirmed, 104 Likely, 43 Unknown), plus 30 shared main-exe globals |
| Main-exe routines named (shared file) | 74 (35 Confirmed, 30 Likely, 9 Unknown) |
| CE change sites | 18, all documented (FLOW.md) |
| Bytes changed by this task | none (all four Studio programs verified; `edits.json` unchanged) |

Every function has readable C, re-checked by a reviewer against the pseudocode and,
where the pseudocode was ambiguous, the instructions. Reviewers fixed these real
discrepancies before release:

- **Pop-up letters (`HudPopup_UpdateGlyphs`):** they swing to the midpoint, not past it.
- **Store widths:** two were corrected.
- **SetDrawTPage:** a spurious 5th argument was removed.
- **`0x8005E6B4`:** it is a word store.
- **Button pop-up trigger:** it fires on a perfect bar.
- **Unsigned compares:** the loop-sound and gauge comparisons are unsigned.
- **Phase vs step:** a merge-time rename had swapped the two words; this was repaired in every file.

None of this is runtime-tested.

## Code not inside any function

| Range | Status |
| --- | --- |
| `800962EC`, `800976D4`, `800976DC` | three empty functions (`jr ra; nop`), referenced by nothing in Game Flow or the main executable. Probably compiled-out stubs. Not created as functions. |

## Entries proposed by auto-analysis and rejected

`raw/linked/_analysis_extra_functions.csv` lists seven addresses
(`8008FAC4`, `80091C30`, `80091D5C`, `80095C6C`, `8009636C`, `8009638C`, `800963D0`).
Each is the target of a main-executable `jal` into the shared overlay window
`0x8008F6C0..` that belongs to a *different* overlay (they fall mid-function here).
They are not Game Flow entries; the linked export removes them and keeps the
authoritative entry list.

## Data map

| Range | Contents |
| --- | --- |
| `8008F6C0..8008F863` | jump tables (`switchdataD_…` from Studio, now named `*_JumpTable`/`*JT`) and strings (RETRY/QUIT, CONTROLLER, etc.) |
| `8008F864..8009E91F` | code |
| `8009E920..8009EDFA` | tables: pop-up glyph definitions, lamp-meter handlers, route secret/branch tables, command pair tables, CPU timing tables, voice tables, special-clip map, Practice HUD columns |
| `8009EE00..8009F3BC` | overlay BSS after the image: `g_ResultBannerTimer`, `g_ScorePanelFx`, `g_AttackStockAnim`, `g_ScoreCounter`, `g_ButtonPopup`, `g_LampMeter`, `g_HudPopups` |
| `801CC4D0..801CC50B` | scratch RAM in the overlay window above Game Flow (continue timer, stage-skip flag, gauge points, Practice record pointer, ...) |

## Unresolved and uncertain

- **Text inside HUD images:** the banner and pop-up words come from glyph repeat
  patterns only (e.g. "COOL!", "FEVER TIME"). Check them visually before relying on
  them.
- **Unknown meanings:**
  - **Struct fields:** `MatchSide` +0x24 has no reader in Game Flow or the main executable
    (probably a stage/character overlay). Resolved 2026-11-06 (BATTLE.md, types header):
    `SideAnim` +0x00 window_open, +0x04 last_read_clock, +0x0E just_flash, +0x12 pressed
    final button; `MatchSide` +0x04 is the command's final button; +0x22/+0x2D Likely; +0x30 is CE.
  - **Lamp meter:** resolved 2026-11-19 (BATTLE.md §9): a match is three equal column counts; it gives the
    side(s) whose word completed it 8 double-point bars once per song. Still open: the writer of −1 to
    `g_LampMatchPlayers` (outside Game Flow, the stage overlay).
  - **Main-exe globals:** `g_ScorePanelPulse`, `g_DanceRateTotal`, `g_BigMoveCount`, `g_JustCommandTotal`, `g_SceneParam304/310/314`, the XA driver words `0x8008A34C/58`.
  - **Main-exe routines:** all named on 2026-11-06 (`Match_LoadSharedArchive`,
    `Camera_InitMatch`, `PadJudge_ResetSides`, `PadJudge_OpenWindow`, `Actor_StartEffect`). The
    pad judgement cluster `80011700..800120BC` is differential-tested against retail
    (`tools/test_pad_judge_decomp.py`).
- **Likely retail bugs and quirks** (documented in the readable C, not changed):
  - Specials `0x41..0x50` with `(cmd-0x41)&3 == 3` set their used flag in
    `special_used_b`, so `special_used_c` is never set.
  - The lamp direction `0xFF` is read unsigned.
  - Word types 0..2 read unrelated bytes for a target.
  - The Practice record buffer has no bound check.
  - `Command_SelectNext` has unclamped band scans.
- **Game type 3 = Practice** and the state-30 meaning are Likely, not verified.
- **Character-specific branches** (ids 6, 7, 10, 11, 14, 15) are keyed by id; names for ids
  12–17 remain Likely.

## Per-function table

### Game Flow

| Address | Name | Bytes | Studio raw | Linked raw | Readable C | Confidence |
| --- | --- | --- | --- | --- | --- | --- |
| 8008F864 | LampMeter_Init | 472 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 8008FA3C | LampMeter_Update | 2940 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800905B8 | LampMeter_UpdateMatchFinale | 2288 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 80090EA8 | PolyFT4_DrawRotScaledCentered | 640 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Confirmed |
| 80091128 | HudPopup_ResetSide | 196 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800911EC | HudPopup_UpdateSide | 844 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 80091538 | HudPopup_Spawn | 112 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800915A8 | HudPopup_StartMissText | 52 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800915DC | HudPopup_LayoutGlyphs | 284 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800916F8 | HudPopup_DrawMissText | 184 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800917B0 | HudPopup_DrawGlyphs | 292 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800918D4 | HudPopup_DrawGlyph | 292 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 800919F8 | PolyFT4_DrawScaledCenteredY85 | 520 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Confirmed |
| 80091C00 | HudPopup_JitterGlyph | 96 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Likely |
| 80091F38 | HudPopup_JitterNone | 8 | ok | ok | game_flow/hud_lamp_meter_and_popups.c | Confirmed |
| 80091F40 | HudPopup_InitGlyphs | 344 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80092098 | HudPopup_UpdateGlyphs | 1164 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80092524 | HudPopup_DrawSpinningGlyph | 756 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80092818 | Hud_DrawJitterWord | 504 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80092A10 | Hud_DrawBanner_80092A10 | 280 | ok | ok | game_flow/hud_words_banners_panels.c | Unknown |
| 80092B28 | Hud_DrawBanner_80092B28 | 284 | ok | ok | game_flow/hud_words_banners_panels.c | Unknown |
| 80092C44 | Hud_DrawStageNumber | 324 | ok | ok | game_flow/hud_words_banners_panels.c | Confirmed |
| 80092D88 | Continue_DrawCountdown | 240 | ok | ok | game_flow/hud_words_banners_panels.c | Confirmed |
| 80092E78 | Continue_DrawGameOver | 320 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80092FB8 | Result_DrawLose1P | 552 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 800931E0 | Result_DrawWin1P | 548 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093404 | Result_DrawP1Wins | 540 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093620 | Result_DrawP2Wins | 544 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093840 | Result_DrawDraw | 276 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093954 | Hud_ResetMatchState | 384 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093AD4 | Hud_DrawMatchOverlay | 460 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093CA0 | Hud_DrawBothSides | 232 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 80093D88 | Hud_DrawNameLabel | 540 | ok | ok | game_flow/hud_words_banners_panels.c | Confirmed |
| 80093FA4 | Hud_DrawScorePanelP1 | 344 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 800940FC | Hud_DrawScorePanelP2 | 336 | ok | ok | game_flow/hud_words_banners_panels.c | Likely |
| 8009424C | Hud_UpdateScorePanelColors | 1164 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800946D8 | Hud_ScoreColorForScore | 1132 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80094B44 | Hud_DrawScore | 1216 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80095004 | Hud_DrawAttackStockP1 | 492 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800951F0 | Hud_DrawAttackStockP2 | 484 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800953D4 | Hud_AnimateAttackStock | 332 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80095520 | PolyGT4_DrawGradientRect | 484 | ok | ok | game_flow/hud_score_and_match_setup.c | Confirmed |
| 80095704 | PolyGT4_DrawGradientRectMirrored | 496 | ok | ok | game_flow/hud_score_and_match_setup.c | Confirmed |
| 800958F4 | Hud_DrawButtonPopup | 1692 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80095F90 | RetryMenu_Draw | 860 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800962F4 | Match_Prepare | 944 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800966A4 | Match_Update | 552 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 800968CC | Campaign_RecordClearUnlocks | 396 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80096A58 | Match_StopAudio | 60 | ok | ok | game_flow/hud_score_and_match_setup.c | Likely |
| 80096A94 | GameFlow_FinishMatch | 880 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80096E04 | GameFlow_Update | 1208 | ok | ok | game_flow/flow_pause_sound_gauge.c | Confirmed |
| 800972BC | GameFlow_Init | 200 | ok | ok | game_flow/flow_pause_sound_gauge.c | Confirmed |
| 80097384 | Pad_ReadPressedCheckConnected | 248 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 8009747C | Pause_CheckOpen | 176 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 8009752C | Pause_UpdateMenu | 384 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800976AC | Dancer_StartVibration | 40 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800976E4 | LoopSfx_StartPair | 148 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097778 | LoopSfx_FadeSwell | 60 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800977B4 | LoopSfx_FadeUp | 64 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800977F4 | LoopSfx_FadeDown | 64 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097834 | LoopSfx_UpdateFade | 632 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097AAC | Sfx_PlayQueuedOnBeat | 104 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097B14 | Hiro_PlayVoice | 300 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097C40 | TimingGauge_BuildTimes | 88 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097C98 | TimingGauge_ScaleToPixels | 112 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097D08 | TimingGauge_TimeToX | 152 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80097DA0 | Hud_DrawCommandFrame | 608 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098000 | TimingGauge_Draw | 468 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800981D4 | Hud_DrawCommandRow | 1084 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098610 | Hud_AddResetDrawMode | 152 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800986A8 | Score_UpdateTier | 152 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098740 | Match_StartMusic | 244 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098834 | Match_WaitIntroTime | 48 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098864 | Match_WaitBeatIndex | 48 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 80098894 | Match_WaitBeatPassed | 56 | ok | ok | game_flow/flow_pause_sound_gauge.c | Likely |
| 800988CC | MatchEnd_DecideWinner | 1592 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80098F04 | MatchEnd_WaitIdleAndBranch | 280 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009901C | FeverTime_Begin | 372 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80099190 | FeverTime_Update | 224 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80099270 | Match_SetExitPhase | 16 | ok | ok | game_flow/match_end_vs_practice.c | Confirmed |
| 80099280 | Command_SelectNext | 1224 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80099748 | Match_ResetState | 596 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009999C | Chart_Load | 448 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80099B5C | VsMatch_LoadScene | 612 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 80099DC0 | Cpu_AdvanceCommandInput | 664 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009A058 | Match_UpdateFrame | 13628 | ok | ok | game_flow/match_update_frame.c | Likely |
| 8009AD30 | (D6 of Match_UpdateFrame) | 6348 | ok | ok | match_judge/match_judge.c (compiled, differential-tested 2026-11-17) | Confirmed |
| 8008F864, 8008FA3C, 800905B8, 80099280, 8009DB04, 8009DDE0, 80091C00 | LampMeter_Init, LampMeter_Update, LampMeter_UpdateMatchFinale, Command_SelectNext, Practice_DrawHud, PracticeResult_DrawAndInput, HudPopup_JitterGlyph | 11,520 | ok | ok | match_judge/*.c (compiled, differential-tested 2026-11-18) | Confirmed |
| 80091128..800919F4, 80091F40..80092814, 80093954..80093D84 | HudPopup_ResetSide, _UpdateSide, _Spawn, _StartMissText, _LayoutGlyphs, _DrawMissText, _DrawGlyphs, _DrawGlyph, _InitGlyphs, _UpdateGlyphs, _DrawSpinningGlyph, Hud_ResetMatchState, Hud_DrawMatchOverlay, Hud_DrawBothSides | 5,596 | ok | ok | match_judge/hud_popups.c (compiled, differential-tested 2026-11-18) | Confirmed |
| 80096E04, 800966A4, 800988CC, 80098F04, 80099190, 8009E5D0, 8009E2F0, 80097834 | GameFlow_Update, Match_Update, MatchEnd_DecideWinner, MatchEnd_WaitIdleAndBranch, FeverTime_Update, Practice_Update, PracticeResult_Update, LoopSfx_UpdateFade | 5,792 | ok | ok | match_judge/match_flow.c (compiled, differential-tested 2026-11-18) | Confirmed |
| 80097384, 8009747C, 8009752C | Pad_ReadPressedCheckConnected, Pause_CheckOpen, Pause_UpdateMenu | 808 | ok | ok | match_judge/retry_menu.c (compiled, differential-tested 2026-11-18) | Confirmed |
| 80096A58, 800976E4..80097833, 80097AAC, 80097B14, 800986A8, 80098740..800988CB, 8009D594..8009D823, 8009DD08..8009DDDF, 8009E568, 80092D88 | Match_StopAudio, LoopSfx_StartPair/FadeSwell/FadeUp/FadeDown, Sfx_PlayQueuedOnBeat, Hiro_PlayVoice, Score_UpdateTier, Match_StartMusic, Match_WaitIntroTime/BeatIndex/BeatPassed, VsMatch_Exit/Update/Init, PracticeResult_StartReplayMusic/WaitReplayEnd/ResetChoice, Practice_ExitToMenu, Continue_DrawCountdown | 2,564 | ok | ok | match_judge/match_flow.c (compiled, differential-tested 2026-11-18) | Confirmed |
| 80090EA8 | PolyFT4_DrawRotScaledCentered | 640 | ok | ok | match_judge/lamp_meter.c lamp() (folded in, differential-tested 2026-11-18) | Confirmed |
| 8009D594 | VsMatch_Exit | 200 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009D65C | VsMatch_Update | 348 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009D7B8 | VsMatch_Init | 108 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009D824 | Practice_LoadScene | 736 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009DB04 | Practice_DrawHud | 516 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009DD08 | PracticeResult_StartReplayMusic | 160 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009DDA8 | PracticeResult_WaitReplayEnd | 44 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009DDD4 | PracticeResult_ResetChoice | 12 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009DDE0 | PracticeResult_DrawAndInput | 1296 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009E2F0 | PracticeResult_Update | 632 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009E568 | Practice_ExitToMenu | 104 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009E5D0 | Practice_Update | 732 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
| 8009E8AC | Practice_Init | 116 | ok | ok | game_flow/match_end_vs_practice.c | Likely |
