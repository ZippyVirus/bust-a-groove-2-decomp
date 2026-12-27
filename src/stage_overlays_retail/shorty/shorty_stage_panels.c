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

extern s16 g_ShortyPostDX[5];           /* 801E4228 (data) */
extern s16 g_ShortyPostDZ[5];           /* 801E4234 (data) */
extern s16 g_ShortyPostScale[5];        /* 801E4240 (data) */
extern SVECTOR g_ShortyPostCorners[2][4];   /* 801E41C8 (data): plain, mirrored */
extern SVECTOR g_ShortyPostQuads[12][4];    /* 801E6654 */
extern s16 g_ShortyBirdFlip[4];         /* 801E424C (data) */
typedef struct { s16 rect[2]; } BirdFrames;
extern BirdFrames g_ShortyBirdFrames;   /* 801DB228 (data): rectangles 0x19, 0x1A */
extern ShortyPost g_ShortyPosts[19];    /* 801E4E04 */
extern ShortyBird g_ShortyBirds[4];     /* 801E5474 */
typedef struct { VECTOR scale; s16 angle, timer, speed, state; } ShortyPulse;
extern ShortyPulse g_ShortyPulse;       /* 801E5C04 node 31's scale and its clock */
extern s16 g_ShortyPulseJitter;         /* 801E4354 (data) */
extern u16 g_ShortyConfettiTick;        /* 801E438C (data) */
extern u16 g_ShortySparkTick;           /* 801E438E (data) */
extern ShortyConfetti g_ShortyConfetti[30];   /* 801E5C24 */
extern ShortySpark g_ShortySparks[15];  /* 801E5FE4 */
extern s8 g_ShortyFeverFx;              /* 801E6642 */

void ShortyPanel_Draw(s16 index);                                           /* 801DF8D4 */
void ShortyStrip_Draw(void);                                                /* 801E33F8 */
void ShortyTex_Scroll2(void *row, s32 x, s32 y, s32 w, s32 h, s32 s, s32 mode);   /* 801DD65C */
void ShortyFx_SpawnConfetti(void);                                          /* 801E1E40 */
void ShortyFx_DrawConfetti(void);                                           /* 801E1EFC */
void ShortyFx_SpawnSpark(void);                                             /* 801E21C8 */
void ShortyFx_DrawSparks(void);                                             /* 801E2334 */
void ShortyBillboard_Base(u8 r, u8 g, u8 b, SVECTOR *pos, /* 801E0094 */
                          u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi, u32 *ot);
void ShortyBillboard_Rolled(u8 r, u8 g, u8 b, SVECTOR *top, /* 801E3AFC */
                            SVECTOR *base, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi,
                            u32 *ot, u8 flip);

#define LOC(n) (g_StageObject->node[n].mesh->v)

/* ============================================================================================================ */
/* 801DEC68: posts, birds and panels at locator 21's vertices; the posts' static corner quads */
void ShortyFx_InitPanels(void)
{
    ShortyPost *p = g_ShortyPosts;
    ShortyPanel *pn = g_ShortyPanels;
    ShortyBird *b = g_ShortyBirds;
    StageMesh *m = g_StageObject->node[21].mesh;
    s16 i;

    for (i = 0; i < 10; i++) {
        p->x = (m->v[i].vx >> 2) + 100;
        p->y = 0x415;
        p->z = m->v[i].vz >> 2;
        p->scale = 0x94;
        p->rect = 6;
        p->clut = 4;
        p->flip = 0;
        if (i >= 5 && i < 18)
            p->flip = 1;
        if (i == 8)
            p->flip = 0;
        p++;
    }
    for (i = 0; i < 2; i++) {
        p->x = m->v[i + 10].vx >> 2;
        p->y = 0x2F2;
        p->z = m->v[i + 10].vz >> 2;
        p->scale = 0x50;
        p->rect = 7;
        p->clut = 3;
        p->flip = 0;
        p++;
    }
    for (i = 0; i < 2; i++) {
        p->x = m->v[i + 12].vx >> 2;
        p->y = m->v[i + 12].vy >> 2;
        p->z = m->v[i + 12].vz >> 2;
        p->scale = 0x50;
        p->rect = 9;
        p->clut = 2;
        p->flip = 0;
        p++;
    }
    for (i = 0; i < 5; i++) {
        p->x = g_ShortyPostDX[i] + (m->v[3].vx >> 2);
        p->y = m->v[3].vy >> 2;
        p->z = g_ShortyPostDZ[i] + (m->v[3].vz >> 2);
        if (i > 2) {
            p->x = g_ShortyPostDX[i] + (m->v[11].vx >> 2);
            p->y = m->v[11].vy >> 2;
            p->z = g_ShortyPostDZ[i] + (m->v[11].vz >> 2);
        }
        p->scale = g_ShortyPostScale[i];
        p->rect = 8;
        p->clut = 1;
        p->flip = 0;
        p++;
    }
    for (i = 0; i < 4; i++) {
        b->base.vx = m->v[(i & 1) + 12].vx >> 2;
        b->base.vy = m->v[(i & 1) + 12].vy >> 2;
        b->base.vz = m->v[(i & 1) + 12].vz >> 2;
        b->scale = 0x20;
        b->phase = (i & 3) << 10;
        b++;
    }
    for (i = 0; i < 14; i++) {
        m = g_StageObject->node[21].mesh;
        pn->pos.vx = m->v[i & 3].vx >> 2;
        pn->pos.vy = m->v[i & 3].vy >> 2;
        pn->pos.vz = m->v[i & 3].vz >> 2;
        pn->scale.vx = 0x1000;
        pn->scale.vy = 0x1000;
        pn->scale.vz = 0x1000;
        pn->rot.vx = 0x100;
        pn->rot.vy = (i * 0x555) & 0xFFF;
        pn->rot.vz = 0;
        pn->swing.vx = 0;
        pn->swing.vy = 0;
        pn->swing.vz = 0;
        VEC_SET(SVECTOR, &pn->upper[0], -200, 500, 0);
        VEC_SET(SVECTOR, &pn->upper[1], 200, 500, 0);
        VEC_SET(SVECTOR, &pn->lower[0], -200, 250, 0);
        VEC_SET(SVECTOR, &pn->lower[1], 200, 250, 0);
        VEC_SET(SVECTOR, &pn->lower[2], -200, 0, 0);
        VEC_SET(SVECTOR, &pn->lower[3], 200, 0, 0);
        pn->phase = rand() & 0xFFF;
        if (i > 11) {
            pn->pos.vx = m->v[14].vx >> 2;
            pn->pos.vy = m->v[14].vy >> 2;
            pn->pos.vz = m->v[14].vz >> 2;
            pn->rot.vx = 0x280;
            pn->rot.vy = 0x680;
            if (i > 12)
                pn->rot.vy = 0xA00;
            VEC_SET(SVECTOR, &pn->upper[0], -200, 500, 0);
            VEC_SET(SVECTOR, &pn->upper[1], 200, 500, 0);
            VEC_SET(SVECTOR, &pn->lower[0], -200, 150, 0);
            VEC_SET(SVECTOR, &pn->lower[1], 200, 150, 0);
            VEC_SET(SVECTOR, &pn->lower[2], -200, 0, 0);
            VEC_SET(SVECTOR, &pn->lower[3], 200, 0, 0);
        }
        pn++;
    }
    p = g_ShortyPosts;
    for (i = 0; i < 12; i++) {
        if (p->flip == 1) {
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][0], g_ShortyPostCorners[1][0].vx + p->x, g_ShortyPostCorners[1][0].vy + p->y,
                    g_ShortyPostCorners[1][0].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][1], g_ShortyPostCorners[1][1].vx + p->x, g_ShortyPostCorners[1][1].vy + p->y,
                    g_ShortyPostCorners[1][1].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][2], g_ShortyPostCorners[1][2].vx + p->x, g_ShortyPostCorners[1][2].vy + p->y,
                    g_ShortyPostCorners[1][2].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][3], g_ShortyPostCorners[1][3].vx + p->x, g_ShortyPostCorners[1][3].vy + p->y,
                    g_ShortyPostCorners[1][3].vz + p->z);
        } else {
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][0], g_ShortyPostCorners[0][0].vx + p->x, g_ShortyPostCorners[0][0].vy + p->y,
                    g_ShortyPostCorners[0][0].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][1], g_ShortyPostCorners[0][1].vx + p->x, g_ShortyPostCorners[0][1].vy + p->y,
                    g_ShortyPostCorners[0][1].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][2], g_ShortyPostCorners[0][2].vx + p->x, g_ShortyPostCorners[0][2].vy + p->y,
                    g_ShortyPostCorners[0][2].vz + p->z);
            VEC_SET(SVECTOR, &g_ShortyPostQuads[i][3], g_ShortyPostCorners[0][3].vx + p->x, g_ShortyPostCorners[0][3].vy + p->y,
                    g_ShortyPostCorners[0][3].vz + p->z);
        }
        p++;
    }
}
/* 801DF464: posts (12 rolled, 7 based), the four birds (2-frame flap) and the 14 swinging panels */
void ShortyFx_Panels(void)
{
    ShortyPost *p = g_ShortyPosts;
    ShortyPanel *pn = g_ShortyPanels;
    ShortyBird *b = g_ShortyBirds;
    SVECTOR top;
    s16 i;
    u16 x, y, z;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 12; i++) {
        x = p->x;
        y = p->y;
        z = p->z;
        top.vx = x;
        top.vy = y + 500;
        top.vz = z;
        ShortyBillboard_Rolled(0x80, 0x80, 0x80, &top, (SVECTOR *)p, g_StageSheets[0].u + g_ShortyRects[p->rect].u, g_StageSheets[0].v + g_ShortyRects[p->rect].v, g_StageSheets[0].clut + p->clut * 0x40,
                               g_ShortyRects[p->rect].w, g_ShortyRects[p->rect].h, g_StageSheets[0].tpage, p->scale, 0, g_OrderingTable + 0x180, p->flip);
        p++;
    }
    for (i = 0; i < 7; i++) {
        x = p->x;
        y = p->y;
        z = p->z;
        ShortyBillboard_Base(0x80, 0x80, 0x80, (SVECTOR *)p, g_StageSheets[0].u + g_ShortyRects[p->rect].u, g_StageSheets[0].v + g_ShortyRects[p->rect].v, g_StageSheets[0].clut + p->clut * 0x40,
                             g_ShortyRects[p->rect].w, g_ShortyRects[p->rect].h, g_StageSheets[0].tpage, p->scale, 0, g_OrderingTable + 0x140);
        p++;
    }
    for (i = 0; i < 4; i++) {
        BirdFrames frames = g_ShortyBirdFrames;
        u16 a;

        g_ShortyBirdFlip[i] = (g_ShortyBirdFlip[i] + 1) & 1;
        a = b->phase;
        b->phase = (b->phase + g_FrameStep * 16) & 0xFFF;
        b->pos.vx = b->base.vx + (SIN(a) * 0x4B >> 11);
        b->pos.vy = b->base.vy + (SIN(a * 16) * 0x20 >> 12) + 0x15E;
        b->pos.vz = b->base.vz + (COS(a) * 0x4B >> 11);
        Sprite3D_DrawFT4(0x80, 0x80, 0x80, &b->pos, g_StageSheets[2].u + g_ShortyRects[frames.rect[g_ShortyBirdFlip[i]]].u, g_StageSheets[2].v + g_ShortyRects[frames.rect[g_ShortyBirdFlip[i]]].v, g_StageSheets[2].clut + 0x280, g_ShortyRects[frames.rect[g_ShortyBirdFlip[i]]].w, g_ShortyRects[frames.rect[g_ShortyBirdFlip[i]]].h, g_StageSheets[2].tpage, 0x20, 0,
                         g_OrderingTable + 0x1E0);
        b++;
    }
    for (i = 0; i < 14; i++) {
        pn->swing.vx = (SIN(pn->phase) * 0x80 >> 12) + 0x200;
        pn->phase = (pn->phase + 0x20) & 0xFFF;
        ShortyPanel_Draw(i);
        pn++;
    }
}
/* 801DFC7C: the floor trail's 64 points (locator 20's vertices 30..61 and 62..93, closed into a loop) and the
 * per-column wave phases 0x3000 - 0x1D7 i */
void ShortyFx_InitTrails(void)
{
    s16 i;
    ShortyTrail *t = &g_ShortyTrail;
    StageMesh *m = g_StageObject->node[20].mesh;

    for (i = 0; i < 32; i++) {
        if (i < 31) {
            VEC_SET(SVECTOR, &t->pt[0][i], m->v[i + 30].vx >> 2, m->v[i + 30].vy >> 2, m->v[i + 30].vz >> 2)
            VEC_SET(SVECTOR, &t->pt[0][i + 1], m->v[i + 31].vx >> 2, m->v[i + 31].vy >> 2, m->v[i + 31].vz >> 2)
            VEC_SET(SVECTOR, &t->pt[1][i], m->v[i + 62].vx >> 2, m->v[i + 62].vy >> 2, m->v[i + 62].vz >> 2)
            VEC_SET(SVECTOR, &t->pt[1][i + 1], m->v[i + 63].vx >> 2, m->v[i + 63].vy >> 2, m->v[i + 63].vz >> 2)
        } else if (i == 31) {
            SVECTOR *c = &t->pt[0][31];
            SVECTOR *a = &t->pt[1][31];
            a->vx = m->v[62].vx >> 2;
            a->vy = m->v[62].vy >> 2;
            a->vz = m->v[62].vz >> 2;
            c->vx = m->v[30].vx >> 2;
            c->vy = m->v[30].vy >> 2;
            c->vz = m->v[30].vz >> 2;
        }
    }
    for (i = 0; i < 32; i++) {
        t->phase[i] = 0x3000 - i * 0x1D7;
        if (i == 31)
            t->phase[31] = 0x3000;
    }
}

/* 801DFF4C: the floor trail: a VRAM scroll of its texture, the wave height and shade of each column (columns 22..30
 * dark), then ShortyStrip_Draw */
void ShortyFx_Trails(void)
{
    ShortyTrail *t = &g_ShortyTrail;
    s16 *c = t->shade[0];
    s16 i;

    ShortyTex_Scroll2(&g_StageSheets[1], 0xB8, 0, 0x40, 0x40, 2, 0);
    for (i = 0; i < 32; i++) {
        SVECTOR *a = &t->pt[0][i];

        a->vy = a[32].vy = (SIN(t->phase[i]) * 0x19 >> 11) + 0x46;
        c[i + 32] = (SIN(t->phase[i]) * 0x19 >> 11);
        c[i + 32] += 0x32;
        c[i] = c[i + 32];
        if (i >= 22 && i <= 30)
            c[i] = c[i + 32] = -0x3C;
        t->phase[i] += g_FrameStep * 16;
        t->phase[i] &= 0xFFF;
    }
    ShortyStrip_Draw();
}

/* ============================================================================================================ */

/* 801E0094: a billboard standing on its point (see shorty_stage_panels.c for the size formula), OT entry otz - 0x60 */
void ShortyBillboard_Base(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, s32 semi, u32 *ot)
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
        p->u0 =     p->u2 = u;
        p->v0 =     p->v1 = v;
        p->clut = clut;
        p->u1 =     p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 =     p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh * 2;
        p->y2 = p->y3 = sxy.vy;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E3AFC: a billboard spanned between two points (top and base), its width turned by the camera roll */
void ShortyBillboard_Rolled(u8 r, u8 g, u8 b, SVECTOR *top, SVECTOR *base, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, s32 semi, u32 *ot, u8 flip)
{
    SVECTOR sxy0, sxy1;         /* screen positions (x, y) */
    s32 depth, flag;
    s32 otz, c, s, ax, ay, bx, by;
    POLY_FT4 *p;

    otz = RotTransPers3(top, base, base, (s32 *)&sxy0, (s32 *)&sxy1, (s32 *)&sxy1, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        c = COS(g_CameraRoll);
        s = SIN(g_CameraRoll);
        ax = (c * w - s * h) * scale >> 12;
        ay = (s * w + c * h) * scale >> 12;
        bx = (c * -w - s * h) * scale >> 12;
        by = (s * -w + c * h) * scale >> 12;
        ax = ax * 32 / 5 / otz;
        ay = ay * 4 / otz;
        bx = bx * 32 / 5 / otz;
        by = by * 4 / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 = p->u2 = u;
        p->v0 = p->v1 = v;
        p->clut = clut;
        p->u1 = p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 = p->v3 = v + h - 1;
        if (flip == 1) {
            p->u0 = p->u2 = u + w - 1;
            p->v0 = p->v1 = v;
            p->clut = clut;
            p->u1 = p->u3 = u;
            p->tpage = tpage;
            p->v2 = p->v3 = v + h - 1;
        }
        p->x0 = sxy0.vx - ax;
        p->y0 = sxy0.vy - ay;
        p->x1 = sxy0.vx - bx;
        p->y1 = sxy0.vy - by;
        p->x2 = sxy1.vx + bx;
        p->y2 = sxy1.vy + by;
        p->x3 = sxy1.vx + ax;
        p->y3 = sxy1.vy + ay;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E1134: ShortyBillboard_Base with separate x and y scales (no caller in Shorty's overlay) */
void ShortyBillboard_BaseXY(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 xscale, s32 yscale, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, hw, hh;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        hw = (w * xscale * 32) / 5 / otz;
        hh = (h * yscale * 4) / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 =     p->u2 = u;
        p->v0 =     p->v1 = v;
        p->clut = clut;
        p->u1 =     p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 =     p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh * 2;
        p->y2 = p->y3 = sxy.vy;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* ============================================================================================================ */
/* 801E1964 */
void ShortyFx_InitFeverFx(void)
{
    g_ShortyPulse.scale.vx = 0x1000;
    g_ShortyPulse.scale.vy = 0x1000;
    g_ShortyPulse.scale.vz = 0x1000;
    g_ShortyPulse.angle = 0;
    g_ShortyPulse.timer = 100;
    g_ShortyPulse.speed = 0x180;
    g_ShortyPulse.state = 0;
}

/* 801E1998: Fever cue 1: node 31 (the centre piece) swells (state 0, 16 frames), holds (1), bursts confetti and
 * sparks while its angle runs out with a decaying speed (2, 3); node 22 hides while it shows */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 187 of 216 words, same size; same instructions; four hoisted address halves sit in other saved registers. */
void ShortyFx_FeverFx(void)
{
    StageNode *n;
    s16 i;
    s16 j;
    s32 a, w;

    switch (g_ShortyPulse.state) {
    case 0:
        g_ShortyPulse.angle += 0x40;
        if (g_ShortyPulse.angle > 0x400) {
            g_ShortyPulse.angle = 0x400;
            g_ShortyPulse.state = 1;
        }
        break;
    case 1:
        g_ShortyPulse.timer -= g_FrameStep;
        if (g_ShortyPulse.timer < 1)
            g_ShortyPulse.state = 2;
        break;
    case 2:
        g_ShortyConfettiTick = (g_ShortyConfettiTick + 1) & 1;
        if (g_ShortyConfettiTick == 0) {
            for (i = 0; i < 5; i++)
                ShortyFx_SpawnConfetti();
            for (i = 0; i < 5; i++)
                ShortyFx_SpawnSpark();
        }
        g_ShortyPulse.angle += g_ShortyPulse.speed;
        g_ShortyPulse.speed -= 2;
        if (g_ShortyPulse.speed < 1)
            g_ShortyPulse.speed = 0;
        if (g_ShortyPulse.angle > 0x1000) {
            g_ShortyPulse.angle = 0x1000;
            g_ShortyPulse.state = 3;
        }
        break;
    case 3:
        g_ShortyPulse.angle += g_ShortyPulse.speed;
        g_ShortyPulse.speed -= 2;
        if (g_ShortyPulse.speed < 1)
            g_ShortyPulse.speed = 0;
        break;
    }
    a = (SIN(g_ShortyPulse.angle) * 0x400 >> 12);
    j = g_ShortyPulseJitter;
    w = j + 0x1000;
    g_ShortyPulse.scale.vx = a + w;
    g_ShortyPulse.scale.vy = -(SIN(g_ShortyPulse.angle) * 0x400 >> 12) + 0x1000;
    g_ShortyPulse.scale.vz = g_ShortyPulse.scale.vx;
    g_ShortyPulseJitter = -j;
    n = &g_StageObject->node[31];
    Copy32Bytes(n->local, &g_IdentityMatrix);
    ScaleMatrix(n->local, &g_ShortyPulse.scale);
    ShortyFx_DrawConfetti();
    g_ShortySparkTick = (g_ShortySparkTick + 1) & 3;
    if (g_ShortySparkTick == 0)
        for (i = 0; i < 2; i++)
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
void ShortyFx_InitConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    StageMesh *m = g_StageObject->node[21].mesh;
    s16 i;

    for (i = 0; i < 30; i++) {
        s16 a;

        c->origin.vx = m->v[15].vx >> 2;
        c->origin.vy = m->v[15].vy >> 2;
        c->origin.vz = m->v[15].vz >> 2;
        a = rand();
        c->vy = -150;
        c->pad1a = 0;
        c->pad1e = 0;
        c->vx = (g_SinTable[(a & 0xFFF) + 0x400] * 0xF >> 10);
        c->vz = (g_SinTable[a & 0xFFF] * 0xF >> 10);
        c->scale = rand() % 32;
        c->scale += 0x40;
        c->active = 0;
        c++;
    }
}

/* 801E1E40: launch one free piece of confetti upward at 200..299 a frame */
void ShortyFx_SpawnConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    s16 i;

    for (i = 0; i < 30; i++) {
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
        c++;
    }
}

/* 801E1EFC: confetti flight (gravity 20 a frame on the upward speed), dies at height 0 */
void ShortyFx_DrawConfetti(void)
{
    ShortyConfetti *c = g_ShortyConfetti;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 30; i++) {
        if (c->active == 1) {
            c->pos.vx += c->vx;
            c->pos.vy -= c->vy;
            c->pos.vz += c->vz;
            c->vy += 0x14;
            if (c->pos.vy < 1)
                c->active = 0;
            Sprite3D_DrawFT4(0x80, 0x80, 0x80, &c->pos, g_StageSheets[1].u + (u8)g_ShortyRects[28].u,
                             g_StageSheets[1].v + (u8)g_ShortyRects[28].v, g_StageSheets[1].clut + 0x100,
                             g_ShortyRects[28].w, g_ShortyRects[28].h, g_StageSheets[1].tpage, c->scale, 0,
                             g_OrderingTable + 0x200);
        }
        c++;
    }
}

/* 801E2050: sparks at rest at locator 21's vertex 15 */
void ShortyFx_InitSparks(void)
{
    ShortySpark *s = g_ShortySparks;
    StageMesh *m = g_StageObject->node[21].mesh;
    s16 i;

    for (i = 0; i < 15; i++) {
        u32 a;

        s->origin.vx = m->v[15].vx >> 2;
        s->origin.vy = m->v[15].vy >> 2;
        s->origin.vz = m->v[15].vz >> 2;
        a = (rand() % 0x200 - 0x100) & 0xFFF;
        s->vz = 0;
        s->pad1a = 0;
        s->pad20 = 0;
        s->vx = (s16)(g_SinTable[a] * 0x19 >> 11);
        s->vy = (s16)(g_SinTable[a + 0x400] * 0x19 >> 11);
        s->scale = rand() % 32 + 0x40;
        s->active = 0;
        s->alpha = 0x80;
        s++;
    }
}

/* 801E21C8: launch one free spark within +-22.5 degrees of straight up */
void ShortyFx_SpawnSpark(void)
{
    ShortySpark *s = g_ShortySparks;
    s16 i;

    for (i = 0; i < 15; i++) {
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
        s++;
    }
}

/* 801E2334: sparks fly (gravity 7, drag of g_FrameStep on x), grow by 4, fade by 3 (additive sprites, OT 0x180) */
void ShortyFx_DrawSparks(void)
{
    ShortySpark *s = g_ShortySparks;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 15; i++) {
        if (s->active == 1) {
            s->pos.vx += s->vx;
            s->pos.vy += s->vy;
            s->pos.vz += s->vz;
            s->vy -= 7;
            s->vx -= g_FrameStep;
            if (s->vy < 1)
                s->vy = 0;
            s->alpha -= 3;
            s->scale += 4;
            if (s->alpha < 1) {
                s->alpha = 0;
                s->active = 0;
            }
            Sprite3D_DrawFT4(s->alpha, s->alpha, s->alpha, &s->pos, g_EffectSheets[0].u + (u8)g_ShortyFxRects[10].u,
                             g_EffectSheets[0].v + (u8)g_ShortyFxRects[10].v, g_EffectSheets[3].clut + 0x2C0,
                             g_ShortyFxRects[10].w, g_ShortyFxRects[10].h, g_EffectSheets[0].tpage, s->scale, 2,
                             g_OrderingTable + 0x180);
        }
        s++;
    }
}
