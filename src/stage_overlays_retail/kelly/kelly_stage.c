/*
 * kelly_stage.c -- the frame of BAG2 Kelly's stage, the city street (BUST2.BIN entry 236 item 0, 801DB1B8): set-up, the
 * cues and the four callbacks the executable calls. Retail reconstruction.
 *
 *   801DBEEC  KellyStage_Setup
 *   801DC140  KellyStage_PreDraw
 *   801DC160  KellyStage_PostDraw        after the stage model
 *   801DC1C0  KellyStage_Cues            starts effects, then runs those whose flag is set
 *   801DC334  KellyStage_SetRig          the dancers' place in the street
 *   801DC3B8  KellyStage_EventCamera     asks the match camera for its special shots
 *   801E6734  KellyStage_UpdateCallback, 801E673C PreDrawCallback, 801E6770 PostDrawCallback, 801E6790 InitCallback
 */
#include "kelly_stage.h"

extern s8 g_StageFeverCueKind;              /* 8005FC03 */
extern u8 g_StageFeverCue;                  /* 8005FC82 */
extern u8 g_HypeLevelUpTick;                /* 8005FC90 */
extern u8 g_HypeVoiceTick;                  /* 8005FC91 */
extern u8 g_HypeShotRequest;                /* 8005FC93 */
extern s8 g_HypeShotLevel;                  /* 8005FBBF */
extern u8 g_8005FCA0;                       /* 8005FCA0 */
extern u8 g_8005FBC4;                       /* 8005FBC4 */
extern s16 g_KellyPuppetState;              /* 801E7504 */
extern CVECTOR g_KellyLightColours[3];      /* 801E6804 */
extern MATRIX g_KellyLightMatrices[3];      /* 801E6810 */
extern LightParam g_KellyLightParams[3];    /* 801E6870 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 147 of 149 words, same size; retail clears the list of sparks from its end, the C from its start. */
s32 KellyStage_Setup(void)                                              /* 801DBEEC */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR v;
    s32 i;

    for (i = 0; i < 64; i++) g_KellySparks[63 - i].on = 0;
    for (i = 0; i < g_StageObject->roots; i++) {
        g_StageObject->object[i].t[0] = g_StageObject->origin[i].vx;
        g_StageObject->object[i].t[1] = g_StageObject->origin[i].vy;
        g_StageObject->object[i].t[2] = g_StageObject->origin[i].vz;
    }
    g_StageObject->ot_bias[24] = -300;
    g_StageObject->ot_bias[31] = -300;
    g_StageObject->ot_bias[13] = -300;
    KellyPath_Init();
    setVector(&v, mesh->v[22].vx >> 2, mesh->v[22].vy >> 2, mesh->v[22].vz >> 2);
    KellyManhole_Init(&g_KellyManholes[0], &v);
    setVector(&v, mesh->v[23].vx >> 2, mesh->v[23].vy >> 2, mesh->v[23].vz >> 2);
    KellyManhole_Init(&g_KellyManholes[1], &v);
    g_StageObject->draw[4] = 0;
    g_StageObject->draw[5] = 0;
    g_StageObject->draw[10] = 0;
    KellyStage_SetRig();
    KellySigns_Init();
    KellyGlows_Init();
    g_KellyFlags = KS_HELICOPTER;
    g_KellyHelicopter.state = 0;
    KellyHelicopter_Step();
    KellyHelicopter_Step();
    g_StageObject->scale[2].vx = 0x400;
    g_StageObject->scale[2].vy = 0x400;
    g_StageObject->scale[2].vz = 0x400;
    return 1;
}

s32 KellyStage_PreDraw(StageRecordHead *stage)                          /* 801DC140 */
{
    KellyStage_EventCamera();
    return 1;
}

s32 KellyStage_PostDraw(StageRecordHead *stage)                         /* 801DC160 */
{
    KellyStage_Cues();
    KellySigns_Draw();
    KellyGlows_Draw();
    KellyScenery_Draw();
    if (!(g_KellyFlags & KS_CAR)) KellyLights_Step();
    KellyStage_SetRig();
    return 1;
}

s32 KellyStage_Cues(void)                                               /* 801DC1C0 */
{
    s32 i;

    if (g_StageFeverCue == 1) {
        switch (g_StageFeverCueKind) {
        case 0:
            g_KellyLightShow.state = 0;
            g_KellyFlags |= KS_LIGHTS;
            break;
        case 1:
            g_KellyFlags |= KS_MANHOLES;
            g_KellyManholes[0].state = 2;
            for (i = 1; i < 2; i++) g_KellyManholes[i].state = 1;
            break;
        case 2:
            g_KellyPuppetState = 0;
            g_KellyFlags = (g_KellyFlags | KS_PUPPET) & ~KS_LIGHTS;
            break;
        case 3:
            g_KellyCarRun.state = 0;
            g_KellyFlags |= KS_CAR;
            break;
        }
    }
    if (g_KellyFlags & KS_LIGHTS) KellyLightShow_Step();
    KellyManholes_Step();
    if (g_KellyFlags & KS_HELICOPTER) KellyHelicopter_Step();
    if (g_KellyFlags & KS_PUPPET) KellyPuppet_Step();
    if (g_KellyFlags & KS_CAR) KellyCar_Step();
    return 1;
}

s32 KellyStage_SetRig(void)                                             /* 801DC334 */
{
    MATRIX m;

    COPY_ROTATION(&m, &g_IdentityMatrix);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 3000;
    Side_SetBaseMatrix(0, &m);
    Side_SetBaseMatrix(1, &m);
    Stage_SetRigMatrix(&m);
    return 1;
}

/* A rise of the hype level asks for the hype shot. The four cues choose event shots 27 to 30, each 4 beats long. */
s32 KellyStage_EventCamera(void)                                        /* 801DC3B8 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;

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
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 27;
            g_StageLookTarget.on = 0;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 1:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 28;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 2:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 29;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        case 3:
            g_StageEventShotType = 0;
            g_StageEventShotLen = 0x400;
            g_StageEventShotSlot = 30;
            g_StageLookTarget.on = 1;
            g_8005FB6E = 0;
            g_StageRigOff = 1;
            break;
        }
    }
    if (g_StageEventCue == 3) {
        MATRIX *m = &g_StageObject->object[3];

        VEC_SET(SVECTOR, (SVECTOR *)&g_StageLookTarget, m->t[0], m->t[1], m->t[2])
    }
    if (g_StageEventCue == 2) {
        VEC_SET(SVECTOR, (SVECTOR *)&g_StageLookTarget, mesh->v[29].vx >> 2, mesh->v[29].vy >> 2, mesh->v[29].vz >> 2)
    }
    if (g_StageEventCue == 1) {
        VEC_SET(SVECTOR, (SVECTOR *)&g_StageLookTarget, mesh->v[22].vx >> 2, mesh->v[22].vy >> 2, mesh->v[22].vz >> 2)
    }
    return 1;
}

void KellyStage_UpdateCallback(StageRecordHead *stage)                  /* 801E6734 */
{
}

void KellyStage_PreDrawCallback(StageRecordHead *stage)                 /* 801E673C */
{
    KellyFloor_Draw();
    KellyStage_PreDraw(stage);
    Light_Update();
}

void KellyStage_PostDrawCallback(StageRecordHead *stage)                /* 801E6770 */
{
    KellyStage_PostDraw(stage);
}

u8 *KellyStage_InitCallback(u8 *arena)                                  /* 801E6790 */
{
    u8 *end;

    Light_SetStageLights(g_KellyLightColours, g_KellyLightMatrices, g_KellyLightParams);
    end = KellyFloor_Init(arena);
    KellyStage_Setup();
    return end;
}
