/*
 * comet_stage.c -- the frame of BAG2 Comet's stage (stage kind 2, BUST2.BIN entry 233 item 0, 801DB1B8): set-up, the
 * script of cues, the order of drawing and the four callbacks the executable calls. Retail reconstruction.
 *
 *   801DB304  CometStage_Setup
 *   801DB5D0  CometStage_Step          reads the song's cues, then runs the effects
 *   801DB7D0  CometStage_Nothing
 *   801DB7D8  CometStage_DrawEffects   after the stage model
 *   801DBC3C  CometStage_TurnNode21
 *   801E3C5C  CometStage_UpdateCallback  (empty)
 *   801E3C64  CometStage_PreDrawCallback
 *   801E3C98  CometStage_PostDrawCallback
 *   801E3CB8  CometStage_InitCallback
 */
#include "comet_stage.h"

extern void (*g_CometFlameTable[3])(void);  /* 801E3E3C {DrawFlame, DrawSmoke, Nothing} */
extern s32 g_CometTurn21;                   /* 801E4444 */
extern u8 g_CometLightColours[];            /* 801E4368 */
extern u8 g_CometLightMatrices[];           /* 801E4374 */
extern u8 g_CometLightParams[];             /* 801E43D4 */

void CometStage_Setup(StageRecordHead *stage)                           /* 801DB304 */
{
    s32 i, k;
    MATRIX *m = &g_StageObject->object[3];

    COPY_ROTATION(m, &g_IdentityMatrix);
    COPY_ROTATION(&g_StageObject->object[4], &g_IdentityMatrix);
    g_StageObject->scale[3].vy = 0x400;
    g_StageObject->scale[4].vy = 0x400;
    g_CometSway.vx = 0x800;
    g_CometSway.vy = 0x800;
    g_CometSway.vz = 0;
    g_StageObject->ot_bias[10] = -0x46;
    g_StageObject->ot_bias[15] = -0x46;
    CometRocket_InitCrash(stage);
    CometDebris_Init();
    CometRocket_InitLaunch();
    CometParade_Init();
    for (i = 0; i < 2; i++)
        for (k = 0; k < 25; k++) CometCannon_InitPuff(&g_CometPuffs[i][k], i);
    for (i = 0; i < 4; i++)
        for (k = 0; k < 8; k++) {
            CometFirework_Init(&g_CometSparks0[i][k], &g_CometShells[i], i, k);
            CometFirework_Init(&g_CometSparks1[i][k], &g_CometShells[i], i, k);
            CometFirework_Init(&g_CometSparks2[i][k], &g_CometShells[i], i, k);
        }
    CometGate_Init();
    CometVisitors_Init();
    CometScreen_Init();
    CometTex_ResetScroll();
    CometSigns_Init();
    CometBulbs_Init();
    CometLamps_Init();
    Comet_801E156C();
    g_CometGateState = 0;
    g_CometSwayOn = 0;
    g_CometCannonState = 0;
    g_CometScreenOn = 0;
    g_CometCrashOn = 0;
    g_CometLaunched = 0;
    g_CometCrashed = 0;
    g_CometUnused6BE8 = 0;
    g_CometVisitorsDone = 0;
    g_CometBarCount = g_BarFrames;
}

void CometStage_Step(StageRecordHead *stage)                            /* 801DB5D0 */
{
    s32 i = 0;

    Comet_801E2C5C();
    Comet_801E2360();
    if (g_StageFeverCueKind >= 0) {
        g_CometScreenOn = 1;
        g_CometBarCount -= g_FrameStep;
        if (g_CometBarCount <= 0) {
            g_CometSwayOn = 1;
            g_CometBarCount = 0;
        }
    }
    if (g_StageFeverCue == 1) {
        if (g_StageFeverCueKind == 0) {
            g_CometCannonState = 1;
            Sfx_Play(0x5207, -1, -1, -1);
        }
        if (g_StageFeverCueKind == 1) g_CometGateState = 1;
    }
    if (g_StageFeverCue == 1 && g_StageFeverCueKind == 2) g_CometCrashOn = 1;
    CometStage_TurnNode21();
    CometCannon_Step();
    Comet_801E15F8();
    if (!g_PauseFlag) {
        CometParade_Step();
    } else {
        CometParade_DrawPaused(&g_CometParade[i]);      /* QUIRK: i is never counted, so only the first is drawn */
    }
    CometLamps_Draw();
    if (g_CometSwayOn == 1) CometStage_Sway();
    CometGate_Step();
    if (g_CometScreenOn == 1) CometScreen_Step();
    if (g_CometCrashOn == 1 && g_CometLaunched == 1) CometRocket_Crash(stage);
    if (g_CometCrashed == 1) CometFirework_Step();
    if (g_CometLaunched == 0) CometRocket_Launch(stage);
}

void CometStage_Nothing(void)                                           /* 801DB7D0 */
{
}

void CometStage_DrawEffects(StageRecordHead *stage)                     /* 801DB7D8 */
{
    /* per state of the crash: which routine of the table draws below and above */
    s32 first[7] = { 2, 2, 0, 0, 2, 2, 0 };
    s32 second[7] = { 2, 2, 2, 2, 1, 1, 2 };

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    if (g_CometCrash.state == 5 && g_CometCrash.timer > 0x46) first[5] = 0;
    g_CometFlameTable[first[g_CometCrash.state]]();
    g_CometFlameTable[second[g_CometCrash.state]]();
    if (g_CometCrash.smoking == 1) {
        if (!g_PauseFlag) CometDebris_Step();
        else CometDebris_Draw();
    }
    if (stage->visible[2] == 1) {
        CometBulbs_StepA();
        CometBulbs_StepB();
    }
    CometSigns_Step();
}

void CometStage_TurnNode21(void)                                        /* 801DBC3C */
{
    StageNode *n = NODE(21);

    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(0x1000 - g_CometTurn21, n->local);
    g_CometTurn21 = (g_CometTurn21 + g_FrameStep * 8) & 0xFFF;
}

void CometStage_UpdateCallback(StageRecordHead *stage)                  /* 801E3C5C */
{
}

void CometStage_PreDrawCallback(StageRecordHead *stage)                 /* 801E3C64 */
{
    CometFloor_Draw();
    CometStage_Step(stage);
    Light_Update();
}

void CometStage_PostDrawCallback(StageRecordHead *stage)                /* 801E3C98 */
{
    CometStage_DrawEffects(stage);
}

u8 *CometStage_InitCallback(u8 *arena)                                  /* 801E3CB8 */
{
    CometStage_Setup(g_StageObject);
    Light_SetStageLights(g_CometLightColours, g_CometLightMatrices, g_CometLightParams);
    return CometFloor_Init(arena);
}
