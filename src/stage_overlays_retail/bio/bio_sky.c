/*
 * bio_sky.c -- the sky of BAG2 Bi-O's stage (clouds and lightning), the storm's palettes and lights, and the
 * billboard that can be mirrored. Retail reconstruction.
 *
 * The sky is drawn flat: a picture's x is an angle, 1,024 steps to the turn, and the 512 steps around the camera's
 * heading fill the screen. Its height follows a point 7 camera lengths ahead on the horizon.
 */
#include "bio_stage.h"

typedef struct { s32 u, v, w, h, clut; } BioSkyPicture;
extern BioSkyPicture g_BioSkyPictures[4];   /* 801E2C1C the cloud and three bolts */
extern SVECTOR g_CameraAngles;              /* 8005E530 */
extern MATRIX g_CameraRot;                  /* 8005E500 */

typedef struct {                /* 0x34 bytes, PsyQ */
    u32 tag;
    u8 r0, g0, b0, code; s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1; s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, p2; s16 x2, y2; u8 u2, v2; u16 pad2;
    u8 r3, g3, b3, p3; s16 x3, y3; u8 u3, v3; u16 pad3;
} POLY_GT4;
void SetPolyGT4(POLY_GT4 *p);                                     /* 8004AEAC */
VECTOR *VectorNormal(VECTOR *in, VECTOR *out);                    /* 8004540C length 4096 */

typedef struct { u8 b[8]; } LightWord2;
typedef struct { LightWord2 a, b, c; } LightParam;
typedef struct { u8 r, g, b, cd; } LightColour;
/* one preset is three lights; `light` being an array inside a structure decides the operand order of two additions */
typedef struct { LightColour light[3]; } LightColourPreset;
typedef struct { MATRIX light[3]; } LightMatrixPreset;
typedef struct { LightParam light[3]; } LightParamPreset;
extern LightColourPreset *g_BioLightPresetColour[4];     /* 801E2DBC */
extern LightMatrixPreset *g_BioLightPresetMatrix[4];   /* 801E2DCC */
extern LightParamPreset *g_BioLightPresetParam[4];       /* 801E2DDC */
extern LightParam g_LightTargetParam[];     /* 80060710 3 x 0x18 bytes */
extern MATRIX g_LightTargetMatrix[];        /* 80060758 */
extern s32 g_LightTimeA[3];                 /* 800607B8 */
extern s32 g_LightTimeB[3];                 /* 800607C8 */
extern LightColour g_LightTargetColour[3];  /* 800607D8 */
extern s32 g_LightTimeC[3];                 /* 800607E8 */
extern s32 g_LightElapsedA[3];              /* 800608A0 */
extern s32 g_LightElapsedB[3];              /* 800608B0 */
extern s32 g_LightElapsedC[3];              /* 800608D0 */

/* 801DF8A4 */
void BioSky_Step(void)
{
    BioSkyPiece *list[2] = { g_BioBolts, g_BioClouds };
    BioSkyPicture *pic = g_BioSkyPictures;
    BioSkyPiece *s;
    VECTOR ahead;
    SVECTOR pos;
    DVECTOR sxy;
    s32 depth, flag;
    POLY_GT4 *p;
    s16 i, j, left, x;
    s32 right, y;
    s16 heading;

    if ((rand() & g_BioStorm.mask) == 0 && g_BioStormOn == 1) {
        g_BioStorm.flash = 1;
        s = list[1];
        for (j = 0; j < 2; j++) {
            s->top = 160;
            s->bottom = 160;
            s++;
        }
        s = list[0];
        for (j = 0; j < 3; j++) {
            s->x = rand() & 0x3FF;
            s->y = (rand() & 15) + 72;
            s->top = 160;
            s->bottom = 160;
            s++;
        }
    }
    s = list[0];
    for (j = 0; j < 3; j++) {
        s->top -= 6;
        s->bottom -= 6;
        if (s->top <= 0) {
            s->top = 0;
            s->bottom = 0;
        }
        s++;
    }
    if (g_BioDusk == 1) {
        s = list[1];
        for (j = 0; j < 2; j++) {
            s->top -= 2;
            s->bottom -= 2;
            if (g_BioStormOn == 1) {
                s->top -= 2;
                s->bottom -= 2;
            }
            if (s->top < 114)
                s->top = 114;
            if (s->bottom < 70)
                g_BioRaining = 1;
            if (s->bottom < 32)
                s->bottom = 32;
            s++;
        }
    }
    ahead.vx = g_CameraRot.m[2][0];
    ahead.vy = 0;
    ahead.vz = g_CameraRot.m[2][2];
    VectorNormal(&ahead, &ahead);
    pos.vx = (ahead.vx << 2) + (ahead.vx << 1) + ahead.vx;      /* 7 times as far */
    pos.vy = 0;
    pos.vz = (ahead.vz << 2) + (ahead.vz << 1) + ahead.vz;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    RotTransPers(&pos, (s32 *)&sxy, &depth, &flag);
    y = sxy.vy;
    heading = -g_CameraAngles.vy;
    heading &= 0x3FF;
    left = heading - 0x100;
    right = heading + 0x100;
    for (i = 0; i < 2; i++) {
        for (s = list[i]; s->picture != 999; s++) {
            /* the sky repeats every 0x400. The sums are written as addresses because retail adds `x` last. */
            x = 9999;
            if (left < s->x + pic[s->picture].w * 2 && s->x < right)
                x = left;
            if (left < (s32)&((u8 *)s->x)[pic[s->picture].w * 2 + 0x400] && s->x + 0x400 < right)
                x = left - 0x400;
            if (left < (s32)&((u8 *)s->x)[pic[s->picture].w * 2 - 0x400] && s->x - 0x400 < right)
                x = left + 0x400;
            if (x != 9999) {
                p = NEXT_PRIM(POLY_GT4);
                SetPolyGT4(p);
                p->r0 = s->top;
                p->g0 = s->top;
                p->b0 = s->top;
                p->r1 = s->top;
                p->g1 = s->top;
                p->b1 = s->top;
                p->r2 = s->bottom;
                p->g2 = s->bottom;
                p->b2 = s->bottom;
                p->r3 = s->bottom;
                p->g3 = s->bottom;
                p->b3 = s->bottom;
                p->clut = g_BioSheets[4].clut + pic[s->picture].clut;
                p->tpage = g_BioSheets[4].tpage;
                if (s->semi != 0) {
                    SetSemiTrans(p, 1);
                    p->tpage |= (s->semi - 1) << 5;
                }
                setUVWH(p, pic[s->picture].u, pic[s->picture].v,
                        pic[s->picture].w - 1, pic[s->picture].h - 1);
                setXYWH(p, s->x - x, y - s->y, s->w, s->h);
                addPrim(&g_OrderingTable[i + 0xFFB], p);
            }
        }
    }
}

/* 801E0018: how far each part of the model is moved back in the ordering table */
s32 BioStage_ResetBias(void)
{
    s16 i;

    for (i = 0; i < g_StageObject->nodes; i++) {
        if (i != 4)
            g_StageObject->ot_bias[i] = 0;
        if (i == 11 || i == 51)
            g_StageObject->ot_bias[i] = 0x100;
        if (i == 44 || i == 45)
            g_StageObject->ot_bias[i] = 0x80;
        if (i == 21 || i == 16)
            g_StageObject->ot_bias[i] = -0x40;
        if (i == 34 || i == 29)
            g_StageObject->ot_bias[i] = -0x40;
    }
}

/* 801E0118: a billboard centred on its point, mirrored when `flip` is set */
void BioSprite_DrawFlip(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                        s32 scale, s32 semi, u32 *ot, s16 flip)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, hw, hh;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        hw = (w * scale * 32) / 5 / otz;
        hh = (h * scale * 4) / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        if (flip == 0) {
            p->u0 = p->u2 = u;
            p->v0 = p->v1 = v;
            p->u1 = p->u3 = u + w - 1;
            p->v2 = p->v3 = v + h - 1;
        } else {
            p->u0 = p->u2 = u + w - 1;
            p->v0 = p->v1 = v;
            p->u1 = p->u3 = u;
            p->v2 = p->v3 = v + h - 1;
        }
        p->clut = clut;
        p->tpage = tpage;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh;
        p->y2 = p->y3 = sxy.vy + hh;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E03B4: start a blend of the executable's three lights to preset `preset` over `frames` frames */
void BioStage_SetLightPreset(s8 preset, s32 frames)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Copy32Bytes(&g_LightTargetMatrix[i], &g_BioLightPresetMatrix[preset]->light[i]);
        g_LightTargetParam[i].a = g_BioLightPresetParam[preset]->light[i].a;
        g_LightTargetParam[i].b = g_BioLightPresetParam[preset]->light[i].b;
        g_LightTargetParam[i].c = g_BioLightPresetParam[preset]->light[i].c;
        g_LightTargetColour[i] = g_BioLightPresetColour[preset]->light[i];
        g_LightElapsedC[i] = 0;
        g_LightTimeC[i] = frames;
        g_LightElapsedA[i] = 0;
        g_LightTimeA[i] = frames;
        g_LightElapsedB[i] = 0;
        g_LightTimeB[i] = frames;
    }
}

/* 801E0574 */
void BioStorm_Init(void)
{
    TimSprite *sheet7 = &g_BioSheets[7], *sheet0 = &g_BioSheets[0], *sheet8 = &g_BioSheets[8], *sheet3 = &g_BioSheets[3];
    TimSprite *sheet6 = &g_BioSheets[6], *sheet1 = &g_BioSheets[1];
    BioStorm *storm = &g_BioStorm;
    s16 from0[4] = { 0, 4, 8, 12 };
    s16 from3[4] = { 0, 4, 8, 12 };
    s16 to0[4] = { 0, 6, 8, 10 };
    s16 to3[4] = { 0, 1, 2, 3 };
    RECT r;
    s16 i;

    for (i = 0; i < 4; i++) {
        COPY_CLUT(sheet7, from0[i], sheet0, to0[i])
        COPY_CLUT(sheet8, from3[i], sheet3, to3[i])
    }
    COPY_CLUT(sheet6, 12, sheet1, 6)
    storm->state = 0;
    storm->tick = 0;
    storm->flash = 0;
    storm->mask = 0x7F;
    storm->r = 150;
    storm->g = 150;
    storm->b = 150;
    for (i = 0; i < 4; i++)
        storm->step[i] = 0;
}

/* 801E07F0 */
void BioStorm_Step(void)
{
    TimSprite *sheet7 = &g_BioSheets[7], *sheet0 = &g_BioSheets[0], *sheet8 = &g_BioSheets[8], *sheet3 = &g_BioSheets[3];
    TimSprite *sheet6 = &g_BioSheets[6], *sheet1 = &g_BioSheets[1];
    BioStorm *storm = &g_BioStorm;
    s16 from0[4] = { 0, 4, 8, 12 };
    s16 from3[4] = { 0, 4, 8, 12 };
    s16 to0[4] = { 0, 6, 8, 10 };
    s16 to3[4] = { 0, 1, 2, 3 };
    RECT r;
    s16 i;

    if (storm->flash == 1) {
        for (i = 0; i < 4; i++)
            storm->step[i] = 0;
        storm->flash = 0;
    }
    switch (storm->state) {
    case 0:
        BioStage_SetLightPreset(1, 0x40);
        storm->state = 1;
        break;
    case 1:
        storm->tick = (storm->tick + 1) & 7;
        if (storm->tick == 0) {
            for (i = 0; i < 4; i++) {
                COPY_CLUT(sheet7, from0[i] + storm->step[i], sheet0, to0[i])
                COPY_CLUT(sheet8, from3[i] + storm->step[i], sheet3, to3[i])
                if (i == 0)
                    COPY_CLUT_STEP(sheet6, 12, storm->step[0], sheet1, 6)
                storm->step[i]++;
                if (storm->step[i] >= 4)
                    storm->step[i] = 3;
            }
        }
        break;
    }
}
