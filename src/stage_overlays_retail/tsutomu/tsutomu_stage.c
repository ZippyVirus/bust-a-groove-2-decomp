/*
 * tsutomu_stage.c -- the frame of BAG2 Tsutomu's stage (BUST2.BIN entry 244 item 0, 801DB1B8): set-up, the cues, the
 * platform the dancers stand on and the four callbacks the executable calls. Retail reconstruction.
 *
 *   801DBA94  TsutomuStage_Setup
 *   801DBE48  TsutomuStage_Update
 *   801DBEA4  TsutomuStage_PreDraw
 *   801DBEC4  TsutomuStage_PostDraw      after the stage model
 *   801DBFD8  TsutomuStage_Cues          starts effects, then runs those whose flag is set
 *   801DC458  TsutomuStage_EventCamera   asks the match camera for its special shots
 *   801DC620  TsutomuStage_SetRig        puts the dancers on the platform
 *   801DC6DC  TsutomuStage_Float         moves the platform
 *   801E1CE0  TsutomuStage_UpdateCallback, 801E1D00 PreDrawCallback, 801E1D20 PostDrawCallback, 801E1D40 InitCallback
 */
#include "tsutomu_stage.h"

extern u8 g_StageEventCamBusy;              /* 8005E524 */
extern u8 g_ResultPhase;                    /* 8005FC06 */
extern s8 g_StageFeverCueKind;              /* 8005FC03 */
extern u8 g_StageFeverCue;                  /* 8005FC82 */
extern u8 g_HypeLevelUpTick;                /* 8005FC90 */
extern u8 g_HypeVoiceTick;                  /* 8005FC91 */
extern u8 g_HypeShotRequest;                /* 8005FC93 */
extern s8 g_HypeShotLevel;                  /* 8005FBBF */
extern u8 g_8005FCA0;                       /* 8005FCA0 */
extern u8 g_8005FBC4;                       /* 8005FBC4 */
extern u8 g_TsutomuLightColours[];          /* 801E1DA8 */
extern u8 g_TsutomuLightMatrices[];         /* 801E1DB4 */
extern u8 g_TsutomuLightParams[];           /* 801E1E14 */

u8 *TsutomuStage_Setup(u8 *arena)                                       /* 801DBA94 */
{
    StageMesh *targets = NODE(GUN_TARGETS)->mesh;
    SVECTOR gun, aim;
    u8 *end;
    s32 i;

    g_TsutomuFlags = 0;
    g_TsutomuUnused3214 = 0;
    g_TsutomuUnused3218 = 0;
    end = TsutomuMesh_Init(arena);
    TsutomuChain_Init();
    g_StageObject->draw[15] = 0;
    g_StageObject->draw[16] = 0;
    g_StageObject->draw[17] = 0;
    g_StageObject->draw[19] = 0;
    g_StageObject->draw[18] = 0;
    g_StageObject->draw[28] = 0;
    g_StageObject->draw[29] = 0;
    g_StageObject->draw[30] = 0;
    g_StageObject->draw[31] = 0;
    g_StageObject->draw[32] = 0;
    g_StageObject->draw[33] = 0;
    g_StageObject->draw[34] = 0;
    for (i = 0; i < g_StageObject->nodes; i++) g_StageObject->ot_bias[i] = 400;
    g_StageObject->ot_bias[18] = 200;
    g_StageObject->ot_bias[28] = 50;
    g_StageObject->ot_bias[29] = 200;
    g_StageObject->ot_bias[30] = 200;
    g_StageObject->ot_bias[31] = 200;
    g_StageObject->ot_bias[32] = 200;
    g_StageObject->ot_bias[33] = 200;
    g_StageObject->ot_bias[34] = 200;
    g_StageObject->ot_bias[21] = 0;
    g_StageObject->ot_bias[14] -= 100;
    g_StageObject->ot_bias[52] -= 100;
    g_StageObject->object[4].t[0] = 0;
    g_StageObject->object[4].t[1] = 0;
    g_StageObject->object[4].t[2] = 0;
    for (i = 0; i < 3; i++) {
        gun.vx = g_StageObject->object[i + 1].t[0];
        gun.vy = g_StageObject->object[i + 1].t[1];
        gun.vz = g_StageObject->object[i + 1].t[2];
        TsutomuStage_Aim(&aim, &gun, &targets->v[i]);
        g_TsutomuGunTurn[i] = g_IdentityMatrix;
        RotMatrix(&aim, &g_TsutomuGunTurn[i]);
    }
    memset(g_TsutomuFlyers, 0, sizeof g_TsutomuFlyers);
    memset(&g_TsutomuFloat, 0, sizeof g_TsutomuFloat);
    g_TsutomuFloat.vx = g_StageObject->origin[5].vy;
    g_TsutomuFloat.vy = 0;
    g_TsutomuFloat.vz = 0;
    TsutomuStage_SetRig();
    TsutomuConfetti_Init();
    memset(g_TsutomuSparks, 0, sizeof g_TsutomuSparks);
    return end;
}

s32 TsutomuStage_Update(StageRecordHead *stage)                         /* 801DBE48 */
{
    if (g_ResultPhase) {
        g_TsutomuFlags |= TS_CONFETTI;
        if (g_StageEventCamBusy) g_TsutomuFlags &= ~TS_CONFETTI;
        TsutomuStage_Float();
    }
    TsutomuStage_SetRig();
    return 1;
}

s32 TsutomuStage_PreDraw(StageRecordHead *stage)                        /* 801DBEA4 */
{
    TsutomuStage_EventCamera();
    return 1;
}

s32 TsutomuStage_PostDraw(StageRecordHead *stage)                       /* 801DBEC4 */
{
    MATRIX m;

    TsutomuStage_Cues(stage);
    TsutomuSparks_Draw();
    TsutomuFlyers_Draw();
    TsutomuSky_Draw((g_CameraPos[1] + g_StageObject->rig.t[1]) >> 6);
    if (g_CameraPos[2] >= 0) TsutomuLamps_Draw();
    if (g_StageObject->visible[5]) {
        TsutomuStage_FloorMatrix(&m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        TsutomuStage_DrawWall(23, 22, 26, 27, 4);
        TsutomuStage_DrawWall(23, 22, 27, 25, 4);
        TsutomuStage_DrawWall(23, 22, 25, 24, 4);
        if (g_CameraPos[1] > 0) TsutomuMesh_Draw();
    }
    return 1;
}

s32 TsutomuStage_Cues(StageRecordHead *stage)                           /* 801DBFD8 */
{
    if (g_StageFeverCue == 1) {
        switch (g_StageFeverCueKind) {
        case 0:
            g_StageObject->draw[19] = 1;
            g_StageObject->draw[18] = 1;
            g_TsutomuJump.state = 0;
            g_TsutomuJump.time = 0;
            *stage->node[1].local = g_IdentityMatrix;
            *stage->node[0].local = g_IdentityMatrix;
            TsutomuMover_Init(&g_TsutomuJumper);
            g_TsutomuJumper.m.t[1] = -7000;
            g_TsutomuFlags ^= TS_JUMP;
            break;
        case 1:
            g_TsutomuBolts.state = 0;
            g_TsutomuBolts.time = 0;
            g_TsutomuFirework.state = 0;
            g_TsutomuGuns.state = 0;
            g_TsutomuFlags = (g_TsutomuFlags | (TS_BOLTS | TS_FIREWORK)) ^ TS_GUNS;
            break;
        case 2:
            g_StageObject->draw[28] = 1;
            g_StageObject->draw[29] = 1;
            g_StageObject->draw[30] = 1;
            g_StageObject->draw[31] = 1;
            g_StageObject->draw[32] = 1;
            g_StageObject->draw[33] = 1;
            g_StageObject->draw[34] = 1;
            g_TsutomuDragon.state = 0;
            g_TsutomuDragon.time = 0;
            g_TsutomuFlags ^= TS_DRAGON;
            break;
        }
    }
    if (g_HypeLevel == 2 && (g_MatchFrameCount & 0x3F) == 0 && (g_TsutomuFlags & TS_GUNS_OUT)) {
        if (rand() & 3) {
            g_TsutomuShots[0].state = 0;
            g_TsutomuFlags |= TS_SHOT0;
        }
        if (rand() & 1) {
            g_TsutomuShots[1].state = 0;
            g_TsutomuFlags |= TS_SHOT1;
        }
        if (rand() & 3) {
            g_TsutomuShots[2].state = 0;
            g_TsutomuFlags |= TS_SHOT2;
        }
        if ((rand() & 7) && !(g_TsutomuFlags & TS_FIREWORK)) {
            g_TsutomuFirework.state = 0;
            g_TsutomuFlags |= TS_FIREWORK;
        }
    }
    if (g_TsutomuFlags & TS_CONFETTI) {
        if (g_MatchFrameCount & 1) TsutomuConfetti_Add();
        TsutomuConfetti_Setup();
        TsutomuConfetti_Draw();
    }
    if (g_TsutomuFlags & TS_JUMP) TsutomuJump_Step(stage);
    if (g_TsutomuFlags & TS_GUNS) TsutomuGuns_Step(stage);
    if (g_TsutomuFlags & TS_BOLTS) TsutomuBolts_Step(stage);
    if (g_TsutomuFlags & TS_FIREWORK) TsutomuFirework_Step(stage);
    if (g_TsutomuFlags & TS_SHOT0) TsutomuShot_Step(stage, 0);
    if (g_TsutomuFlags & TS_SHOT1) TsutomuShot_Step(stage, 1);
    if (g_TsutomuFlags & TS_SHOT2) TsutomuShot_Step(stage, 2);
    if (g_TsutomuFlags & TS_DRAGON) TsutomuDragon_Step(stage);
    return 1;
}

/* A rise of the hype level asks for the hype shot. The three cues choose event shot 27, 28 or 29, each 8 beats long. */
s32 TsutomuStage_EventCamera(void)                                      /* 801DC458 */
{
    if (g_HypeLevelUpTick == 1) {
        g_HypeShotRequest = 1;
        g_HypeShotLevel = g_HypeLevel;
    }
    if (g_HypeVoiceTick != 0) {
        g_8005FBC4 = 1;
        g_8005FCA0 = 1;
    }
    if (g_StageEventCueChanged == 1) {
        switch (g_StageEventCue) {
        case 0:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 27;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 1:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 28;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 2:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x800;
            g_StageEventShotSlot = 29;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 0;
            break;
        }
    }
    if (g_StageEventCue == 0) {
        MATRIX *m = &g_StageObject->object[4];

        VEC_SET(SVECTOR, (SVECTOR *)&g_StageLookTarget, m->t[0], m->t[1], m->t[2])
    }
    if (g_StageEventCue == 2) {
        VEC_SET(SVECTOR, (SVECTOR *)&g_StageLookTarget, g_TsutomuChain.head.vx, g_TsutomuChain.head.vy, g_TsutomuChain.head.vz)
    }
    return 1;
}

s32 TsutomuStage_SetRig(void)                                           /* 801DC620 */
{
    MATRIX m;

    COPY_ROTATION(&m, NODE(21)->local);
    m.t[0] = g_StageObject->object[5].t[0];
    m.t[1] = g_StageObject->object[5].t[1];
    m.t[2] = g_StageObject->object[5].t[2];
    Side_SetBaseMatrix(0, &m);
    Side_SetBaseMatrix(1, &m);
    Stage_SetRigMatrix(&m);
    return 1;
}

s32 TsutomuStage_Float(void)                                            /* 801DC6DC */
{
    s16 sine = SIN(g_TsutomuFloat.vy);
    s16 cosine = COS(g_TsutomuFloat.vy);
    MATRIX *m = NODE(21)->local;

    COPY_ROTATION(m, &g_IdentityMatrix);
    RotMatrixY(g_TsutomuFloat.vy, NODE(21)->local);
    g_StageObject->object[5].t[0] = g_StageObject->origin[5].vz * sine >> 12;
    g_StageObject->object[5].t[1] = g_TsutomuFloat.vx + (0x1000 - COS(g_TsutomuFloat.vz));
    g_StageObject->object[5].t[2] = g_StageObject->origin[5].vz * cosine >> 12;
    if (g_TsutomuFlags & TS_TURN_DONE) {
        g_StageObject->object[5].t[0] = SIN(g_TsutomuFloat.pad) >> 4;
        g_TsutomuFloat.pad += g_FrameStep << 1;
    } else if (g_HypeLevel == 2 && abs(g_TsutomuFloat.vy - 0x1000) < 8) {
        g_TsutomuFloat.vy += (0x1000 - g_TsutomuFloat.vy) >> 1;
        if (g_TsutomuFloat.vy == 0x1000) g_TsutomuFlags |= TS_TURN_DONE;
    } else {
        g_TsutomuFloat.vy = (g_TsutomuFloat.vy + (g_FrameStep << (g_HypeLevel >> 1))) & 0xFFF;
    }
    if (g_TsutomuFlags & TS_LIFT_DONE) {
        g_StageObject->object[5].t[1] = g_TsutomuFloat.vx + (0x1000 - COS(0x800)) + (SIN(g_TsutomuFloat.pad) >> 6);
        g_TsutomuFloat.pad += g_FrameStep << 1;
    } else if (g_HypeLevel == 2 && abs(g_TsutomuFloat.vz - 0x800) < 8) {
        g_TsutomuFloat.vz += (0x800 - g_TsutomuFloat.vz) >> 1;
        if (g_TsutomuFloat.vz == 0x800) g_TsutomuFlags |= TS_LIFT_DONE;
    } else {
        g_TsutomuFloat.vz = (g_TsutomuFloat.vz + (g_FrameStep << (g_HypeLevel >> 1))) & 0xFFF;
    }
    return 1;
}

void TsutomuStage_UpdateCallback(StageRecordHead *stage)                /* 801E1CE0 */
{
    TsutomuStage_Update(stage);
}

void TsutomuStage_PreDrawCallback(StageRecordHead *stage)               /* 801E1D00 */
{
    TsutomuStage_PreDraw(stage);
}

void TsutomuStage_PostDrawCallback(StageRecordHead *stage)              /* 801E1D20 */
{
    TsutomuStage_PostDraw(stage);
}

u8 *TsutomuStage_InitCallback(u8 *arena)                                /* 801E1D40 */
{
    Light_SetStageLights(g_TsutomuLightColours, g_TsutomuLightMatrices, g_TsutomuLightParams);
    return TsutomuStage_Setup(arena);
}
