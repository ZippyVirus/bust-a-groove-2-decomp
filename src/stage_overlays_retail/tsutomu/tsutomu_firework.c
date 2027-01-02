/*
 * tsutomu_firework.c -- the firework of BAG2 Tsutomu's stage: a rocket climbs, then a ball of 64 dots opens, slows down
 * and fades. Retail reconstruction.
 *
 *   801DD51C  TsutomuFirework_Step
 *   801DD55C  TsutomuFirework_Start      801E1FC8, the steps
 *   801DD5A0  TsutomuFirework_Climb
 *   801DD6BC  TsutomuFirework_Burst
 *   801DD8C4  TsutomuFirework_Open
 *   801DDA84  TsutomuFirework_Fade
 *   801DDC4C  TsutomuFirework_End
 */
#include "tsutomu_stage.h"

typedef s32 (*FireworkStep)(StageRecordHead *stage);
extern FireworkStep g_TsutomuFireworkSteps[6];      /* 801E1FC8 */

s32 TsutomuFirework_Step(StageRecordHead *stage)                        /* 801DD51C */
{
    g_TsutomuFireworkSteps[g_TsutomuFirework.state](stage);
    return 1;
}

s32 TsutomuFirework_Start(StageRecordHead *stage)                       /* 801DD55C */
{
    g_TsutomuDots[0].pos.vx = 5000;
    g_TsutomuDots[0].pos.vy = 0;
    g_TsutomuDots[0].pos.vz = 2000;
    g_TsutomuDots[0].vel.vy = 250;
    g_TsutomuFirework.time = 0;
    g_TsutomuFirework.state++;
    return 1;
}

s32 TsutomuFirework_Climb(StageRecordHead *stage)                       /* 801DD5A0 */
{
    u8 c;

    g_TsutomuDots[0].vel.vy -= 2;
    g_TsutomuDots[0].pos.vy += g_TsutomuDots[0].vel.vy;
    c = 128 - g_TsutomuFirework.time;
    Sprite3D_DrawFT4Rotated(c, c, c, &g_TsutomuDots[0].pos, g_TsutomuSheets[0].u + 240, g_TsutomuSheets[0].v,
                            g_TsutomuSheets[0].clut + 0x140, 8, 8, g_TsutomuSheets[0].tpage, 0x80, 0, 2, g_OrderingTable);
    g_TsutomuFirework.time++;
    if (g_TsutomuDots[0].pos.vy > g_StageObject->object[4].t[1]) g_TsutomuFirework.state++;
    return 1;
}

/* Turn one speed in 8 steps round y, then that ring in 8 steps round x. */
s32 TsutomuFirework_Burst(StageRecordHead *stage)                       /* 801DD6BC */
{
    MATRIX m;
    s32 flag;
    s32 i, k;

    g_TsutomuDots[0].vel.vx = 0;
    g_TsutomuDots[0].vel.vy = 0;
    g_TsutomuDots[0].vel.vz = -80;
    Copy32Bytes(&m, &g_IdentityMatrix);
    RotMatrixY(0x200, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 1; i < 9; i++) {
        RotTransSV(&g_TsutomuDots[i - 1].vel, &g_TsutomuDots[i].vel, &flag);
        g_TsutomuDots[i].pos.vx = g_TsutomuDots[0].pos.vx + (g_TsutomuDots[i].vel.vx << 4);
        g_TsutomuDots[i].pos.vy = g_TsutomuDots[0].pos.vy + (g_TsutomuDots[i].vel.vy << 4);
        g_TsutomuDots[i].pos.vz = g_TsutomuDots[0].pos.vz + (g_TsutomuDots[i].vel.vz << 4);
    }
    for (i = 0; i < 8; i++) {
        RotMatrixX(0x200, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        for (k = 1; k < 9; k++) {
            RotTransSV(&g_TsutomuDots[k].vel, &g_TsutomuDots[i * 8 + k].vel, &flag);
            g_TsutomuDots[i * 8 + k].pos.vx = g_TsutomuDots[0].pos.vx + g_TsutomuDots[i * 8 + k].vel.vx;
            g_TsutomuDots[i * 8 + k].pos.vy = g_TsutomuDots[0].pos.vy + g_TsutomuDots[i * 8 + k].vel.vy;
            g_TsutomuDots[i * 8 + k].pos.vz = g_TsutomuDots[0].pos.vz + g_TsutomuDots[i * 8 + k].vel.vz;
        }
    }
    g_TsutomuFirework.time = 0;
    g_TsutomuFirework.state++;
    return 1;
}

s32 TsutomuFirework_Open(StageRecordHead *stage)                        /* 801DD8C4 */
{
    s32 c = 255 - abs(255 - g_TsutomuFirework.time * 16);
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 1; i < 65; i++) {
        Sprite3D_DrawFT4(c, c >> 2, c, &g_TsutomuDots[i].pos, g_TsutomuSheets[0].u + 240, g_TsutomuSheets[0].v,
                         g_TsutomuSheets[0].clut + 0x140, 8, 8, g_TsutomuSheets[0].tpage, 0x100, 2, g_OrderingTable);
        g_TsutomuDots[i].pos.vx += g_TsutomuDots[i].vel.vx;
        g_TsutomuDots[i].pos.vy += g_TsutomuDots[i].vel.vy;
        g_TsutomuDots[i].pos.vz += g_TsutomuDots[i].vel.vz;
    }
    g_TsutomuFirework.time++;
    g_TsutomuFirework.state += (g_TsutomuFirework.time >> 5) & 1;
    if (g_TsutomuFirework.state == 4) g_TsutomuFirework.time = 0;
    return 1;
}

s32 TsutomuFirework_Fade(StageRecordHead *stage)                        /* 801DDA84 */
{
    s32 c = 255 - abs(255 - g_TsutomuFirework.time * 16);
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 1; i < 65; i++) {
        Sprite3D_DrawFT4(c >> 3, c >> 3, c, &g_TsutomuDots[i].pos, g_TsutomuSheets[0].u + 240, g_TsutomuSheets[0].v,
                         g_TsutomuSheets[0].clut + 0x140, 8, 8, g_TsutomuSheets[0].tpage, 0xC0, 2, g_OrderingTable);
        g_TsutomuDots[i].pos.vx += g_TsutomuDots[i].vel.vx >> 3;
        g_TsutomuDots[i].pos.vy += g_TsutomuDots[i].vel.vy >> 3;
        g_TsutomuDots[i].pos.vz += g_TsutomuDots[i].vel.vz >> 3;
    }
    g_TsutomuFirework.time++;
    g_TsutomuFirework.state += (g_TsutomuFirework.time >> 5) & 1;
    return 1;
}

s32 TsutomuFirework_End(StageRecordHead *stage)                         /* 801DDC4C */
{
    g_TsutomuFlags ^= TS_FIREWORK;
    return 1;
}
