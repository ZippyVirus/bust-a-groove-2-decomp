/*
 * frame_core.c -- the per-frame graphics bookkeeping (Frame_Begin 8002C7F0, Frame_EndCleanup 8002C9CC,
 * Frame_ResetGraphics 8002CA20) and the match camera director Exe_FrameUpdateA 8001361C (Main Executable).
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/frame_core.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Library calls are stubs in the proof (never the GPU / GTE): SetGeomScreen, SetGeomOffset (GTE control registers),
 * ClearOTagR (OT clear by DMA channel 6), SetDispMask, DrawSync. The camera callees of Exe_FrameUpdateA are game
 * routines not decompiled here (stubs: arguments recorded, Random's result scripted).
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

/* ---- Frame_* globals ---- */
extern s32 g_GeomScreenH;               /* 8006EE84: GTE H, 0x180 at reset, kept >= 1 by Exe_FrameUpdateA */
extern s32 g_FrameParity;               /* 8005E7C8 */
extern u32 *g_OTBuffers[2];             /* 8006EE68: the two main OTs (4096 buckets + OT[-1]) */
extern u32 g_OTBufferA[];               /* 80062E48: OT 0; OT 1 is 0x6000 bytes on (80068E48) */
extern s32 g_OTParity;                  /* 8006EE90: the parity the OTs of this frame belong to (name Speculative) */
extern u32 *g_OrderingTable;            /* 8006EE88: this frame's main OT */
extern u32 g_OTTopTables[2][4];         /* 8006EE48: the 4-entry top tables (drawn after the main OT) */
extern u32 *g_OrderingTableTop;         /* 8006EE74 */
extern u32 *g_DrawOTHead[2];            /* 8005E7D0: OT + 0x3FFC (the last bucket) handed to DrawOTagEnv */
extern u32 *g_DrawTopHead[2];           /* 8005E698: top table + 0xC */
extern s32 g_DisplayFrames;             /* 8006EE70: frames since Frame_ResetGraphics, saturating (name Likely) */
extern s32 g_FrameStep;                 /* 8006EE8C: VBlanks this frame stands for (0 while paused or before display) */
extern s32 g_VBlanksPerFrame;           /* 8005E6BC: written by Game_Main */
extern s32 g_GlobalState;               /* 8005E7B4 */
extern u8  g_Paused;                    /* 8005E7C4 */
extern s32 g_MatchTimer;                /* 8006EE78: VBlanks summed over the unpaused frames */
extern s32 g_FrameCounter;              /* 8006EE80: unpaused frames */
extern u8  g_FrameCounterWrapped;       /* 8006EE7C: set for the frame g_FrameCounter wraps to 0 */

void SetGeomScreen(s32 h);                    /* 8004609C */
int  SetGeomOffset(s32 x, s32 y);             /* 8004607C */
void ClearOTagR(u32 *ot, s32 n);              /* 80048474 */
void SetDispMask(s32 on);                     /* 80047EF0 */
int  DrawSync(s32 mode);                      /* 80047F88 */
void PrimBuffer_Reset(void);                  /* 8002D650 */

/* 8002C7F0 Frame_Begin, Confirmed. GTE H; this parity's main OT cleared in reverse (OT[-1] included, 0x1001 entries)
 * and its top table (4); the draw heads for Game_Main; the packet buffer. Display: the screen is unmasked when the
 * frame counter since the reset reaches 2 (3 in the global states 11, 15, 19, 23, 25), then the counter goes on
 * (saturating at -1). Paused: no step; else the step is the VBlank count and the match timer / frame counter run. */
void Frame_Begin(void)
{
    s32 n;

    SetGeomScreen(g_GeomScreenH);
    {
        s32 p = g_FrameParity;
        u32 *ot = g_OTBuffers[p];

        g_OTParity = p;
        g_OrderingTable = ot;
        ClearOTagR(ot - 1, 0x1001);
    }
    g_OrderingTableTop = g_OTTopTables[g_OTParity];
    ClearOTagR(g_OrderingTableTop, 4);
    {
        s32 p = g_FrameParity;

        g_DrawOTHead[p] = (u32 *)((u8 *)g_OrderingTable + 0x3FFC);
        g_DrawTopHead[p] = (u32 *)((u8 *)g_OrderingTableTop + 0xC);
    }
    PrimBuffer_Reset();
    if (g_DisplayFrames == 0)
        g_FrameStep = 0;
    else
        g_FrameStep = g_VBlanksPerFrame;
    if (g_GlobalState == 11 || g_GlobalState == 15 || g_GlobalState == 19 || g_GlobalState == 23
        || g_GlobalState == 25) {
        if (g_DisplayFrames == 3)
            SetDispMask(1);
    } else {
        if (g_DisplayFrames == 2)
            SetDispMask(1);
    }
    n = g_DisplayFrames;
    g_DisplayFrames = n + 1;
    if (n + 1 == 0)
        g_DisplayFrames = n;
    g_FrameCounterWrapped = 0;
    if (g_Paused == 0) {
        g_MatchTimer += g_FrameStep;
        if (++g_FrameCounter == 0)
            g_FrameCounterWrapped = 1;
    } else {
        g_FrameStep = 0;
    }
}

/* 8002D650 PrimBuffer_Reset, Confirmed: the frame's drawing commands go into one of two buffers of 0x4B80 bytes. The GPU still
 * reads the other one. */
extern u8 g_PrimBuffers[2][0x4B80];     /* 80080BA8 */
extern u8 *g_PrimNext;                  /* 80052E10: where the next command goes */
void PrimBuffer_Reset(void)
{
    g_PrimNext = g_PrimBuffers[g_FrameParity];
}

/* 8002C9CC Frame_EndCleanup, name Likely: the screen masked, this parity's draw heads cleared (Game_Main draws
 * nothing for it), the GPU drained. Returns DrawSync(0)'s result. */
int Frame_EndCleanup(void)
{
    SetDispMask(0);
    g_DrawOTHead[g_FrameParity] = 0;
    g_DrawTopHead[g_FrameParity] = 0;
    return DrawSync(0);
}

/* 8002CA20 Frame_ResetGraphics, Confirmed: counters and flags 0, the two OT buffers, H 0x180, the screen masked, the
 * geometry offset (256, 120). Returns SetGeomOffset's result. */
int Frame_ResetGraphics(void)
{
    g_DisplayFrames = 0;
    g_MatchTimer = 0;
    g_FrameCounter = 0;
    g_FrameCounterWrapped = 0;
    g_Paused = 0;
    g_OTBuffers[0] = g_OTBufferA;
    g_OTBuffers[1] = (u32 *)((u8 *)g_OTBufferA + 0x6000);
    g_GeomScreenH = 0x180;
    SetDispMask(0);
    return SetGeomOffset(0x100, 0x78);
}

/* ---- Exe_FrameUpdateA ---- */
typedef struct { s32 w[4]; } CamShot;   /* a 16-byte camera shot record (eye / target words; layout not needed here) */

extern s32 g_CameraPhase;               /* 8005E4CC: 0 before the intro shot, 1 intro, 2 match (name Speculative) */
extern s16 g_ChartIntroBeats;           /* 8005FBCC */
extern s16 g_BeatAheadIndex;            /* 8005FBDA */
extern s32 g_CameraMode;                /* 8005E520 (Game Flow's g_WaitCondE520): 0..4 picks the camera driver */
extern CamShot g_CamShotA;              /* 8005E538 */
extern CamShot g_CamShotB;              /* 8005E4A8 */
extern CamShot g_CamShotIntroA;         /* 8005E4F0: g_CamShotA when the intro ends */
extern CamShot g_CamShotIntroB;         /* 8005E550 */
extern CamShot g_CamShotSavedA;         /* 8005E338: A / B kept while a solo shot runs */
extern CamShot g_CamShotSavedB;         /* 8005E348 */
extern u16 g_GameType;                  /* 8005E6A4: 3..5 = no match camera (lhu) */
extern u8  g_SectionTurn;               /* 8005FB4A: 0 none, 1 P1, 2 P2, 3 both */
extern u8  g_AttackShotOwner;           /* 8005E525: 1 P1, 2 P2, 3 both */
extern u8  g_AttackShotHold;            /* 8005E44E */
extern u8  g_MatchSideAttack[];         /* 8005FC44: MatchSide +0x2C (stride 0x32: P2 8005FC76) */
extern u8  *g_StageObject;              /* 8008A2C8: +0 stage kind (5, 11 special) */
extern s8  g_Stage11Side;               /* 801EA08C: stage 11 overlay byte */
extern s16 g_SoloShotBeat;              /* 8005E424: beat a solo shot started, 0 none */
extern s32 g_PrevSectionTurn;           /* 8005E41C */
extern u8  g_MatchFinished;             /* 8005FC02 */
extern u8  g_BeatTick;                  /* 8005FB40 */
extern s16 g_SectionBeatsLeft;          /* 8005FB48 */
extern u8  g_NextSectionType;           /* 8005FC0D */
extern s16 g_ChartTotalBeats;           /* 8005FCA2 */
extern s16 g_BeatIndex;                 /* 8005F7C0 */
extern s16 *g_ChartCursor;              /* 8005FBAC */
extern u8  g_SoloShotStages[];          /* 8004F2EC: [stage kind * 3 + variant] != 0: solo shots on that stage */
extern u8  g_SoloShotVariant;           /* 8005E426 */
extern s16 g_SoloShotSwap[2];           /* 8005E458: [1] beat of a mirrored solo shot (name Speculative) */
extern u8  g_ResultPosesStarted;        /* 8005FBCA */
extern u8  g_FeverStarted;              /* 8005FC81 */
extern u8  g_BeatShotsOn;               /* 8005FB64 (name Speculative) */
extern s8  g_CameraEffectOn;            /* 8005E3E8 (name Speculative) */
extern u32 g_PrevSectionBeatsLeft;      /* 8005E420 */
extern u8  g_PrevResultPoses;           /* 8005E419 */
extern u8  g_PrevFeverStarted;          /* 8005E418 */
extern u8  g_FeverMode;                 /* 8005FBB0 */
extern u8  g_CameraShotTable[];         /* 8004F2E8 */
extern s32 g_CameraFocus;               /* 8005E4BC: -1 each frame (name Speculative) */
extern s32 g_CameraShake;               /* 8005E4C8 */
extern u8  g_CameraDefaultPath[];       /* 80052020 */

void Stage_RunUpdate(void);                                   /* 8002F1A8 */
void Camera_IntroStart(void);                              /* 80016BA8 (name Speculative) */
u32  Random(void);                                         /* 80018068 */
void FUN_800180E4(void *shot);                             /* 800180E4 */
void FUN_800183E8(void);                                   /* 800183E8 */
void FUN_80016E0C(void *shot);                             /* 80016E0C */
void Camera_StartResultShot(const u8 *table, void *shot);  /* 8001525C */
void Camera_FeverShots(const u8 *table, void *shot);       /* 800156E8 */
void FUN_80015BC0(const u8 *table, void *shot);            /* 80015BC0 */
void Camera_PlayPath(s32 a, s32 b, const void *path);      /* 8001467C */
void FUN_80014628(void);                                   /* 80014628 */
void FUN_80014A6C(s32 a, s32 b);                           /* 80014A6C */
void FUN_80014F54(s32 a, s32 b, s32 c);                    /* 80014F54 */
void FUN_800185AC(void);                                   /* 800185AC */
void Camera_ApplyShake(void);                              /* 8001510C */
void Camera_BuildView(void);                               /* 80017A50 */

static void copy_shot(CamShot *d, const CamShot *s)
{
    s32 a = s->w[0], b, c, e;

    d->w[0] = a;
    b = s->w[1];
    c = s->w[2];
    e = s->w[3];
    d->w[1] = b;
    d->w[2] = c;
    d->w[3] = e;
}

/* 8001361C Exe_FrameUpdateA, the per-frame match camera director, Likely. Intro shot, then (outside game types 3..5)
 * the attack shot owner from the two sides' attack state, solo-turn shots (stage table, beat 5 before the turn),
 * result / Fever shots, the previous-frame copies; then the camera driver of g_CameraMode, the shake and
 * Camera_BuildView. `shot` is a 16-byte frame buffer the shot routines fill (never initialised here). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 51 of 525 words, 212 bytes shorter;
 * open: no exact form found yet. */
void Exe_FrameUpdateA(void)
{
    u8 shot[16];

    Stage_RunUpdate();
    if (g_CameraPhase == 0 && (!(g_BeatAheadIndex < g_ChartIntroBeats) || g_CameraMode == 0)) {
        g_CameraPhase = 1;
        Camera_IntroStart();
    }
    if (g_CameraPhase == 1 && g_CameraMode == 0) {
        g_CameraPhase = 2;
        copy_shot(&g_CamShotIntroA, &g_CamShotA);
        copy_shot(&g_CamShotIntroB, &g_CamShotB);
    }
    if ((u32)(g_GameType - 3) < 3)
        goto camera;

    if ((g_SectionTurn == 0 || g_SectionTurn == 3) && g_AttackShotOwner == 0) {
        if (g_MatchSideAttack[0] != 0) {
            if (g_MatchSideAttack[0x32] != 0) {
                g_AttackShotOwner = 3;
                g_AttackShotHold = 0;
            } else {
                g_AttackShotOwner = 1;
                g_AttackShotHold = 30;
                if (*g_StageObject == 11 && g_Stage11Side == 0)
                    g_AttackShotHold = 25;
            }
        } else if (g_MatchSideAttack[0x32] != 0) {
            g_AttackShotOwner = 2;
            g_AttackShotHold = 30;
            if (*g_StageObject == 11 && g_Stage11Side != 0)
                g_AttackShotHold = 25;
        }
    }
    if (*g_StageObject != 11 && *g_StageObject != 5) {
        if (g_SoloShotBeat != 0) {
            if (g_PrevSectionTurn != g_SectionTurn && g_MatchFinished == 0 && (u32)(g_SectionTurn - 1) < 2) {
                g_SoloShotBeat = 0;
                copy_shot(&g_CamShotA, &g_CamShotSavedA);
                copy_shot(&g_CamShotB, &g_CamShotSavedB);
            }
        } else if (g_BeatTick != 0 && g_AttackShotOwner == 0) {
            int start = 0;

            if (g_SectionBeatsLeft == 5 && g_SectionTurn == 3 && (u32)(g_NextSectionType - 1) < 2) {
                start = 1;
            } else if (g_BeatIndex < g_ChartTotalBeats - 5 && g_NextSectionType == 0 && g_ChartCursor[0] >= 0) {
                s16 next = g_ChartCursor[1];
                u32 kind = (u32)(next << 16) >> 24;

                if ((next >= 0 && kind == 1) || (next >= 0 && kind == 2)) {
                    s16 cur = g_ChartCursor[0];
                    int left = g_SectionBeatsLeft;

                    if (cur >= 0) {
                        if ((u16)(cur & 0xFF) + left == 5)
                            start = 1;
                    } else if (left == 5) {          /* 80013A3C: unreachable (cur >= 0 was tested above) */
                        start = 1;
                    }
                }
            }
            if (start && g_SoloShotStages[g_SoloShotVariant + *g_StageObject * 3] != 0) {
                g_SoloShotBeat = g_BeatIndex;
                if (Random() & 1)
                    g_SoloShotSwap[1] = g_BeatIndex;
                copy_shot(&g_CamShotSavedA, &g_CamShotA);
                copy_shot(&g_CamShotSavedB, &g_CamShotB);
            }
        }
    }
    if (g_SoloShotSwap[1] != 0 && g_ChartIntroBeats < g_BeatIndex && g_PrevSectionTurn != g_SectionTurn
        && (u32)(g_SectionTurn - 1) < 2)
        g_SoloShotSwap[1] = 0;

    if (g_AttackShotOwner == 0) {
        if (g_ResultPosesStarted != 0)
            goto effects;
        if (g_FeverStarted == 0 && g_SectionTurn != 1 && g_SectionTurn != 2)
            goto beat_shots;
    }
    if (g_ResultPosesStarted != 0 || g_FeverStarted != 0 || g_SectionTurn != 0)
        goto effects;
beat_shots:
    if (g_BeatShotsOn != 0 && g_BeatIndex < g_ChartTotalBeats - 9)
        FUN_800180E4(shot);
effects:
    if (g_CameraEffectOn != 0)
        FUN_800183E8();
    if ((g_PrevSectionTurn != g_SectionTurn
         || ((u32)(g_PrevSectionTurn - 1) < 2 && (u8)(g_PrevSectionTurn - 1) < 2
             && g_PrevSectionBeatsLeft < (u32)(s32)g_SectionBeatsLeft))
        && g_MatchFinished == 0 && g_BeatIndex < g_ChartTotalBeats - 3)
        FUN_80016E0C(shot);
    if (g_ResultPosesStarted != 0 && g_PrevResultPoses == 0)
        Camera_StartResultShot(g_CameraShotTable, shot);
    if (g_FeverStarted != 0) {
        if (g_FeverMode == 1)
            Camera_FeverShots(g_CameraShotTable, shot);
        else if (*g_StageObject != 11)
            FUN_80015BC0(g_CameraShotTable, shot);
    }
    {
        u8 poses = g_ResultPosesStarted, fever = g_FeverStarted, turn = g_SectionTurn;
        s16 left = g_SectionBeatsLeft;

        g_PrevResultPoses = poses;
        g_PrevFeverStarted = fever;
        g_PrevSectionTurn = turn;
        g_PrevSectionBeatsLeft = (u32)(s32)left;
    }
camera:
    g_CameraFocus = -1;
    if (g_CameraMode == 1)
        Camera_PlayPath(0, 0, g_CameraDefaultPath);
    else if (g_CameraMode == 0)
        FUN_80014628();
    else if (g_CameraMode == 2)
        FUN_80014A6C(0, 0);
    else if (g_CameraMode == 4)
        FUN_80014F54(0, 0, 0);
    FUN_800185AC();
    if (g_CameraShake > 0)
        Camera_ApplyShake();
    if (g_GeomScreenH < 1)
        g_GeomScreenH = 1;
    Camera_BuildView();
}
