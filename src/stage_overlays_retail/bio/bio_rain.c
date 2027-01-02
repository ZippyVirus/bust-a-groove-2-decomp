/*
 * bio_rain.c -- sixty drops that fall through BAG2 Bi-O's first scene. Retail reconstruction.
 */
#include "bio_stage.h"

typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 r1, g1, b1, p1; s16 x1, y1; } LINE_G2;
void SetLineG2(LINE_G2 *p);                 /* 8004AF2C */

typedef struct {                /* 0x18 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR vel;                /* +0x08 x and y: how far it moves (left and down) */
    s16 gain;                   /* +0x10 */
    s16 length;                 /* +0x12 of the line, in frames of movement */
    s32 delay;                  /* +0x14 */
} BioRainDrop;
extern BioRainDrop g_BioRain[60];           /* 801E3630 */

void BioRain_DrawLine(SVECTOR *a, SVECTOR *b, s16 r0, s16 g0, s16 b0, s16 r1, s16 g1, s16 b1);    /* 801DDB58 */

/* 801DD860 */
void BioRain_Init(s16 i)
{
    BioRainDrop *d = &g_BioRain[i];

    d->pos.vx = rand() % 3000 + 2900;
    d->pos.vy = 4500;
    d->pos.vz = rand() % 3000 - 1500;
    d->vel.vx = rand() % 20 + 150;
    d->vel.vy = rand() % 5 + 100;
    d->gain = 10;
    d->length = rand() % 2 + 1;
    d->delay = rand() % 100;
}

/* 801DDA04 */
void BioRain_Step(void)
{
    BioRainDrop *d = g_BioRain;
    SVECTOR a, b;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 60; i++) {
        d->delay -= g_FrameStep;
        if (d->delay < 1) {
            d->pos.vx -= d->vel.vx;
            d->pos.vy -= d->vel.vy;
            d->vel.vx += d->gain;
            d->vel.vy += d->gain;
            a.vx = d->pos.vx;
            a.vy = d->pos.vy;
            a.vz = d->pos.vz;
            b.vx = d->pos.vx + d->vel.vx * d->length;
            b.vy = d->pos.vy + d->vel.vy * d->length;
            b.vz = d->pos.vz;
            BioRain_DrawLine(&a, &b, 90, 90, 90, 50, 50, 50);
            if (d->pos.vy + d->length < 1)
                BioRain_Init(i);
        }
        d++;
    }
}

/* 801DDB58 */
void BioRain_DrawLine(SVECTOR *a, SVECTOR *b, s16 r0, s16 g0, s16 b0, s16 r1, s16 g1, s16 b1)
{
    LINE_G2 *p = NEXT_PRIM(LINE_G2);
    s32 z[2];
    s32 depth, flag;
    u32 otz;

    SetLineG2(p);
    p->r0 = r0;
    p->g0 = g0;
    p->b0 = b0;
    p->r1 = r1;
    p->g1 = g1;
    p->b1 = b1;
    z[0] = RotTransPers(a, (s32 *)&p->x0, &depth, &flag) - 0x60;
    z[1] = RotTransPers(b, (s32 *)&p->x1, &depth, &flag) - 0x60;
    if (z[0] < z[1])
        otz = z[0];
    else
        otz = z[1];
    if (otz < 0x1000)
        addPrim(&g_OrderingTable[otz], p);
}
