/*
 * tsutomu_guns.c -- the three guns of BAG2 Tsutomu's stage (objects 1..3, nodes 15..17) and their shots at the targets,
 * the vertices of node 35. Retail reconstruction.
 *
 *   801DE4F0  TsutomuGuns_Step
 *   801DE530  TsutomuGuns_Start          801E1FF0, the steps: a lid (node 4) opens and shuts, then the guns come out
 *   801DE7E8  TsutomuGuns_Open
 *   801DE868  TsutomuGuns_Shut
 *   801DE96C  TsutomuGuns_Show
 *   801DEA98  TsutomuGuns_Wait
 *   801DEAB4  TsutomuGuns_Grow
 *   801DEB78  TsutomuGuns_End
 *   801DEBB4  TsutomuShot_Step
 *   801DEC00  TsutomuShot_Start          801E200C, the steps of one gun's shot
 *   801DEC7C  TsutomuShot_Draw
 *   801DECD8  TsutomuShot_Swell
 *   801DED38  TsutomuShot_Fire
 *   801DEF28  TsutomuShot_Recoil
 *   801DEFB8  TsutomuShot_End
 */
#include "tsutomu_stage.h"

typedef s32 (*GunsStep)(StageRecordHead *stage);
typedef s32 (*ShotStep)(StageRecordHead *stage, s32 gun);
extern GunsStep g_TsutomuGunsSteps[7];      /* 801E1FF0 */
extern ShotStep g_TsutomuShotSteps[6];      /* 801E200C */

s32 TsutomuGuns_Step(StageRecordHead *stage)                            /* 801DE4F0 */
{
    g_TsutomuGunsSteps[g_TsutomuGuns.state](stage);
    return 1;
}

s32 TsutomuGuns_Start(StageRecordHead *stage)                           /* 801DE530 */
{
    g_StageObject->draw[15] = 0;
    g_StageObject->draw[16] = 0;
    g_StageObject->draw[17] = 0;
    stage->object[1] = g_IdentityMatrix;
    stage->object[1].t[0] = stage->origin[1].vx;
    stage->object[1].t[1] = stage->origin[1].vy;
    stage->object[1].t[2] = stage->origin[1].vz;
    stage->object[2] = g_IdentityMatrix;
    stage->object[2].t[0] = stage->origin[2].vx;
    stage->object[2].t[1] = stage->origin[2].vy;
    stage->object[2].t[2] = stage->origin[2].vz;
    stage->object[3] = g_IdentityMatrix;
    stage->object[3].t[0] = stage->origin[3].vx;
    stage->object[3].t[1] = stage->origin[3].vy;
    stage->object[3].t[2] = stage->origin[3].vz;
    stage->scale[1].vx = 0x300;
    stage->scale[1].vy = 0x300;
    stage->scale[1].vz = 2;
    stage->scale[3].vx = 0x300;
    stage->scale[3].vy = 0x300;
    stage->scale[3].vz = 2;
    stage->scale[2].vx = 0x300;
    stage->scale[2].vy = 0x300;
    stage->scale[2].vz = 2;
    g_StageObject->ot_bias[3] = 800;
    g_TsutomuGuns.time = 0;
    g_TsutomuGuns.state++;
    return 1;
}

s32 TsutomuGuns_Open(StageRecordHead *stage)                            /* 801DE7E8 */
{
    RotMatrixX(g_TsutomuGuns.time, stage->node[4].local);
    g_TsutomuGuns.time += 2;
    if (g_TsutomuGuns.time > 90) g_TsutomuGuns.state++;
    TsutomuStage_DrawRope(6, 9, 10, 12);
    return 1;
}

s32 TsutomuGuns_Shut(StageRecordHead *stage)                            /* 801DE868 */
{
    g_TsutomuGuns.time -= 10;
    RotMatrixX(g_TsutomuGuns.time, stage->node[4].local);
    if (g_TsutomuGuns.time < -84) {
        MATRIX *m;

        g_TsutomuGuns.time = 0;
        g_TsutomuGuns.state++;
        m = stage->node[4].local;
        COPY_ROTATION(m, &g_IdentityMatrix);
        RotMatrixX(0x800, stage->node[4].local);
        g_StageObject->ot_bias[3] = 400;
        Sfx_Play(22, -1, -1, -1);
    }
    TsutomuStage_DrawRope(6, 9, 10, 12);
    return 1;
}

s32 TsutomuGuns_Show(StageRecordHead *stage)                            /* 801DE96C */
{
    g_TsutomuGuns.time = 0;
    g_TsutomuGuns.state++;
    g_StageObject->draw[15] = 1;
    g_StageObject->draw[16] = 1;
    g_StageObject->draw[17] = 1;
    g_StageObject->ot_bias[15] = 200;
    g_StageObject->ot_bias[16] = 200;
    g_StageObject->ot_bias[17] = 200;
    stage->object[1].t[2] += 100;
    stage->object[2].t[2] += 100;
    stage->object[3].t[2] += 100;
    CompMatrix(&stage->object[1], &g_TsutomuGunTurn[0], &stage->object[1]);
    CompMatrix(&stage->object[2], &g_TsutomuGunTurn[1], &stage->object[2]);
    CompMatrix(&stage->object[3], &g_TsutomuGunTurn[2], &stage->object[3]);
    return 1;
}

s32 TsutomuGuns_Wait(StageRecordHead *stage)                            /* 801DEA98 */
{
    g_TsutomuGuns.state++;
    return 1;
}

s32 TsutomuGuns_Grow(StageRecordHead *stage)                            /* 801DEAB4 */
{
    g_StageObject->ot_bias[15] = 400;
    g_StageObject->ot_bias[16] = 400;
    g_StageObject->ot_bias[17] = 400;
    stage->scale[1].vz += 0x60;
    stage->scale[3].vz += 0x60;
    stage->scale[2].vz += 0x60;
    g_TsutomuGuns.time++;
    g_TsutomuGuns.state += (((stage->scale[2].vz >> 9) & 1) + ((stage->scale[2].vz >> 8) & 1)) >> 1;
    return 1;
}

s32 TsutomuGuns_End(StageRecordHead *stage)                             /* 801DEB78 */
{
    g_TsutomuShots[0].state = 0;
    g_TsutomuShots[1].state = 0;
    g_TsutomuShots[2].state = 0;
    g_TsutomuFlags ^= TS_GUNS;
    g_TsutomuShotLoud = 0x7F;
    g_TsutomuFlags |= TS_SHOT0 | TS_SHOT1 | TS_SHOT2 | TS_GUNS_OUT;
    return 1;
}

s32 TsutomuShot_Step(StageRecordHead *stage, s32 gun)                   /* 801DEBB4 */
{
    g_TsutomuShotSteps[g_TsutomuShots[gun].state](stage, gun);
    return 1;
}

s32 TsutomuShot_Start(StageRecordHead *stage, s32 gun)                  /* 801DEC00 */
{
    stage->object[gun + 1].t[0] = stage->origin[gun + 1].vx;
    stage->object[gun + 1].t[1] = stage->origin[gun + 1].vy;
    stage->object[gun + 1].t[2] = stage->origin[gun + 1].vz;
    g_TsutomuShots[gun].state++;
    g_TsutomuShots[gun].time = 0;
    return 1;
}

s32 TsutomuShot_Draw(StageRecordHead *stage, s32 gun)                   /* 801DEC7C */
{
    stage->scale[gun + 1].vz -= 0x50;
    g_TsutomuShots[gun].time++;
    g_TsutomuShots[gun].state += (g_TsutomuShots[gun].time >> 3) & 1;
    return 1;
}

s32 TsutomuShot_Swell(StageRecordHead *stage, s32 gun)                  /* 801DECD8 */
{
    stage->scale[gun + 1].vx = 0x400;
    stage->scale[gun + 1].vy = 0x400;
    stage->scale[gun + 1].vz = 0x400;
    g_TsutomuShots[gun].time = 0;
    g_TsutomuShots[gun].state++;
    return 1;
}

s32 TsutomuShot_Fire(StageRecordHead *stage, s32 gun)                   /* 801DED38 */
{
    StageMesh *targets = NODE(GUN_TARGETS)->mesh;
    SVECTOR spark, pos, way;
    s32 i;

    g_TsutomuShots[gun].time++;
    g_TsutomuShots[gun].state += g_TsutomuShots[gun].time & 1;
    if (g_TsutomuShots[gun].state == 4) {
        pos.vx = targets->v[gun].vx;
        pos.vy = targets->v[gun].vy;
        pos.vz = targets->v[gun].vz;
        way.vx = 0;
        way.vy = 0;
        way.vz = 400;
        if (g_TsutomuShotLoud > 0) {
            if (g_TsutomuShotLoud == 0x7F) Sfx_Play(0x5301, -1, -1, -1);
            else Sfx_Play(0x5302, -1, -1, -1);
            g_TsutomuShotLoud = -1;
        }
        ApplyMatrixSV(&g_TsutomuGunTurn[gun], &way, &way);
        TsutomuFlyer_Add(&pos, way.vx, way.vy, way.vz);
        for (i = 0; i < 8; i++) {
            spark.vx = targets->v[gun].vx + (rand() & 0xFF) - 0x80;
            spark.vy = targets->v[gun].vy + (rand() & 0xFF) - 0x80;
            spark.vz = targets->v[gun].vz + 20;
            TsutomuSpark_Add(&spark, 0, (rand() & 3) + 15, 15, 3);
        }
    }
    return 1;
}

s32 TsutomuShot_Recoil(StageRecordHead *stage, s32 gun)                 /* 801DEF28 */
{
    stage->scale[gun + 1].vx -= 0x40;
    stage->scale[gun + 1].vy -= 0x40;
    stage->scale[gun + 1].vz -= 0x40;
    g_TsutomuShots[gun].time++;
    g_TsutomuShots[gun].state += (g_TsutomuShots[gun].time >> 2) & 1;
    return 1;
}

s32 TsutomuShot_End(StageRecordHead *stage, s32 gun)                    /* 801DEFB8 */
{
    g_TsutomuShots[gun].state = 0;
    g_TsutomuShots[gun].time = 0;
    g_TsutomuFlags ^= TS_SHOT0 << gun;
    stage->scale[gun + 1].vx = 0x300;
    stage->scale[gun + 1].vy = 0x300;
    stage->scale[gun + 1].vz = 0x300;
    stage->object[1].t[0] = stage->origin[1].vx;
    stage->object[2].t[0] = stage->origin[2].vx;
    stage->object[3].t[0] = stage->origin[3].vx;
    stage->object[1].t[2] = stage->origin[1].vz;
    stage->object[2].t[2] = stage->origin[2].vz;
    stage->object[3].t[2] = stage->origin[3].vz;
    g_TsutomuShotLoud = 0x40;
    return 1;
}
