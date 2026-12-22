/* Retail USA Game Flow (BUST2.BIN entry 4, 8008F6C0): declarations shared by the decompiled routines.
 * Retail reconstruction (2026-11-25): widths and signedness follow the retail loads/stores of each global
 * (lh -> s16, lhu -> u16, lb -> s8, lbu -> u8, lw -> s32). Names are the split's (decomp/game_flow/symbols.csv,
 * main-executable annotations); the linker binds them: resident globals at their USA addresses
 * (undefined_syms_auto.txt), overlay data/BSS at their pinned retail addresses (the data segment). */
#ifndef GAME_FLOW_RETAIL_H
#define GAME_FLOW_RETAIL_H

#include "common.h"
#include "game_flow_types.h"

/* ---- resident executable state ---- */
extern s32 g_GlobalState;            /* 8005E7B4 */
extern s32 g_FlowPhase;              /* 8005E7B8 */
extern s32 g_FlowStep;               /* 8005E7BC */
extern s32 g_FlowSubStep;            /* 8005E7C0 */
extern s32 g_UnknownE6B4;            /* 8005E6B4: set when the match audio is stopped (quit) */
extern s16 g_BeatIndex;              /* 8005F7C0 */
extern s16 g_XaTrackPlaying;         /* 8008A350: -1 when no XA track plays */
extern volatile s32 g_XaClock;

/* ---- overlay / match globals ---- */
extern s16 g_ChartFirstBeatFrame;
extern s16 g_ChartIntroBeats;
extern s16 g_ChartTotalBeats;
extern s16 g_BeatAheadIndex;
extern s16 g_BarFrames;
extern s8 g_PauseChoice;
extern PracticeRecord *g_PracticeRecord;   /* 801CC500 */
extern s16 g_LoopSfxFadeMode;
extern u8 g_LoopSfxFadeTarget;
extern u8 g_LoopSfxFadeEnd;
extern s16 g_LoopSfxFadeElapsed;
extern s16 g_LoopSfxFadeDuration;
extern u8 g_LoopSfxVolume;
extern u8 g_LoopSfxFadeStart;

/* ---- resident executable routines ---- */
void Pad_SetVibration(s32 mode, s32 port, s32 frames);   /* 80022BE4 */
void Sfx_StopAll(void);                                  /* 8002CF88 */
void Sound_SetMixLevel(s32 a, s32 b);
void Sound_CloseBanksFrom(s32 first);

/* ---- batch 2 (2026-11-25) ---- */
extern u8 g_GaugeTime[7];            /* 801CC4F0: practice timing gauge, bar ticks */
extern u8 g_GaugeX[7];               /* 801CC4E8: the same marks in pixels */
extern u8 g_JudgeWindowGood;
extern u8 g_JudgeWindowPerfect;
extern s16 g_BarJudgeOffset;         /* 8005F7CA (read as a byte by the gauge) */
extern MatchSide g_MatchSide[2] __attribute__((aligned(4)));   /* 8005FC18 */
extern SideAnim g_SideAnim[2];       /* 8005E2E8 */
extern u8 g_NextOverlayMode;         /* 80060CC4 */
extern s32 g_NextState;              /* 80060CC0 */
extern u16 g_QueuedBeatSound;        /* 8005F7C2, 0xFFFF = none */
extern s16 g_GameType;               /* 8005E6A4 */
extern s32 g_UnknownE6CC;
extern s32 g_XaWaitStart;
extern u8 g_MatchMusicStarted;
extern s8 g_RetryRequested;
extern u8 g_PracticeCommentPlayed;
extern u32 g_Score[2];
extern s16 g_ScoreTierThresholds[4];
extern s16 g_ChartScoringBeats;
extern u8 *g_PrimNext;               /* 80052E10 */
extern u32 *g_OrderingTableTop;      /* 8006EE74 */

void Frame_EndCleanup(void);
s32 Sfx_PlayInSlot(s32 slot, s32 id, s32 vol_l, s32 vol_r, s32 extra);
s32 Sound_SetReverb(s32 mode, s32 depth_l, s32 depth_r);
s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);

/* ---- batch 3 (2026-11-25) ---- */
extern s8 g_ChallengerFlag;          /* read signed (lb) by VsMatch_Exit */
extern u8 g_StageSkipEnabled;
extern SaveBlock g_Save;             /* 8004F650 */
extern u8 g_MatchWinner;             /* 0 none, else winning side + 1 */
extern s8 g_ActiveSide;
extern s32 g_TotalScore;
extern s8 g_PauseActive;
extern u8 g_BeatTick, g_BeatAheadTick, g_JudgeTick, g_BarTick;
extern u8 g_SceneStage;
extern u32 g_XaStartSnapshot, g_XaStartPos, g_XaCurPos;

s32 Pad_ReadPressedCheckConnected(u32 *pressed);          /* Game Flow 80097384 */
void Xa_RequestFade(s32 frames);
s32 Sfx_Play(s32 id, s32 vol_l, s32 vol_r, s32 extra);
void Xa_ApplyTrackVolume(s32 track);
s32 Xa_Play(s32 track, s32 mode);

/* ---- batch 4 (2026-11-25) ---- */
extern PadState g_Pad[2];            /* 8005FD60 */
extern u16 g_PadStatus[2];           /* low byte 0 = ok, high nibble 4 / 7 = pad type */
extern s32 g_FrameStep;              /* frames per update (read as lw and lhu) */
extern void **g_ChallengerTextSets[]; /* 80052B40 */
extern u8 g_TextSetIndex;            /* 8005E6A6 */
extern ScoreCounter g_ScoreCounter[] __attribute__((aligned(16)));  /* 8009EE50 */
extern void (*LampMeter_Handlers[])(void);   /* 8009EB18 */

s32 Font_DrawText(s32 r, s32 g, s32 b, s32 x, s32 y, s32 font, s32 a6, s32 a7, const char *text);
void Hud_DrawNameLabel(s32 side);
void Hud_DrawScore(s32 x, s32 y, u32 score, ScoreCounter *counter, s32 side);
void Hud_DrawScorePanelP1(void);
void Hud_DrawScorePanelP2(void);
void Hud_DrawAttackStockP1(void);
void Hud_DrawAttackStockP2(void);
void HudPopup_UpdateSide(s32 side, s32 kind);
void Hud_DrawButtonPopup(s32 side);

#endif
