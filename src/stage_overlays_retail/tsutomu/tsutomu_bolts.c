/*
 * tsutomu_bolts.c -- cue 1 of BAG2 Tsutomu's stage: three bright lines swing out of node 20. Each line is drawn four
 * times, the older ones darker. Retail reconstruction.
 *
 *   801DDC68  TsutomuBolts_Step
 *   801DDCA8  TsutomuBolts_Start         801E1FE0, the steps
 *   801DDEA8  TsutomuBolts_Skip
 *   801DDEC4  TsutomuBolts_Shine
 *   801DE0B4  TsutomuBolts_End
 *   801DE0DC  TsutomuBolts_Draw
 *   801DE3FC  TsutomuBolts_Age
 *   801DE480  TsutomuBolts_Glow
 */
#include "tsutomu_stage.h"

typedef s32 (*BoltsStep)(StageRecordHead *stage);
extern BoltsStep g_TsutomuBoltsSteps[4];    /* 801E1FE0 */
extern SVECTOR g_TsutomuBoltEnds[3][4];     /* 801E4924 the far end of each line: [0] now, then older ones */
extern SVECTOR g_TsutomuBoltSpread;         /* 801E4984 how far the angles vary, a mask each */

s32 TsutomuBolts_Draw(void);                                      /* 801DE0DC */
s32 TsutomuBolts_Age(void);                                       /* 801DE3FC */
s32 TsutomuBolts_Glow(void);                                      /* 801DE480 */

s32 TsutomuBolts_Step(StageRecordHead *stage)                           /* 801DDC68 */
{
    g_TsutomuBoltsSteps[g_TsutomuBolts.state](stage);
    return 1;
}

s32 TsutomuBolts_Start(StageRecordHead *stage)                          /* 801DDCA8 */
{
    MATRIX m = g_IdentityMatrix;
    s32 i;

    for (i = 0; i < 3; i++) {
        VEC_SET(SVECTOR, &g_TsutomuBoltEnds[i][0], 0, 0, 10000)
        RotMatrixY((rand() & 0x1FF) - 0x100, &m);
        RotMatrixX((rand() & 0x1FF) - 0x100, &m);
        ApplyMatrixSV(&m, &g_TsutomuBoltEnds[i][0], &g_TsutomuBoltEnds[i][0]);
        g_TsutomuBoltEnds[i][0].vx += NODE(20)->world.t[0];
        g_TsutomuBoltEnds[i][0].vy += NODE(20)->world.t[1];
        g_TsutomuBoltEnds[i][0].vz += NODE(20)->world.t[2];
    }
    for (i = 0; i < 3; i++) {
        g_TsutomuBoltEnds[0][i + 1] = g_TsutomuBoltEnds[0][i];
        g_TsutomuBoltEnds[1][i + 1] = g_TsutomuBoltEnds[1][i];
        g_TsutomuBoltEnds[2][i + 1] = g_TsutomuBoltEnds[2][i];
    }
    g_TsutomuBoltSpread.vx = 0x1FF;
    g_TsutomuBoltSpread.vy = 0x1FF;
    g_TsutomuBoltSpread.vz = 0x1FF;
    g_TsutomuBolts.state++;
    g_TsutomuBolts.time++;
    return 1;
}

s32 TsutomuBolts_Skip(StageRecordHead *stage)                           /* 801DDEA8 */
{
    g_TsutomuBolts.state++;
    return 1;
}

s32 TsutomuBolts_Shine(StageRecordHead *stage)                          /* 801DDEC4 */
{
    MATRIX m = g_IdentityMatrix;
    s32 i;

    for (i = 0; i < 3; i++) {
        RotMatrixY((rand() & g_TsutomuBoltSpread.vy) - (g_TsutomuBoltSpread.vy >> 1), &m);
        RotMatrixX((rand() & g_TsutomuBoltSpread.vx) - (g_TsutomuBoltSpread.vx >> 1), &m);
        RotMatrixZ((rand() & g_TsutomuBoltSpread.vz) - (g_TsutomuBoltSpread.vz >> 1), &m);
        g_TsutomuBoltEnds[i][0].vx = 0;
        g_TsutomuBoltEnds[i][0].vy = 0;
        g_TsutomuBoltEnds[i][0].vz = 10000;
        ApplyMatrixSV(&m, &g_TsutomuBoltEnds[i][0], &g_TsutomuBoltEnds[i][0]);
        g_TsutomuBoltEnds[i][0].vx += NODE(20)->world.t[0];
        g_TsutomuBoltEnds[i][0].vy += NODE(20)->world.t[1];
        g_TsutomuBoltEnds[i][0].vz += NODE(20)->world.t[2];
    }
    TsutomuBolts_Glow();
    TsutomuBolts_Draw();
    if (g_TsutomuBolts.time & 7) TsutomuBolts_Age();
    g_TsutomuBolts.time++;
    return 1;
}

s32 TsutomuBolts_End(StageRecordHead *stage)                            /* 801DE0B4 */
{
    g_TsutomuBolts.state++;
    g_TsutomuBolts.time++;
    return 1;
}

s32 TsutomuBolts_Draw(void)                                             /* 801DE0DC */
{
    DVECTOR xy[12];
    s32 z[12];
    CVECTOR near, far;
    SVECTOR from;
    DVECTOR from_xy;
    s32 p, flag;
    s32 i, k;

    from.vx = NODE(20)->world.t[0];
    from.vy = NODE(20)->world.t[1];
    from.vz = NODE(20)->world.t[2];
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(g_TsutomuBoltEnds[0], (s32 *)xy, z, 12);
    RotTransPers(&from, (s32 *)&from_xy, &p, &flag);
    for (i = 0; i < 3; i++) {
        near.r = 96;
        near.g = 160;
        near.b = 224;
        far.r = 32;
        far.g = 64;
        far.b = 96;
        for (k = 0; k < 4; k++) {
            if ((u32)((z[i * 4 + k] >> 2) + 0x130) < 0x1000) {
                LINE_G2 *line = NEXT_PRIM(LINE_G2);

                SetLineG2(line);
                line->r0 = near.r;
                line->g0 = near.g;
                line->b0 = near.b;
                line->r1 = far.r;
                line->g1 = far.g;
                line->b1 = far.b;
                line->x0 = from_xy.vx;
                line->y0 = from_xy.vy;
                line->x1 = xy[i * 4 + k].vx;
                line->y1 = xy[i * 4 + k].vy;
                addPrim(&g_OrderingTable[(z[i * 4 + k] >> 2) + 400], line);
                line->code |= 2;
                *(u32 *)g_PrimNext = 0x1000000;
                p = 0xE1000620;
                ((DR_TPAGE *)g_PrimNext)->code[0] = p;
                addPrim(&g_OrderingTable[(z[i * 4 + k] >> 2) + 400], g_PrimNext);
                g_PrimNext += sizeof(DR_TPAGE);
            }
            near.r -= 24;
            near.g -= 40;
            near.b -= 56;
            far.r -= 8;
            far.g -= 16;
            far.b -= 24;
        }
    }
    return 1;
}

s32 TsutomuBolts_Age(void)                                              /* 801DE3FC */
{
    s32 i;

    for (i = 3; i > 0; i--) {
        g_TsutomuBoltEnds[0][i] = g_TsutomuBoltEnds[0][i - 1];
        g_TsutomuBoltEnds[1][i] = g_TsutomuBoltEnds[1][i - 1];
        g_TsutomuBoltEnds[2][i] = g_TsutomuBoltEnds[2][i - 1];
    }
    return 1;
}

/* Another of four palette rows becomes the glowing one. */
s32 TsutomuBolts_Glow(void)                                             /* 801DE480 */
{
    u32 row = ((g_MatchFrameCount >> 2) & 3) + 2;
    RECT r;

    r.x = g_TsutomuSheets[1].clut_rect.x;
    r.y = g_TsutomuSheets[1].clut_rect.y + row;
    r.w = g_TsutomuSheets[1].clut_rect.w;
    r.h = 1;
    MoveImage(&r, g_TsutomuSheets[1].clut_rect.x, g_TsutomuSheets[1].clut_rect.y);
    return 1;
}
