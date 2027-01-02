/*
 * tsutomu_sparks.c -- what flies about on BAG2 Tsutomu's stage: sparks, the paper snow of the result scene and the
 * things the guns shoot down. Each kind has a fixed list and takes the first free place. Retail reconstruction.
 *
 *   801DF0A8  TsutomuSpark_Add
 *   801DF138  TsutomuSparks_Draw
 *   801DF2D4  TsutomuConfetti_Init
 *   801DF328  TsutomuConfetti_Setup      the wind: every 49 frames another way
 *   801DF410  TsutomuConfetti_Add
 *   801DF528  TsutomuConfetti_Draw
 *   801DF8D8  TsutomuFlyer_Add
 *   801DF9D0  TsutomuFlyers_Draw
 */
#include "tsutomu_stage.h"

typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut; s16 w, h; } SPRT;      /* PsyQ */

extern ShortyRect g_TsutomuSparkRects[16];  /* 801E2024 */
extern SVECTOR g_TsutomuWinds[5];           /* 801E20A4 */
extern SVECTOR g_TsutomuConfetti[128];      /* 801E2404 places; pad: the frame, 0..31 */
extern SVECTOR g_TsutomuConfettiWay[128];   /* 801E2804 speeds; pad: bits 0..2 in use, from bit 4 the colour, 0..2 */
extern SVECTOR g_TsutomuWind;               /* 801E3204 */

void SetSprt(SPRT *p);                                            /* 8004AECC */
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, s32 tpage);      /* 8004AF6C */

s32 TsutomuSpark_Add(SVECTOR *pos, s32 vx, s32 vy, s32 vz, s8 semi)     /* 801DF0A8 */
{
    TsutomuSpark *s = g_TsutomuSparks;
    s32 i = 0;

    while (s->on && i < 64) {
        i++;
        s++;
    }
    if (i >= 64) return 0;
    s->pos = *pos;
    s->on = 1;
    s->age = 0;
    s->semi = semi;
    s->vel.vx = vx;
    s->vel.vy = vy;
    s->vel.vz = vz;
    return 1;
}

s32 TsutomuSparks_Draw(void)                                            /* 801DF138 */
{
    TsutomuSpark *s;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, s = g_TsutomuSparks; i < 64; i++, s++) {
        if (s->on) {
            Sprite3D_DrawFT4(128, 128, 128, &s->pos, g_EffectSheets[0].u + g_TsutomuSparkRects[s->age >> 1].u,
                             g_EffectSheets[0].v + g_TsutomuSparkRects[s->age >> 1].v, g_EffectSheets[3].clut + 0x2C0,
                             g_TsutomuSparkRects[s->age >> 1].w, g_TsutomuSparkRects[s->age >> 1].h,
                             g_EffectSheets[0].tpage, 0x100, s->semi, g_OrderingTable + 400);
            s->age++;
            s->on = (s->age >> 1) - 16 < 0;
            s->pos.vx += s->vel.vx;
            s->pos.vy += s->vel.vy;
            s->pos.vz += s->vel.vz;
            s->vel.vx += ((s->vel.vx >> 15) & 1) * 2 - 1;
            s->vel.vy++;
        }
    }
    return 1;
}

s32 TsutomuConfetti_Init(void)                                          /* 801DF2D4 */
{
    memset(g_TsutomuConfetti, 0, sizeof g_TsutomuConfetti);
    memset(g_TsutomuConfettiWay, 0, sizeof g_TsutomuConfettiWay);
    g_TsutomuWind.vx = 0;
    g_TsutomuWind.vy = 0;
    g_TsutomuWind.vz = 0;
    return 1;
}

s32 TsutomuConfetti_Setup(void)                                         /* 801DF328 */
{
    g_TsutomuWindTime--;
    if (g_TsutomuWindTime < 0) {
        g_TsutomuWindKind++;
        if (g_TsutomuWindKind > 4) g_TsutomuWindKind = 0;
        g_TsutomuWindTime = 48;
        g_TsutomuWind.vx = g_TsutomuWinds[g_TsutomuWindKind].vx;
        g_TsutomuWind.vy = (rand() & 3) - 1;
        g_TsutomuWind.vz = g_TsutomuWinds[g_TsutomuWindKind].vz;
        VEC_SET(SVECTOR, &STAGE_REC(0x54, SVECTOR), g_TsutomuWind.vx << 4, g_TsutomuWind.vy << 4, g_TsutomuWind.vz << 4)
    }
    return 1;
}

s32 TsutomuConfetti_Add(void)                                           /* 801DF410 */
{
    SVECTOR *way = g_TsutomuConfettiWay;
    SVECTOR *pos;
    s32 i;

    for (i = 0; i < 128; i++, way++)
        if (!(way->pad & 7)) break;
    if (i >= 128) return 99;
    pos = &g_TsutomuConfetti[i];
    way->pad |= 1 | (rand() % 3) << 4;
    pos->vx = (rand() & 0x3FF) - 0x1FF;
    pos->vy = 5000;
    pos->vz = (way->pad >> 4) * 512 - 1024;
    way->vx = 0;
    way->vy = (rand() & 3) - 1;
    pos->pad = 0;
    return i;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 224 of 236 words, same size; where the packet pointer is loaded, and the sheet's CLUT after the constants. Same behaviour: tools/stage_near_miss_diff.py. */
s32 TsutomuConfetti_Draw(void)                                          /* 801DF528 */
{
    SVECTOR gust, wind;
    DVECTOR xy[128];
    s32 z[128];
    MATRIX m;
    SVECTOR *way, *pos;
    DVECTOR *at;
    s32 i;

    gust.vx = 0;
    gust.vy = 0;
    gust.vz = 0;
    wind.vx = 0;
    wind.vz = 0;
    if ((g_MatchFrameCount & 7) == 7) {
        i = -((g_MatchFrameCount >> 3) & 1) * 2 + 1;
        gust.vx = i;
        gust.vz = i;
        gust.vy = g_TsutomuWind.vy;
        if ((rand() & 3) == 3) {
            wind.vx = g_TsutomuWind.vx;
            wind.vz = g_TsutomuWind.vz;
        }
    }
    gust.vx += wind.vx;
    gust.vz += wind.vz;
    CompMatrix(&g_CameraView, &g_StageObject->rig, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    way = g_TsutomuConfettiWay;
    pos = g_TsutomuConfetti;
    at = xy;
    PointList_Project(pos, (s32 *)at, z, 128);
    for (i = 0; i < 128; i++, way++, pos++, at++) {
        if (way->pad & 7) {
            way->vx += gust.vx;
            way->vy += gust.vy;
            way->vz += gust.vz;
            pos->vx += way->vx;
            pos->vy -= way->vy;
            pos->vz += way->vz;
            if (pos->vy < 0) way->pad = 0;
            pos->pad = (pos->pad + 1) & 31;
            if ((u32)((3 - (way->pad >> 4)) * 512 - 96) < 0x1000 && (u16)at->vx < 512 && (u16)at->vy < 240) {
                SPRT *sprite = (SPRT *)g_PrimNext;
                DR_TPAGE *page = (DR_TPAGE *)sprite;
                u16 tpage;

                sprite = (SPRT *)(page + 1);
                g_PrimNext = (u8 *)(sprite + 1);
                SetSprt(sprite);
                tpage = g_TsutomuSheets[0].tpage;
                sprite->r0 = 128;
                sprite->g0 = 128;
                sprite->b0 = 128;
                sprite->x0 = at->vx;
                sprite->y0 = at->vy;
                sprite->u0 = (way->pad >> 4) << 4;
                sprite->v0 = (pos->pad >> 3) << 3;
                sprite->clut = g_TsutomuSheets[0].clut;
                sprite->w = 16;
                sprite->h = 8;
                SetDrawTPage(page, 1, 1, tpage);
                addPrim(&g_OrderingTable[(3 - (way->pad >> 4)) * 512 - 96], sprite);
                addPrim(&g_OrderingTable[(3 - (way->pad >> 4)) * 512 - 96], page);
            }
        }
    }
    return 1;
}

s32 TsutomuFlyer_Add(SVECTOR *pos, s32 x, s32 y, s32 z)                 /* 801DF8D8 */
{
    TsutomuFlyer *f = g_TsutomuFlyers;
    s32 i;

    for (i = 0; i < 8; i++, f++)
        if (!(f->flags & 8)) break;
    if (i >= 8) return 99;
    memset(f, 0, sizeof *f);
    f->flags |= 9;
    f->pos.vx = pos->vx;
    f->pos.vy = pos->vy;
    f->pos.vz = pos->vz;
    f->vel.vx = x;
    f->vel.vy = y;
    f->vel.vz = z;
    return i;
}

s32 TsutomuFlyers_Draw(void)                                            /* 801DF9D0 */
{
    TsutomuFlyer *f;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, f = g_TsutomuFlyers; i < 8; i++, f++) {
        if (f->flags & 8) {
            f->vel.vy -= 4;
            VEC_ADD(SVECTOR, f->pos, f->vel.vx, f->vel.vy, f->vel.vz)
            if (f->pos.vy < 0) f->flags &= ~8;
            Sprite3D_DrawFT4(128, 128, 128, &f->pos, g_TsutomuSheets[0].u, g_TsutomuSheets[0].v + 112,
                             g_TsutomuSheets[0].clut + 0x80, 32, 32, g_TsutomuSheets[0].tpage, 0x100, 0, g_OrderingTable);
        }
    }
    return 1;
}
