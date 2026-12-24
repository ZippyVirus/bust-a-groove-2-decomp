/* shorty_stage_panels.c -- the billboards, swinging panels, floor trail and Fever particles of BAG2 Shorty's stage
 * overlay (stage kind 5, entry 242 item 0, base 801DB1B8). How it works ------------ Billboards are camera-facing
 * textured quads. The overlay has three home-made kinds besides the executable's Sprite3D_* family:
 * ShortyBillboard_Base 801E0094 one point; the quad stands on it (bottom edge at the point). ShortyBillboard_BaseXY
 * 801E1134 the same with separate x and y scales (dead in this overlay: no caller). ShortyBillboard_Rolled 801E3AFC
 * two points (base and base + 500 up); the quad's sides follow the screen line between them and its width turns
 * with g_CameraRoll, so it stays upright on a rolled camera. Their size on screen is the perspective divide by the
 * depth otz (= SZ/4 from RotTransPers): half width = (w * scale * 32 / 5) / otz (32/5 = 6.4 = 4 x 1.6) height = 2 *
 * (h * scale * 4 / otz) Worked example: w = 32 texels, scale 0x94 = 148, otz 0x400 (1024): half width =
 * (32*148*32/5)/1024 = 29 px; with h = 32: height = 2 * (32*148*4/1024) = 2 * 18 = 36 px. The width is 1.6 x the
 * height because the camera matrix's X row is pre-scaled by 1.6 (Camera_BuildView): PS1 pixels in the 512 x 240
 * mode are 1.6 x taller than wide, so a square in the world needs 1.6 x as many pixels across. The posts (19
 * records at 801E4E04, 0x10 bytes) stand at locator 21's vertices; 12 are drawn rolled, 7 based. The 14 hinged
 * panels (801E4F34, 0x60 bytes, ShortyPanel_Draw in shorty_panel.c) swing by sin(phase)/32 + 0x200. The floor trail
 * (ShortyStrip_Draw, shorty_strip.c) is 64 points in two rows along locator 20's vertices 30..93; its height waves
 * with a phase per column. Fever (cue 1) pumps node 31 (a scale pulse of the stage's centre piece) and sprays
 * confetti (30 records, 801E5C24) and sparks (15 records, 801E5FE4) from locator 21's vertex 15. */
#include "shorty_stage.h"

typedef struct { u8 pad[0x0E]; u8 u, v; u8 pad10[4]; u16 clut; u16 tpage; u8 pad18[0x10]; s16 img_x, img_y; u8 pad2c[4]; } TimRow;
typedef struct { s16 u, v, w, h; } ShortyRect;

typedef struct {                /* 801E4E04, 19 records of 0x10 bytes */
    s16 x, y, z, pad06;
    s16 scale;                  /* +0x08 */
    s16 rect;                   /* +0x0A sprite rectangle */
    s16 clut;                   /* +0x0C CLUT row offset (x 0x40) */
    s16 flip;                   /* +0x0E 1 = mirrored (its low byte is passed) */
} ShortyPost;

typedef struct {                /* 801E5474, 4 records of 0x18 bytes */
    SVECTOR base;               /* +0x00 */
    SVECTOR pos;                /* +0x08 */
    s16 scale;                  /* +0x10 */
    s16 phase;                  /* +0x12 */
    u8 pad14[4];
} ShortyBird;

typedef struct {                /* 801E5C24, 30 records of 0x20 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR origin;             /* +0x08 */
    s16 vx, vy, vz;             /* +0x10 */
    s16 pad16;
    s16 scale;                  /* +0x18 */
    s16 pad1a;
    s16 active;                 /* +0x1C */
    s16 pad1e;
} ShortyConfetti;

typedef struct {                /* 801E5FE4, 15 records of 0x24 bytes */
    SVECTOR pos;                /* +0x00 */
    SVECTOR origin;             /* +0x08 */
    s16 vx, vy, vz;             /* +0x10 */
    s16 pad16;
    s16 scale;                  /* +0x18 */
    s16 pad1a;
    s16 active;                 /* +0x1C */
    s16 alpha;                  /* +0x1E */
    s16 pad20, pad22;
} ShortySpark;

extern TimRow g_TimRow55244;            /* 80055244 */
extern TimRow g_TimRow55274;            /* 80055274 */
extern TimRow g_TimRow552A4;            /* 800552A4 */
extern TimRow g_TimRow55FCC;            /* 80055FCC */
extern TimRow g_TimRow56060;            /* 80056060 */
extern ShortyRect g_ShortyRects[];      /* 801E4084 (data) */
extern ShortyRect g_ShortyFireflyRect;  /* 801E4054 (data) */
extern ShortyRect g_ShortyConfettiRect; /* 801E4164 (data) */
extern s16 g_ShortyPostDX[5];           /* 801E4228 (data) */
extern s16 g_ShortyPostDZ[5];           /* 801E4234 (data) */
extern u16 g_ShortyPostScale[5];        /* 801E4240 (data) */
extern SVECTOR g_ShortyPostCorners[2][4];   /* 801E41C8 (data): plain, mirrored */
extern SVECTOR g_ShortyPostQuads[12][4];    /* 801E6654 */
extern u16 g_ShortyBirdFlip[4];         /* 801E424C (data) */
extern s16 g_ShortyBirdFrames[2];       /* 801DB228 (data): rectangles 0x19, 0x1A */
extern ShortyPost g_ShortyPosts[19];    /* 801E4E04 */
extern u8 g_ShortyPanels[14][0x60];     /* 801E4F34 (layout: readable/shorty_panel.c) */
extern ShortyBird g_ShortyBirds[4];     /* 801E5474 */
extern SVECTOR g_ShortyTrail[2][32];    /* 801E4AD4 the floor trail's two rows */
extern s16 g_ShortyTrailShade[2][32];   /* 801E4CD4 */
extern u16 g_ShortyTrailPhase[32];      /* 801E4D54 */
extern VECTOR g_ShortyPulse;            /* 801E5C04 node 31's scale */
extern s16 g_ShortyPulseAngle;          /* 801E5C14 */
extern s16 g_ShortyPulseTimer;          /* 801E5C16 */
extern s16 g_ShortyPulseSpeed;          /* 801E5C18 */
extern s16 g_ShortyPulseState;          /* 801E5C1A */
extern s16 g_ShortyPulseJitter;         /* 801E4354 (data) */
extern u16 g_ShortyConfettiTick;        /* 801E438C (data) */
extern u16 g_ShortySparkTick;           /* 801E438E (data) */
extern ShortyConfetti g_ShortyConfetti[30];   /* 801E5C24 */
extern ShortySpark g_ShortySparks[15];  /* 801E5FE4 */
extern u8 g_ShortyFeverFx;              /* 801E6642 */

void ShortyPanel_Draw(s16 index);                                           /* 801DF8D4 */
void ShortyStrip_Draw(void);                                                /* 801E33F8 */
void ShortyTex_Scroll2(void *row, s32 x, s32 y, s32 w, s32 h, s32 s, s32 mode);   /* 801DD65C */
void ShortyFx_SpawnConfetti(void);                                          /* 801E1E40 */
void ShortyFx_DrawConfetti(void);                                           /* 801E1EFC */
void ShortyFx_SpawnSpark(void);                                             /* 801E21C8 */
void ShortyFx_DrawSparks(void);                                             /* 801E2334 */
void ShortyBillboard_Base(u32 r, u32 g, u32 b, SVECTOR *pos, /* 801E0094 */
                          u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
void ShortyBillboard_Rolled(u32 r, u32 g, u32 b, SVECTOR *top, /* 801E3AFC */
                            SVECTOR *base, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi,
                            u32 *ot, u8 flip);

#define SIN(a) g_SinTable[(a) & 0xFFF]
#define COS(a) g_SinTable[((a) & 0xFFF) + 0x400]
#define LOC(n) (g_StageObject->node[n].mesh->v)

/* ============================================================================================================ */
/* 801DEC68: posts, birds and panels at locator 21's vertices; the posts' static corner quads */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 511 words, 572 bytes shorter. */
void ShortyFx_InitPanels(void)
{
    ShortyPost *p = g_ShortyPosts;
    SVECTOR *v = LOC(21);
    s32 i;
    u32 a;

    for (i = 0; i < 10; i = (s16)(i + 1), p++) {
        p->y = 0x415;
        p->x = (v[i].vx >> 2) + 100;
        p->scale = 0x94;
        p->rect = 6;
        p->clut = 4;
        p->flip = 0;
        p->z = v[i].vz >> 2;
        if ((u32)(i - 5) < 13)
            p->flip = 1;
        if (i == 8)
            p->flip = 0;
    }
    for (i = 0; i < 2; i = (s16)(i + 1), p++) {
        p->y = 0x2F2;
        p->x = v[10 + i].vx >> 2;
        p->scale = 0x50;
        p->rect = 7;
        p->clut = 3;
        p->flip = 0;
        p->z = v[10 + i].vz >> 2;
    }
    for (i = 0; i < 2; i = (s16)(i + 1), p++) {
        p->x = v[12 + i].vx >> 2;
        p->y = v[12 + i].vy >> 2;
        p->scale = 0x50;
        p->rect = 9;
        p->clut = 2;
        p->flip = 0;
        p->z = v[12 + i].vz >> 2;
    }
    for (i = 0; i < 5; i = (s16)(i + 1), p++) {
        p->x = g_ShortyPostDX[i] + (v[3].vx >> 2);
        p->y = v[3].vy >> 2;
        p->z = g_ShortyPostDZ[i] + (v[3].vz >> 2);
        if (i > 2) {
            p->x = g_ShortyPostDX[i] + (v[11].vx >> 2);
            p->y = v[11].vy >> 2;
            p->z = g_ShortyPostDZ[i] + (v[11].vz >> 2);
        }
        p->rect = 8;
        p->clut = 1;
        p->flip = 0;
        p->scale = g_ShortyPostScale[i];
    }
    {
        ShortyBird *b = g_ShortyBirds;
        for (i = 0; i < 4; i = (s16)(i + 1), b++) {
            SVECTOR *q = &v[12 + (i & 1)];
            b->base.vx = q->vx >> 2;
            b->base.vy = q->vy >> 2;
            b->scale = 0x20;
            b->phase = (i & 3) << 10;
            b->base.vz = q->vz >> 2;
        }
    }
    for (i = 0, a = 0; i < 14; i = (s16)(i + 1), a += 0x555) {
        u8 *pn = g_ShortyPanels[i];
        SVECTOR *w = LOC(21);
        SVECTOR *q = &w[i & 3];

        *(s16 *)(pn + 0x00) = q->vx >> 2;
        *(s16 *)(pn + 0x02) = q->vy >> 2;
        *(s16 *)(pn + 0x04) = q->vz >> 2;
        *(s32 *)(pn + 0x48) = 0x1000;
        *(s32 *)(pn + 0x4C) = 0x1000;
        *(s32 *)(pn + 0x50) = 0x1000;
        *(s16 *)(pn + 0x38) = 0x100;
        *(s16 *)(pn + 0x3A) = a & 0xFFF;
        *(s16 *)(pn + 0x3C) = 0;
        *(s16 *)(pn + 0x40) = 0;
        *(s16 *)(pn + 0x42) = 0;
        *(s16 *)(pn + 0x44) = 0;
        *(s16 *)(pn + 0x08) = -200; *(s16 *)(pn + 0x0A) = 500; *(s16 *)(pn + 0x0C) = 0;
        *(s16 *)(pn + 0x10) = 200;  *(s16 *)(pn + 0x12) = 500; *(s16 *)(pn + 0x14) = 0;
        *(s16 *)(pn + 0x18) = -200; *(s16 *)(pn + 0x1A) = 250; *(s16 *)(pn + 0x1C) = 0;
        *(s16 *)(pn + 0x20) = 200;  *(s16 *)(pn + 0x22) = 250; *(s16 *)(pn + 0x24) = 0;
        *(s16 *)(pn + 0x28) = -200; *(s16 *)(pn + 0x2A) = 0;   *(s16 *)(pn + 0x2C) = 0;
        *(s16 *)(pn + 0x30) = 200;  *(s16 *)(pn + 0x32) = 0;   *(s16 *)(pn + 0x34) = 0;
        *(s16 *)(pn + 0x58) = rand() & 0xFFF;
        if (i > 11) {
            *(s16 *)(pn + 0x00) = w[14].vx >> 2;
            *(s16 *)(pn + 0x02) = w[14].vy >> 2;
            *(s16 *)(pn + 0x38) = 0x280;
            *(s16 *)(pn + 0x3A) = 0x680;
            *(s16 *)(pn + 0x04) = w[14].vz >> 2;
            if (i > 12)
                *(s16 *)(pn + 0x3A) = 0xA00;
            *(s16 *)(pn + 0x08) = -200; *(s16 *)(pn + 0x0A) = 500; *(s16 *)(pn + 0x0C) = 0;
            *(s16 *)(pn + 0x10) = 200;  *(s16 *)(pn + 0x12) = 500; *(s16 *)(pn + 0x14) = 0;
            *(s16 *)(pn + 0x18) = -200; *(s16 *)(pn + 0x1A) = 150; *(s16 *)(pn + 0x1C) = 0;
            *(s16 *)(pn + 0x20) = 200;  *(s16 *)(pn + 0x22) = 150; *(s16 *)(pn + 0x24) = 0;
            *(s16 *)(pn + 0x28) = -200; *(s16 *)(pn + 0x2A) = 0;   *(s16 *)(pn + 0x2C) = 0;
            *(s16 *)(pn + 0x30) = 200;  *(s16 *)(pn + 0x32) = 0;   *(s16 *)(pn + 0x34) = 0;
        }
    }
    p = g_ShortyPosts;
    for (i = 0; i < 12; i = (s16)(i + 1), p++) {
        SVECTOR *c = g_ShortyPostCorners[p->flip == 1];
        SVECTOR *q = g_ShortyPostQuads[i];
        s32 k;
        for (k = 0; k < 4; k++) {
            q[k].vx = c[k].vx + p->x;
            q[k].vy = c[k].vy + p->y;
            q[k].vz = c[k].vz + p->z;
        }
    }
}

/* 801DF464: posts (12 rolled, 7 based), the four birds (2-frame flap) and the 14 swinging panels */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 284 words, 88 bytes shorter. */
void ShortyFx_Panels(void)
{
    ShortyPost *p = g_ShortyPosts;
    ShortyBird *b = g_ShortyBirds;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 12; i = (s16)(i + 1), p++) {
        SVECTOR top;
        ShortyRect *r = &g_ShortyRects[p->rect];

        top.vx = p->x;
        top.vz = p->z;
        top.vy = p->y + 500;
        ShortyBillboard_Rolled(0x80, 0x80, 0x80, &top, (SVECTOR *)p, g_TimRow55244.u + (u8)r->u,
                               g_TimRow55244.v + (u8)r->v, g_TimRow55244.clut + p->clut * 0x40, r->w, r->h,
                               g_TimRow55244.tpage, p->scale, 0, g_OrderingTable + 0x180, (u8)p->flip);
    }
    for (i = 0; i < 7; i = (s16)(i + 1), p++) {
        ShortyRect *r = &g_ShortyRects[p->rect];

        ShortyBillboard_Base(0x80, 0x80, 0x80, (SVECTOR *)p, g_TimRow55244.u + (u8)r->u,
                             g_TimRow55244.v + (u8)r->v, g_TimRow55244.clut + p->clut * 0x40, r->w, r->h,
                             g_TimRow55244.tpage, p->scale, 0, g_OrderingTable + 0x140);
    }
    for (i = 0; i < 4; i = (s16)(i + 1), b++) {
        u32 flip, a;
        ShortyRect *r;

        flip = (g_ShortyBirdFlip[i] + 1) & 1;
        g_ShortyBirdFlip[i] = flip;
        a = (u16)b->phase;
        b->phase = (a + (s16)g_FrameStep * 16) & 0xFFF;
        b->pos.vx = b->base.vx + (s16)(g_SinTable[a & 0xFFF] * 0x4B >> 11);
        b->pos.vy = b->base.vy + (g_SinTable[(a & 0xFF) * 16] >> 7) + 0x15E;
        b->pos.vz = b->base.vz + (s16)(g_SinTable[(a & 0xFFF) + 0x400] * 0x4B >> 11);
        r = &g_ShortyRects[g_ShortyBirdFrames[flip]];      /* retail copies the pair to the stack first */
        Sprite3D_DrawFT4(0x80, 0x80, 0x80, &b->pos, g_TimRow552A4.u + (u8)r->u, g_TimRow552A4.v + (u8)r->v,
                         g_TimRow552A4.clut + 0x280, r->w, r->h, g_TimRow552A4.tpage, 0x20, 0,
                         g_OrderingTable + 0x1E0);
    }
    for (i = 0; i < 14; i = (s16)(i + 1)) {
        u8 *pn = g_ShortyPanels[i];
        s16 a = g_SinTable[*(u16 *)(pn + 0x58) & 0xFFF];

        *(u16 *)(pn + 0x58) = (*(u16 *)(pn + 0x58) + 0x20) & 0xFFF;
        *(s16 *)(pn + 0x40) = (a >> 5) + 0x200;
        ShortyPanel_Draw(i);
    }
}

/* 801DFC7C: the floor trail's 64 points (locator 20's vertices 30..61 and 62..93, closed into a loop) and the
 * per-column wave phases 0x3000 - 0x1D7 i */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 9 of 180 words, 164 bytes shorter. */
void ShortyFx_InitTrails(void)
{
    SVECTOR *v = LOC(20);
    s32 i;
    s16 ph;

    for (i = 0; i < 32; i = (s16)(i + 1)) {
        if (i < 31) {
            g_ShortyTrail[0][i].vx = v[30 + i].vx >> 2;
            g_ShortyTrail[0][i].vy = v[30 + i].vy >> 2;
            g_ShortyTrail[0][i].vz = v[30 + i].vz >> 2;
            g_ShortyTrail[0][i + 1].vx = v[31 + i].vx >> 2;
            g_ShortyTrail[0][i + 1].vy = v[31 + i].vy >> 2;
            g_ShortyTrail[0][i + 1].vz = v[31 + i].vz >> 2;
            g_ShortyTrail[1][i].vx = v[62 + i].vx >> 2;
            g_ShortyTrail[1][i].vy = v[62 + i].vy >> 2;
            g_ShortyTrail[1][i].vz = v[62 + i].vz >> 2;
            g_ShortyTrail[1][i + 1].vx = v[63 + i].vx >> 2;
            g_ShortyTrail[1][i + 1].vy = v[63 + i].vy >> 2;
            g_ShortyTrail[1][i + 1].vz = v[63 + i].vz >> 2;
        } else if (i == 31) {
            g_ShortyTrail[1][31].vx = v[62].vx >> 2;
            g_ShortyTrail[1][31].vy = v[62].vy >> 2;
            g_ShortyTrail[1][31].vz = v[62].vz >> 2;
            g_ShortyTrail[0][31].vx = v[30].vx >> 2;
            g_ShortyTrail[0][31].vy = v[30].vy >> 2;
            g_ShortyTrail[0][31].vz = v[30].vz >> 2;
        }
    }
    for (i = 0, ph = 0x3000; i < 32; i = (s16)(i + 1), ph -= 0x1D7) {
        g_ShortyTrailPhase[i] = ph;
        if (i == 31)
            g_ShortyTrailPhase[31] = 0x3000;
    }
}

/* 801DFF4C: the floor trail: a VRAM scroll of its texture, the wave height and shade of each column (columns 22..30
 * dark), then ShortyStrip_Draw */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 82 words, 24 bytes shorter. */
void ShortyFx_Trails(void)
{
    s32 i;
    s16 step = (s16)g_FrameStep;

    ShortyTex_Scroll2(&g_TimRow55274, 0xB8, 0, 0x40, 0x40, 2, 0);
    for (i = 0; i < 32; i = (s16)(i + 1)) {
        u16 *ph = &g_ShortyTrailPhase[i];
        s16 y = (s16)(SIN(*ph) * 0x19 >> 11) + 0x46;
        s16 c;

        g_ShortyTrail[1][i].vy = y;
        g_ShortyTrail[0][i].vy = y;
        c = (s16)(SIN(*ph) * 0x19 >> 11) + 0x32;
        g_ShortyTrailShade[1][i] = c;
        g_ShortyTrailShade[0][i] = c;
        if ((u32)(i - 22) < 9) {
            g_ShortyTrailShade[1][i] = -0x3C;
            g_ShortyTrailShade[0][i] = -0x3C;
        }
        *ph = (*ph + step * 16) & 0xFFF;
    }
    ShortyStrip_Draw();
}

/* ============================================================================================================ */

#define BILLBOARD_X(n) (((n) << 5) / 5)
#include "shorty_billboard_body.h"

/* 801E1134: ShortyBillboard_Base with separate x and y scales (no caller in Shorty's overlay) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 152 words, 20 bytes shorter. */
void ShortyBillboard_BaseXY(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                            s32 xscale, s32 yscale, s32 semi, u32 *ot)
{
    s32 sxy, depth, flag, otz;
    POLY_FT4 *p;

    otz = RotTransPers(pos, &sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->u2 = u;
    p->u0 = u;
    p->v1 = v;
    p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + (u8)w - 1;
    p->tpage = tpage;
    p->v3 = p->v2 = v + (u8)h - 1;
    p->clut = clut;
    {
        s16 hw = (s16)(((w * xscale * 32) / 5) / otz);
        s16 sx = (s16)sxy, sy = (s16)(sxy >> 16);
        s16 top;

        p->x2 = p->x0 = sx - hw;
        p->x3 = p->x1 = sx + hw;
        top = sy + (s16)((h * yscale * 4) / otz) * -2;
        p->y1 = p->y0 = top;
        p->y3 = p->y2 = sy;
    }
    ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

/* ============================================================================================================ */
/* 801E1964 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 17 words, 16 bytes longer. */
void ShortyFx_InitFeverFx(void)
{
    g_ShortyPulse.vx = 0x1000;
    g_ShortyPulse.vy = 0x1000;
    g_ShortyPulse.vz = 0x1000;
    g_ShortyPulseAngle = 0;
    g_ShortyPulseTimer = 100;
    g_ShortyPulseSpeed = 0x180;
    g_ShortyPulseState = 0;
}

/* 801E1998: Fever cue 1: node 31 (the centre piece) swells (state 0, 16 frames), holds (1), bursts confetti and
 * sparks while its angle runs out with a decaying speed (2, 3); node 22 hides while it shows */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 216 words, 44 bytes shorter. */
void ShortyFx_FeverFx(void)
{
    s32 k;

    if (g_ShortyPulseState == 1) {
        s16 t = g_ShortyPulseTimer - (u16)g_FrameStep;
        g_ShortyPulseTimer = t;
        if (t < 1)
            g_ShortyPulseState = 2;
    } else if (g_ShortyPulseState < 2) {
        if (g_ShortyPulseState == 0) {
            g_ShortyPulseAngle += 0x40;
            if (g_ShortyPulseAngle > 0x400) {
                g_ShortyPulseAngle = 0x400;
                g_ShortyPulseState = 1;
            }
        }
    } else if (g_ShortyPulseState == 2) {
        g_ShortyConfettiTick = (g_ShortyConfettiTick + 1) & 1;
        if (g_ShortyConfettiTick == 0) {
            for (k = 0; k < 5; k++)
                ShortyFx_SpawnConfetti();
            for (k = 0; k < 5; k++)
                ShortyFx_SpawnSpark();
        }
        g_ShortyPulseAngle += g_ShortyPulseSpeed;
        g_ShortyPulseSpeed -= 2;
        if (g_ShortyPulseSpeed < 1)
            g_ShortyPulseSpeed = 0;
        if (g_ShortyPulseAngle > 0x1000) {
            g_ShortyPulseAngle = 0x1000;
            g_ShortyPulseState = 3;
        }
    } else if (g_ShortyPulseState == 3) {
        g_ShortyPulseAngle += g_ShortyPulseSpeed;
        g_ShortyPulseSpeed -= 2;
        if (g_ShortyPulseSpeed < 1)
            g_ShortyPulseSpeed = 0;
    }
    g_ShortyPulse.vx = (SIN(g_ShortyPulseAngle) >> 2) + g_ShortyPulseJitter + 0x1000;
    g_ShortyPulse.vy = 0x1000 - (SIN(g_ShortyPulseAngle) >> 2);
    {
        StageNode *n = g_StageObject->node;
        g_ShortyPulseJitter = -g_ShortyPulseJitter;
        g_ShortyPulse.vz = g_ShortyPulse.vx;
        Copy32Bytes(n[31].local, &g_IdentityMatrix);
        ScaleMatrix(n[31].local, &g_ShortyPulse);
    }
    ShortyFx_DrawConfetti();
    g_ShortySparkTick = (g_ShortySparkTick + 1) & 3;
    if (g_ShortySparkTick == 0)
        for (k = 0; k < 2; k++)
            ShortyFx_SpawnSpark();
    ShortyFx_DrawSparks();
    if (g_ShortyFeverFx == 1) {
        g_StageObject->draw[0x16] = 0;
        g_StageObject->draw[0x1F] = 1;
    } else {
        g_StageObject->draw[0x16] = 1;
        g_StageObject->draw[0x1F] = 0;
    }
}

/* 801E1CF8: confetti at rest at locator 21's vertex 15, each with a random horizontal direction (15/1024 x unit)
 * and size */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 82 words, 20 bytes shorter. */
void ShortyFx_InitConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    SVECTOR *v = LOC(21);
    s32 i;

    for (i = 0; i < 30; i = (s16)(i + 1), c++) {
        u32 r;

        c->origin.vx = v[15].vx >> 2;
        c->origin.vy = v[15].vy >> 2;
        c->origin.vz = v[15].vz >> 2;
        r = rand();
        c->vy = -150;
        c->pad1a = 0;
        c->pad1e = 0;
        c->vx = (s16)(g_SinTable[(r & 0xFFF) + 0x400] * 0xF >> 10);
        c->vz = (s16)(g_SinTable[r & 0xFFF] * 0xF >> 10);
        c->scale = rand() % 32 + 0x40;
        c->active = 0;
    }
}

/* 801E1E40: launch one free piece of confetti upward at 200..299 a frame */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 34 of 47 words, 12 bytes shorter. */
void ShortyFx_SpawnConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    s32 i;

    for (i = 0; i < 30; i++, c++) {
        if (c->active == 0) {
            s32 r;
            c->pos.vx = c->origin.vx;
            c->pos.vy = c->origin.vy;
            c->pos.vz = c->origin.vz;
            r = rand();
            c->pad1a = 0;
            c->pad1e = 0;
            c->active = 1;
            c->vy = r % 100 - 300;
            return;
        }
    }
}

/* 801E1EFC: confetti flight (gravity 20 a frame on the upward speed), dies at height 0 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 22 of 85 words, 4 bytes shorter. */
void ShortyFx_DrawConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 30; i++, c++) {
        if (c->active == 1) {
            s16 y;

            c->pos.vx += c->vx;
            y = c->pos.vy - c->vy;
            c->pos.vy = y;
            c->pos.vz += c->vz;
            c->vy += 0x14;
            if (y < 1)
                c->active = 0;
            Sprite3D_DrawFT4(0x80, 0x80, 0x80, &c->pos, g_TimRow55274.u + (u8)g_ShortyConfettiRect.u,
                             g_TimRow55274.v + (u8)g_ShortyConfettiRect.v, g_TimRow55274.clut + 0x100,
                             g_ShortyConfettiRect.w, g_ShortyConfettiRect.h, g_TimRow55274.tpage, c->scale, 0,
                             g_OrderingTable + 0x200);
        }
    }
}

/* 801E2050: sparks at rest at locator 21's vertex 15 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 94 words, 24 bytes shorter. */
void ShortyFx_InitSparks(void)
{
    ShortySpark *s = g_ShortySparks;
    SVECTOR *v = LOC(21);
    s32 i;

    for (i = 0; i < 15; i = (s16)(i + 1), s++) {
        u32 a;

        s->origin.vx = v[15].vx >> 2;
        s->origin.vy = v[15].vy >> 2;
        s->origin.vz = v[15].vz >> 2;
        a = (rand() % 0x200 - 0x100) & 0xFFF;
        s->vz = 0;
        s->pad1a = 0;
        s->pad20 = 0;
        s->vx = (s16)(g_SinTable[a] * 0x19 >> 11);
        s->vy = (s16)(g_SinTable[a + 0x400] * 0x19 >> 11);
        s->scale = rand() % 32 + 0x40;
        s->active = 0;
        s->alpha = 0x80;
    }
}

/* 801E21C8: launch one free spark within +-22.5 degrees of straight up */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 86 of 91 words, same size. */
void ShortyFx_SpawnSpark(void)
{
    ShortySpark *s = g_ShortySparks;
    s32 i;

    for (i = 0; i < 15; i = (s16)(i + 1), s++) {
        if (s->active == 0) {
            u32 a;
            s32 r;

            s->pos.vx = s->origin.vx;
            s->pos.vy = s->origin.vy;
            s->pos.vz = s->origin.vz;
            a = (rand() % 0x200 - 0x100) & 0xFFF;
            s->vx = (s16)(g_SinTable[a] * 0x4B >> 11);
            r = rand();
            s->vz = 0;
            s->pad1a = 0;
            s->pad20 = 0;
            s->vy = (s16)(g_SinTable[a + 0x400] * 0x4B >> 11) + r % 20;
            s->scale = rand() % 128 + 0x40;
            s->active = 1;
            s->alpha = 0x80;
            return;
        }
    }
}

/* 801E2334: sparks fly (gravity 7, drag of g_FrameStep on x), grow by 4, fade by 3 (additive sprites, OT 0x180) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 9 of 104 words, 16 bytes longer. */
void ShortyFx_DrawSparks(void)
{
    ShortySpark *s = g_ShortySparks;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 15; i++, s++) {
        if (s->active == 1) {
            s16 vy, a;
            u8 c;

            s->pos.vx += s->vx;
            s->pos.vy += s->vy;
            vy = s->vy - 7;
            s->vy = vy;
            s->pos.vz += s->vz;
            s->vx -= (s16)g_FrameStep;
            if (vy < 1)
                s->vy = 0;
            a = s->alpha - 3;
            s->alpha = a;
            s->scale += 4;
            if (a < 1) {
                s->alpha = 0;
                s->active = 0;
            }
            c = (u8)s->alpha;
            Sprite3D_DrawFT4(c, c, c, &s->pos, g_TimRow55FCC.u + (u8)g_ShortyFireflyRect.u,
                             g_TimRow55FCC.v + (u8)g_ShortyFireflyRect.v, g_TimRow56060.clut + 0x2C0,
                             g_ShortyFireflyRect.w, g_ShortyFireflyRect.h, g_TimRow55FCC.tpage, s->scale, 2,
                             g_OrderingTable + 0x180);
        }
    }
}
