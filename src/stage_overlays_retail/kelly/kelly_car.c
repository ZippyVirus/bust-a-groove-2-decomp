/*
 * kelly_car.c -- cue 3 of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): object 3 comes along the street by a
 * script, is hit, loses eight pieces, spins and bursts into sparks. Retail reconstruction.
 *
 *   801DEA18  KellyCar_Step
 *   801DEA58  KellyCar_Start         801E6C30, the steps
 *   801DEC40  KellyCar_Drive             runs the script once per vblank
 *   801DF10C  KellyCar_Fade
 *   801DF1E4  KellyCar_Smoke
 *   801DF2DC  KellyCar_DrawLamps
 */
#include "kelly_stage.h"

#define CRASH 19                /* the command of the script from which on the car spins */

typedef s32 (*CarStep)(void);

extern KellyCommand g_KellyCarScript[24];   /* 801E6974 */
extern CarStep g_KellyCarSteps[4];          /* 801E6C30 */
extern u8 g_KellyPiecePictures[8];          /* 801E6C40 */
extern KellyMover g_KellyCar;               /* 801E8334 */
extern s32 g_CameraPos[3];                  /* 8005E538 */
extern LightParam g_KellyLightParams[3];    /* 801E6870 */
extern LightParam g_LightTargetParam[3];    /* 80060710 */
extern s32 g_LightTimeA[3];                 /* 800607B8 */
extern s32 g_LightElapsedA[3];              /* 800608A0 */

s32 KellyCar_DrawLamps(void);                                     /* 801DF2DC */

#define CAR g_StageObject->object[3]

s32 KellyCar_Step(void)                                                 /* 801DEA18 */
{
    g_KellyCarSteps[g_KellyCarRun.state]();
    return 1;
}

s32 KellyCar_Start(void)                                                /* 801DEA58 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR from, to, aim;
    MATRIX *m;

    g_StageObject->draw[10] = 1;
    KellyMover_Init(&g_KellyCar);
    m = &g_KellyCar.m;
    m->t[0] = g_StageObject->origin[3].vx;
    m->t[1] = g_StageObject->origin[3].vy;
    m->t[2] = g_StageObject->origin[3].vz;
    m->t[0] += (mesh->v[22].vx >> 2) + g_StageObject->origin[3].vx;
    { s32 y_ = 0; m->t[1] += y_; }
    m->t[2] += (mesh->v[22].vz >> 2) + g_StageObject->origin[3].vz;
    CAR.t[0] = g_KellyCar.m.t[0];
    CAR.t[1] = g_KellyCar.m.t[1];
    CAR.t[2] = g_KellyCar.m.t[2];
    setVector(&from, g_KellyCar.m.t[0], g_KellyCar.m.t[1], g_KellyCar.m.t[2]);
    setVector(&to, mesh->v[22].vx >> 2, mesh->v[22].vy >> 2, mesh->v[22].vz >> 2);
    aim = KellyStage_Aim(&from, &to);
    g_KellyCar.rot = aim;
    VEC_SET(SVECTOR, &g_KellyCar.rot, 0, -g_KellyCar.rot.vy, 0)
    g_KellyCarRun.state++;
    KellyLights_Step();
    g_StageObject->ot_bias[31] = 0;
    return 1;
}

s32 KellyCar_Drive(void)                                                /* 801DEC40 */
{
    SVECTOR v, d;
    s32 result, i, k;
    KellyPiece *p;
    MATRIX *m;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        result = KellyMover_Run(&g_KellyCar, &g_KellyCarScript[g_KellyCar.next]);
        if (result == 0) {
            g_KellyCarRun.time = 0;
            g_KellyCarRun.state++;
            g_StageObject->ot_bias[31] = -300;
            for (k = 0; k < 64; k++) {
                v.vx = CAR.t[0] + (rand() & 0xFF) - 0x7F;
                v.vy = CAR.t[1] + (rand() & 0xFF) - 0x7F;
                v.vz = CAR.t[2] + (rand() & 0xFF) - 0x7F;
                KellySpark_Add(&v, -(rand() & 0x3F), (rand() & 0x1F) + 0x1F, -(rand() & 0x3F), 1, -300);
            }
            break;
        }
        if (result > 90) switch (result) {
        case 0x5B:
            Sfx_Play(0x5400, -1, -1, -1);
            break;
        case 0x5C:
            Sfx_Play(0x5401, -1, -1, -1);
            break;
        case 0x5D:
            Sfx_Play(0x5402, -1, -1, -1);
            break;
        case 0x5E:
            Sfx_Play(0x5403, -1, -1, -1);
            break;
        case 0x5F:
            Sfx_Play(0x5404, -1, -1, -1);
            break;
        case 0x60:
            Sfx_Play(0x5405, -1, -1, -1);
            break;
        }
        if (g_KellyCar.next == CRASH) {
            g_StageObject->ot_bias[10] = -300;
            memset(g_KellyPieces, 0, sizeof g_KellyPieces);
            setVector(&d, 0, 0, 0);             /* worked out and never used */
            d.vx -= CAR.t[0];
            d.vy -= CAR.t[1];
            d.vz -= CAR.t[2];
            d.vx >>= 4;
            d.vy >>= 4;
            d.vz >>= 4;
            for (k = 0, p = g_KellyPieces; k < 8; k++, p++) {
                p->vel.vx += p->vel.vx + (rand() & 0x3F) - 0x1F;
                p->vel.vy += p->vel.vy + (rand() & 0x7F) + 0xA0;
                p->vel.vz += p->vel.vz - (rand() & 0x7F);
                VEC_SET(SVECTOR, &p->pos, CAR.t[0] + (rand() & 0x3FF) - 0x1FF, CAR.t[1] + (rand() & 0x3FF) - 0x1FF,
                        CAR.t[2] + (rand() & 0x3FF) - 0x1FF)
                p->picture = g_KellyPiecePictures[k];
                p->angle = rand() & 0x1FF;
                p->on = 1;
            }
        }
    }
    m = NODE(10)->local;
    COPY_ROTATION(m, &g_KellyCar.m);
    if (g_KellyCar.next >= CRASH) {
        RotMatrixY((g_KellyCar.time - g_KellyCarScript[CRASH].time) * -32, NODE(10)->local);
        g_CameraPos[1] += (rand() & 0x3F) - 0x1F;
        KellyPieces_Draw();
        KellyLights_Flash();
    } else {
        KellyLights_Step();
    }
    CAR.t[0] = g_KellyCar.m.t[0];
    CAR.t[1] = g_KellyCar.m.t[1];
    CAR.t[2] = g_KellyCar.m.t[2];
    KellyCar_DrawLamps();
    return 1;
}

s32 KellyCar_Fade(void)                                                 /* 801DF10C */
{
    s32 i;

    g_KellyCarRun.time++;
    if (g_KellyCarRun.time > 8) {
        g_KellyCarRun.time = 0;
        g_KellyCarRun.state++;
        for (i = 1; i < 3; i++) {
            g_LightTargetParam[i].c = g_KellyLightParams[i].c;
            g_LightElapsedA[i] = 0;
            g_LightTimeA[i] = 1;
        }
    }
    KellyPieces_Draw();
    KellyLights_Flash();
    return 1;
}

s32 KellyCar_Smoke(void)                                                /* 801DF1E4 */
{
    SVECTOR v;

    if ((g_MatchFrameCount & 7) == 0) {
        v.vx = CAR.t[0] - (rand() & 0x3FF);
        v.vy = CAR.t[1] + (rand() & 0xFF);
        v.vz = CAR.t[2] - (rand() & 0x3FF);
        KellySpark_Add(&v, -(rand() & 0xF), rand() & 0x1F, -(rand() & 0xF), 1, -300);
    }
    KellyPieces_Draw();
    KellyLights_Step();
    return 1;
}

s32 KellyCar_DrawLamps(void)                                            /* 801DF2DC */
{
    SVECTOR a, b;

    if (g_StageObject->visible[3]) {
        SetRotMatrix(&g_CameraView);
        SetTransMatrix(&g_CameraView);
        setVector(&a, NODE(11)->world.t[0], NODE(11)->world.t[1], NODE(11)->world.t[2]);
        setVector(&b, NODE(12)->world.t[0], NODE(12)->world.t[1], NODE(12)->world.t[2]);
        KellySprite_Draw(g_KellyGlows[4].rgb[0], g_KellyGlows[4].rgb[1], g_KellyGlows[4].rgb[2], &a, 0x40, 0,
                         g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage, 0x60, 0x60, 2, -100, g_OrderingTable);
        KellySprite_Draw(g_KellyGlows[5].rgb[0], g_KellyGlows[5].rgb[1], g_KellyGlows[5].rgb[2], &b, 0x40, 0,
                         g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage, 0x60, 0x60, 2, -100, g_OrderingTable);
    }
    return 1;
}
