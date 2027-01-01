/*
 * comet_rocket.c -- the rocket of BAG2 Comet's stage (stage kind 2, BUST2.BIN entry 233 item 0, 801DB1B8). Retail
 * reconstruction.
 *
 *   801DB9A0  CometRocket_Crash        the flight back in, a machine of seven states
 *   801DBCB4  CometRocket_DrawSmoke    two rows of smoke after the crash
 *   801DC0C8  CometRocket_TipOver      state 6: roll on, faster and faster
 *   801DC12C  CometRocket_Shake        state 3: the impact
 *   801DC258  CometRocket_InitCrash
 *   801DC3D8  CometRocket_FlyIn        state 2
 *   801DC4F0  CometRocket_DrawFlame    the flame of the flight back in
 *   801DC700  CometRocket_InitLaunch
 *   801DC7A4  CometRocket_Launch       wait, then lift off
 *
 * Both flights use one formula: position = start + sin(phase) * way, with the phase going from 0 to 0x400 (a quarter turn).
 * The phase itself speeds up. Everything is in 20.12 fixed point: a sine of 0x1000 is 1.0, hence the ">> 12".
 */
#include "comet_stage.h"

typedef struct { SVECTOR pt[16]; s16 shade; s16 pad; } CometSmoke;      /* 0x84 bytes */

extern s16 g_CometShakeX[2];                /* 801E3E48: 50, -50 */
extern s16 g_CometShakeIndex;               /* 801E3E4C */
extern s32 g_CometSmokeStep0;               /* 801E3E50 */
extern s32 g_CometSmokeStep1;               /* 801E3E54 */
extern s32 g_CometSmokeAngle0;              /* 801E3E58 */
extern s32 g_CometSmokeAngle1;              /* 801E3E5C */
extern VECTOR g_CometSmokeHole;             /* 801E3E60 a point of the rocket */
extern s32 g_CometFlameFrame;               /* 801E3E70 */
extern s32 g_CometFlameFlicker;             /* 801E3E74: 5, -5, ... */
extern s16 g_CometLaunchShake;              /* 801E3E78: 30, -30, ... */
extern u8 g_CometLaunchTick;                /* 801E3E7A */
extern s16 g_CometLaunchFrame;              /* 801E4448 */
extern CometSmoke g_CometSmoke[2];          /* 801E4524 */
extern SVECTOR g_CometCrashPos;             /* 801E4ED4 where object 2 stands; the impact shakes it */
extern s32 g_CometImpact;                   /* 801E6BC4 the shake's size, changes sign each frame */
extern s32 g_CometImpactFrames;             /* 801E6BC8 */

void CometRocket_TipOver(void);             /* 801DC0C8 */
void CometRocket_Shake(void);               /* 801DC12C */
void CometRocket_InitCrash(StageRecordHead *stage);     /* 801DC258 */
void CometRocket_FlyIn(void);               /* 801DC3D8 */

void CometRocket_Crash(StageRecordHead *stage)                          /* 801DB9A0 */
{
    StageNode *n;

    switch (g_CometCrash.state) {
    case 0:
        CometRocket_InitCrash(stage);
        g_CometCrash.state = 1;
        break;
    case 1:
        g_StageObject->draw[7] = 1;
        g_CometCrash.state = 2;
        break;
    case 2:
        CometRocket_FlyIn();
        break;
    case 3:
        CometRocket_Shake();
        g_CometCrash.smoking = 1;
        g_CometCrashed = 1;
        break;
    case 4:
        g_CometCrash.timer += g_FrameStep;
        if (g_CometCrash.timer > 0x8C) {
            g_CometCrash.timer = 0;
            g_CometCrash.state = 5;
        }
        break;
    case 5:
        g_CometShakeIndex = (g_CometShakeIndex + 1) & 1;
        g_CometCrash.pos.vx += g_CometShakeX[g_CometShakeIndex];
        g_CometCrash.timer += g_FrameStep;
        if (g_CometCrash.timer > 0x78) {
            g_CometShakeIndex = 0;
            g_CometCrash.timer = 0;
            g_CometCrash.state = 6;
        }
        break;
    case 6:
        g_CometShakeIndex = (g_CometShakeIndex + 1) & 1;
        g_CometCrash.pos.vx += g_CometShakeX[g_CometShakeIndex];
        CometRocket_TipOver();
        break;
    }
    n = NODE(7);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(g_CometCrash.roll, n->local);
    stage->object[1].t[0] = g_CometCrash.pos.vx;
    stage->object[1].t[1] = g_CometCrash.pos.vy;
    stage->object[1].t[2] = g_CometCrash.pos.vz;
    n = NODE(8);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(g_CometCrash.roll, n->local);
    stage->object[2].t[0] = g_CometCrashPos.vx;
    stage->object[2].t[1] = g_CometCrashPos.vy;
    stage->object[2].t[2] = g_CometCrashPos.vz;
}

void CometRocket_DrawSmoke(void)                                        /* 801DBCB4 */
{
    VECTOR p;
    StageNode *n = NODE(7);

    ApplyMatrixLV(&n->world, &g_CometSmokeHole, &p);
    p.vx += n->world.t[0];
    p.vy += n->world.t[1];
    p.vz += n->world.t[2];
    g_CometSmoke[1].pt[0].vx = g_CometSmoke[0].pt[0].vx = p.vx;
    g_CometSmoke[1].pt[0].vy = g_CometSmoke[0].pt[0].vy = p.vy;
    g_CometSmoke[1].pt[0].vz = g_CometSmoke[0].pt[0].vz = p.vz;
    g_CometSmokeAngle0 = g_CometCrash.roll + 0x320;
    g_CometSmokeAngle1 = g_CometCrash.roll + 0x544;
    g_CometSmoke[0].pt[g_CometSmokeStep0].vx =
        ((g_CometSmoke[0].pt[0].vx << 12) + COS(g_CometSmokeAngle0) * g_CometSmokeStep0 * 0x46) >> 12;
    g_CometSmoke[0].pt[g_CometSmokeStep0].vy =
        ((g_CometSmoke[0].pt[0].vy << 12) + SIN(g_CometSmokeAngle0) * g_CometSmokeStep0 * 0x46) >> 12;
    g_CometSmoke[0].pt[g_CometSmokeStep0].vz = g_CometSmoke[0].pt[0].vz;
    g_CometSmoke[1].pt[g_CometSmokeStep1].vx =
        ((g_CometSmoke[1].pt[0].vx << 12) + COS(g_CometSmokeAngle1) * g_CometSmokeStep1 * 0x46) >> 12;
    g_CometSmoke[1].pt[g_CometSmokeStep1].vy =
        ((g_CometSmoke[1].pt[0].vy << 12) + SIN(g_CometSmokeAngle1) * g_CometSmokeStep1 * 0x46) >> 12;
    g_CometSmoke[1].pt[g_CometSmokeStep1].vz = g_CometSmoke[1].pt[0].vz;
    g_CometSmoke[0].shade = 0x50;
    g_CometSmoke[1].shade = 0x50;
    Sprite3D_DrawFT4Cam(g_CometSmoke[0].shade, g_CometSmoke[0].shade, g_CometSmoke[0].shade,
                        &g_CometSmoke[0].pt[g_CometSmokeStep0], g_EffectSheets[0].u + g_CometSmokeRects[g_CometSmokeStep0].u,
                        g_EffectSheets[0].v + g_CometSmokeRects[g_CometSmokeStep0].v, g_EffectSheets[3].clut + 0x2C0,
                        (s16)(g_EffectSheets[0].u + g_CometSmokeRects[g_CometSmokeStep0].w),
                        (s16)(g_EffectSheets[0].v + g_CometSmokeRects[g_CometSmokeStep0].h), g_EffectSheets[0].tpage,
                        0x200, 2, g_OrderingTable);
    Sprite3D_DrawFT4Cam(g_CometSmoke[1].shade, g_CometSmoke[1].shade, g_CometSmoke[1].shade,
                        &g_CometSmoke[1].pt[g_CometSmokeStep1], g_EffectSheets[0].u + g_CometSmokeRects[g_CometSmokeStep1].u,
                        g_EffectSheets[0].v + g_CometSmokeRects[g_CometSmokeStep1].v, g_EffectSheets[3].clut + 0x2C0,
                        (s16)(g_EffectSheets[0].u + g_CometSmokeRects[g_CometSmokeStep1].w),
                        (s16)(g_EffectSheets[0].v + g_CometSmokeRects[g_CometSmokeStep1].h), g_EffectSheets[0].tpage,
                        0x200, 2, g_OrderingTable);
    if (!g_PauseFlag) {
        g_CometSmokeStep0 = (g_CometSmokeStep0 + 1) & 0xF;
        g_CometSmokeStep1 = (g_CometSmokeStep1 + 1) & 0xF;
    }
}

void CometRocket_TipOver(void)                                          /* 801DC0C8 */
{
    CometFlight *f = &g_CometCrash;

    f->roll -= f->rollSpeed;
    f->rollSpeed += g_FrameStep * 2;
    if (f->rollSpeed >= 0xA0) f->rollSpeed = 0xA0;
    if (f->roll <= 0) f->roll = 0x1000 - f->rollSpeed;
}

void CometRocket_Shake(void)                                            /* 801DC12C */
{
    CometFlight *f = &g_CometCrash;
    s32 k;

    f->phase += f->speed;
    f->speed += g_FrameStep * 3;
    if (f->phase >= 0x400) {
        f->phase = 0x400;
        f->state = 3;
    }
    k = g_SinTable[f->phase];
    f->pos.vx = f->from.vx + (k * g_CometFlightWay.vx >> 12);
    f->pos.vy = f->from.vy + (k * g_CometFlightWay.vy >> 12);
    f->pos.vz = f->from.vz + (k * g_CometFlightWay.vz >> 12);
    g_CometImpact = -g_CometImpact;
    g_CometCrashPos.vx += g_CometImpact;
    f->pos.vx += g_CometImpact;
    if (g_CometImpact > 0) g_CometImpact -= 50;
    g_CometImpactFrames++;
    if (g_CometImpactFrames > 20) {
        f->state = 4;
        g_CometImpactFrames = 0;
    }
}

void CometRocket_InitCrash(StageRecordHead *stage)                      /* 801DC258 */
{
    CometFlight *f = &g_CometCrash;
    StageNode *n;

    g_StageObject->draw[7] = 0;
    f->pos.vx = f->from.vx = -0x1C70;
    f->pos.vy = f->from.vy = 0x1946;
    f->pos.vz = f->from.vz = -0x169E;
    g_CometCrashPos.vx = stage->origin[2].vx;
    g_CometCrashPos.vy = stage->origin[2].vy;
    g_CometCrashPos.vz = stage->origin[2].vz;
    f->unused47 = 1;
    f->distance = 0;
    f->phase = 0;
    f->rollSpeed = 0;
    f->unused46 = 0;
    f->speed = 3;
    f->state = 0;
    f->timer = 0;
    f->smoking = 0;
    g_CometImpact = -300;
    g_CometImpactFrames = 0;
    g_CometFlightWay.vx = g_CometCrashPos.vx - f->from.vx;
    g_CometFlightWay.vy = g_CometCrashPos.vy - f->from.vy;
    g_CometFlightWay.vz = g_CometCrashPos.vz - f->from.vz;
    f->distance = SquareRoot0(g_CometFlightWay.vx * g_CometFlightWay.vx + g_CometFlightWay.vy * g_CometFlightWay.vy);
    f->roll = g_CometFlightWay.vx / (f->distance >> 12) + 500;
    f->rollSpeed = 0;
    f->state = 0;
    n = NODE(8);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(f->roll, n->local);
}

void CometRocket_FlyIn(void)                                            /* 801DC3D8 */
{
    CometFlight *f = &g_CometCrash;
    s32 k;

    f->phase += f->speed;
    f->speed += g_FrameStep * 3;
    if (f->phase >= 0x340) {
        f->phase = 0x340;
        f->state = 3;
        Sfx_Play(0x5205, -1, -1, -1);
        Sfx_Play(0x5206, -1, -1, -1);
    }
    k = g_SinTable[f->phase];
    f->pos.vx = f->from.vx + (k * g_CometFlightWay.vx >> 12);
    f->pos.vy = f->from.vy + (k * g_CometFlightWay.vy >> 12);
    f->pos.vz = f->from.vz + (k * g_CometFlightWay.vz >> 12);
}

void CometRocket_DrawFlame(void)                                        /* 801DC4F0 */
{
    SVECTOR pos[2];
    VECTOR hole = { 0xBE0, 0x2580, 0, 0 }, p;
    StageNode *n;
    s16 turn = 0x1000;

    if (g_CometCrash.state >= 5) {
        turn = 0xF24;
        hole.vx = 0x640;
        hole.vy = 0x22D8;
    }
    n = NODE(7);
    ApplyMatrixLV(&n->world, &hole, &p);
    p.vx += n->world.t[0];
    p.vy += n->world.t[1];
    p.vz += n->world.t[2];
    pos[g_CometFlameFrame].vx = p.vx;
    pos[g_CometFlameFrame].vy = p.vy;
    pos[g_CometFlameFrame].vz = p.vz;
    Sprite3D_DrawFT4Rotated(0x80, 0x80, 0x80, &pos[g_CometFlameFrame], g_CometSheets[4].u + g_CometFlameRects[g_CometFlameFrame].u,
                            g_CometSheets[4].v + g_CometFlameRects[g_CometFlameFrame].v, g_CometSheets[4].clut + 0x140,
                            (s16)(g_CometSheets[4].w + g_CometFlameRects[g_CometFlameFrame].w),
                            (s16)(g_CometSheets[4].h + g_CometFlameRects[g_CometFlameFrame].h), g_CometSheets[4].tpage,
                            g_CometFlameFlicker + 0x28, turn - g_CometCrash.roll, 2, g_OrderingTable);
    if (!g_PauseFlag) {
        g_CometFlameFrame = (g_CometFlameFrame + 1) & 1;
        g_CometFlameFlicker = -g_CometFlameFlicker;
    }
}

void CometRocket_InitLaunch(void)                                       /* 801DC700 */
{
    CometFlight *f = &g_CometLaunch;

    f->pos.vx = f->from.vx = -0x5DC;
    f->pos.vy = f->from.vy = 0x9C4;
    f->pos.vz = f->from.vz = -0x2328;
    f->distance = 0;
    f->phase = 0;
    f->rollSpeed = 0;
    f->unused46 = 0;
    f->timer = 0x82;
    f->state = 0;
    f->speed = 0;
    f->unused47 = 0;
    g_CometFlightWay.vx = 0;
    g_CometFlightWay.vy = 0x30D4;
    g_CometFlightWay.vz = 0;
    f->distance = SquareRoot0(0x30D4 * 0x30D4);
    f->roll = 0x800;
    f->rollSpeed = 0;
    f->state = 0;
}

void CometRocket_Launch(StageRecordHead *stage)                         /* 801DC7A4 */
{
    CometFlight *f = &g_CometLaunch;
    SVECTOR pos;
    StageNode *n;
    s32 k;

    switch (f->state) {
    case 0:
        g_StageObject->draw[7] = 1;
        f->timer -= g_FrameStep;
        if (f->timer <= 0) f->state = 1;
        break;
    case 1:
        f->phase += f->speed;
        g_CometLaunchTick = (g_CometLaunchTick + 1) & 3;
        if (g_CometLaunchTick == 0) f->speed += g_FrameStep;
        if (f->phase >= 0x400) {
            g_StageObject->draw[7] = 0;
            f->phase = 0x400;
            g_CometLaunched = 1;
        }
        k = g_SinTable[f->phase];
        f->pos.vx = f->from.vx + (k * g_CometFlightWay.vx >> 12);
        f->pos.vy = f->from.vy + (k * g_CometFlightWay.vy >> 12);
        f->pos.vz = f->from.vz + (k * g_CometFlightWay.vz >> 12);
        break;
    }
    g_CometLaunchShake *= -1;
    f->pos.vx += g_CometLaunchShake;
    n = NODE(7);
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixZ(f->roll, n->local);
    stage->object[1].t[0] = f->pos.vx;
    stage->object[1].t[1] = f->pos.vy;
    stage->object[1].t[2] = f->pos.vz;
    pos.vx = f->pos.vx - 0x2DA;
    pos.vy = f->pos.vy - 0x898;
    pos.vz = f->pos.vz;
    Sprite3D_DrawFT4Rotated(0x80, 0x80, 0x80, &pos, g_CometSheets[4].u + g_CometFlameRects[g_CometLaunchFrame].u,
                            g_CometSheets[4].v + g_CometFlameRects[g_CometLaunchFrame].v, g_CometSheets[4].clut + 0x140,
                            (s16)(g_CometSheets[4].w + g_CometFlameRects[g_CometLaunchFrame].w),
                            (s16)(g_CometSheets[4].h + g_CometFlameRects[g_CometLaunchFrame].h), g_CometSheets[4].tpage,
                            0x28, 0x800, 2, g_OrderingTable);
    g_CometLaunchFrame = (g_CometLaunchFrame + 1) & 1;
}
