/*
 * bio_sheets.c -- light beams, the mirrored billboard, the change to the second scene, the two curtains and the two
 * banners of BAG2 Bi-O's stage. Retail reconstruction.
 */
#include "bio_stage.h"

/* a curtain: 5 x 9 points that hang from a node */
typedef struct {                /* 0x3E8 bytes */
    SVECTOR pos;                /* +0x000 */
    SVECTOR point[81];          /* +0x008 45 are used */
    VECTOR scale;               /* +0x290 */
    u8 unused2a0[0x148];
} BioCurtain;
extern BioCurtain g_BioCurtains[2];         /* 801E3CC0 */
typedef struct { s16 x, y; } BioUV;
typedef struct { BioUV uv[4]; } BioTile;
extern BioTile g_BioCurtainTiles[32];       /* 801E28A8 */
extern VECTOR g_BioCurtainScales[2];        /* 801E2BC4 */
extern s16 g_BioCurtainNodes[2];            /* 801E2C04 */
extern s16 g_BioCurtainNodes2[2];           /* 801E2C08 */
extern u16 g_BioCurtainSway;                /* 801E2F18 */

/* a banner: 2 x 5 points between four points of node 4 */
typedef struct {                /* 0x68 bytes */
    SVECTOR point[10];          /* +0x00 */
    s16 z;                      /* +0x50 */
    u16 phase[11];              /* +0x52 [1..3] are used */
} BioBanner;
extern BioBanner g_BioBanners[2];           /* 801E4490 */
extern s16 g_BioBannerPoints[2][4];         /* 801E2C0C */

void BioCurtain_Draw(s16 n, SVECTOR *point, s16 nx, s16 ny);      /* 801DEDF8 */
void BioBanner_Draw(SVECTOR *point);                              /* 801DF534 */

/* 801DE4D8 */
void BioBeam_Draw(BioBeam *beam, u32 *ot)
{
    POLY_G4 *p;
    DR_TPAGE *mode;
    MATRIX view;
    MATRIX m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, 0, { 0, 0, 0 } };
    s32 depth, flag;
    s32 otz;

    p = NEXT_PRIM(POLY_G4);
    mode = NEXT_PRIM(DR_TPAGE);
    SetPolyG4(p);
    SetSemiTrans(p, 1);
    p->r0 = beam->colour[0].r;
    p->g0 = beam->colour[0].g;
    p->b0 = beam->colour[0].b;
    p->r1 = beam->colour[1].r;
    p->g1 = beam->colour[1].g;
    p->b1 = beam->colour[1].b;
    p->r2 = beam->colour[2].r;
    p->g2 = beam->colour[2].g;
    p->b2 = beam->colour[2].b;
    p->r3 = beam->colour[3].r;
    p->g3 = beam->colour[3].g;
    p->b3 = beam->colour[3].b;
    view = g_CameraView;
    RotMatrixYXZ(&beam->rot, &m);
    m.t[0] = beam->pos.vx;
    m.t[1] = beam->pos.vy;
    m.t[2] = beam->pos.vz;
    CompMatrix(&view, &m, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    otz = RotAverage4(&beam->corner[0], &beam->corner[1], &beam->corner[2], &beam->corner[3], (s32 *)&p->x0,
                      (s32 *)&p->x1, (s32 *)&p->x2, (s32 *)&p->x3, &depth, &flag) - 0x60;
    if (otz >= 0 && otz < 0x1000) {
        SetDrawTPage(mode, 1, 1, GetTPage(0, 1, 0, 0));
        addPrim(&ot[otz], p);
        addPrim(&ot[otz], mode);
    }
}

/* 801DE784: ShortyBillboard_Base with the picture mirrored */
void BioSprite_DrawCam(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                       s32 scale, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, hw, hh;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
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
        p->u0 = p->u2 = u + w - 1;
        p->v0 = p->v1 = v;
        p->clut = clut;
        p->u1 = p->u3 = u;
        p->tpage = tpage;
        p->v2 = p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh * 2;
        p->y2 = p->y3 = sxy.vy;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801DE9F4 */
s32 BioFall_Step(void)
{
    switch (g_BioFall.state) {
    case 0:
        g_BioFall.result = BioFade_Step(1);
        if (g_BioFall.result == 1)
            g_BioFall.state = 1;
        break;
    case 1:
        g_BioFall.time -= g_FrameStep;
        g_BioDancerDrop.state = 2;
        BioFade_Step(1);
        if (g_BioFall.time < 1) {
            g_DancerObjects[0]->place[1] = 0;
            g_DancerObjects[2]->place[1] = 0;
            if (g_DancerObjects[1] != 0)
                g_DancerObjects[1]->place[1] = 0;
            if (g_DancerObjects[3] != 0)
                g_DancerObjects[3]->place[1] = 0;
            g_BioFall.time = 0;
            BioStage_ShowNodes(1);
            g_BioFall.state = 2;
        }
        break;
    case 2:
        g_BioFall.result = BioFade_Step(2);
        if (g_BioFall.result == 2) {
            g_BioFall.state = 3;
            return 1;
        }
        break;
    }
    return 0;
}

/* 801DEB44 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 96 of 106 words, same size; the constant -1600 is formed earlier in retail. */
void BioCurtains_Init(void)
{
    BioCurtain *c = g_BioCurtains;
    SVECTOR corner[4];
    StageNode *n;
    s16 i, j;

    for (i = 0; i < 2; i++) {
        n = NODE(g_BioCurtainNodes[i]);
        c->pos.vx = n->world.t[0];
        c->pos.vy = n->world.t[1];
        c->pos.vz = n->world.t[2];
        SET_VECTOR(corner[0], -800, 0, 0);
        SET_VECTOR(corner[1], 800, 0, 0);
        SET_VECTOR(corner[2], -800, -1600, 0);
        SET_VECTOR(corner[3], 800, -1600, 0);
        c->scale.vx = g_BioCurtainScales[i].vx;
        c->scale.vy = g_BioCurtainScales[i].vy;
        c->scale.vz = g_BioCurtainScales[i].vz;
        BioWave_Divide(corner, c->point, 2, 3);
        for (j = 0; j < 9; j++) {
            c->point[j * 5].vz = g_SinTable[j * 256] * 0x400 >> 12;
            c->point[j * 5 + 1].vz = g_SinTable[j * 256] * 0x400 >> 12;
            c->point[j * 5 + 2].vz = g_SinTable[j * 256] * 0x400 >> 12;
            c->point[j * 5 + 3].vz = g_SinTable[j * 256] * 0x400 >> 12;
            c->point[j * 5 + 4].vz = g_SinTable[j * 256] * 0x400 >> 12;
        }
        c++;
    }
}

/* 801DECEC */
void BioCurtains_Step(void)
{
    BioCurtain *c = g_BioCurtains;
    StageNode *n;
    s16 i;

    for (i = 0; i < 2; i++) {
        n = NODE(g_BioCurtainNodes2[i]);
        c->pos.vx = n->world.t[0];
        c->pos.vy = n->world.t[1];
        c->pos.vz = n->world.t[2] + (SIN(g_BioCurtainSway) * 5 >> 9);
        g_BioCurtainSway += 0x200;
        g_BioCurtainSway &= 0xFFF;
        BioCurtain_Draw(i, c->point, 2, 3);
        c++;
    }
}

/* 801DEDF8 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 112 of 255 words, 4 bytes longer; retail loads the packet pointer without a copy. */
void BioCurtain_Draw(s16 n, SVECTOR *point, s16 nx, s16 ny)
{
    BioCurtain *c = &g_BioCurtains[n];
    BioTile *tile = g_BioCurtainTiles;
    TimSprite *sheet = &g_BioSheets[3];
    DVECTOR sxy[81];
    s32 sz[81];
    MATRIX view;
    MATRIX m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, 0, { 0, 0, 0 } };
    POLY_FT4 *p;
    s16 cols, rows;
    s16 i, j, k;
    s32 y, otz;

    Copy32Bytes(&view, &g_CameraView);
    m.t[0] = c->pos.vx;
    m.t[1] = c->pos.vy;
    m.t[2] = c->pos.vz;
    RotMatrixX(0, &m);
    ScaleMatrix(&m, &c->scale);
    CompMatrix(&view, &m, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    cols = (1 << nx) + 1;
    rows = (1 << ny) + 1;
    PointList_Project(point, (s32 *)sxy, sz, cols * rows);
    for (i = 0; i < (1 << ny); i++) {
        for (j = 0; j < (1 << nx); j++) {
            p = NEXT_PRIM(POLY_FT4);
            k = j + i * cols;
            SetPolyFT4(p);
            p->r0 = 150;
            p->g0 = 150;
            p->b0 = 150;
            p->clut = sheet->clut;
            p->tpage = sheet->tpage;
            p->u0 = sheet->u + tile->uv[0].x;
            p->v0 = sheet->v + tile->uv[0].y;
            p->u1 = sheet->u + tile->uv[1].x;
            p->v1 = sheet->v + tile->uv[1].y;
            p->u2 = sheet->u + tile->uv[2].x;
            p->v2 = sheet->v + tile->uv[2].y;
            p->u3 = sheet->u + tile->uv[3].x;
            p->v3 = sheet->v + tile->uv[3].y;
            tile++;
            otz = ((sz[k] + sz[k + cols + 1]) >> 3) - 0x60;
            y = (sxy[k].vy + sxy[k + cols + 1].vy) >> 1;
            if (y > 0 && y < 260) {
                if (otz >= 0 && otz < 0x1000) {
                    *(s32 *)&p->x0 = *(s32 *)&sxy[k];
                    *(s32 *)&p->x1 = *(s32 *)&sxy[k + 1];
                    *(s32 *)&p->x2 = *(s32 *)&sxy[k + cols];
                    *(s32 *)&p->x3 = *(s32 *)&sxy[k + cols + 1];
                    addPrim(&g_OrderingTable[otz], p);
                }
            }
        }
    }
}

/* 801DF1F0 */
void BioBanners_Init(void)
{
    BioBanner *b = g_BioBanners;
    StageMesh *m = NODE(4)->mesh;
    SVECTOR corner[4];
    s16 i, j;

    for (i = 0; i < 2; i++) {
        corner[0].vx = m->v[g_BioBannerPoints[i][0]].vx >> 2;
        corner[0].vy = m->v[g_BioBannerPoints[i][0]].vy >> 2;
        corner[0].vz = m->v[g_BioBannerPoints[i][0]].vz >> 2;
        corner[1].vx = m->v[g_BioBannerPoints[i][1]].vx >> 2;
        corner[1].vy = m->v[g_BioBannerPoints[i][1]].vy >> 2;
        corner[1].vz = m->v[g_BioBannerPoints[i][1]].vz >> 2;
        corner[2].vx = m->v[g_BioBannerPoints[i][2]].vx >> 2;
        corner[2].vy = m->v[g_BioBannerPoints[i][2]].vy >> 2;
        corner[2].vz = m->v[g_BioBannerPoints[i][2]].vz >> 2;
        corner[3].vx = m->v[g_BioBannerPoints[i][3]].vx >> 2;
        corner[3].vy = m->v[g_BioBannerPoints[i][3]].vy >> 2;
        corner[3].vz = m->v[g_BioBannerPoints[i][3]].vz >> 2;
        b->z = corner[0].vz;
        for (j = 1; j < 4; j++)
            b->phase[j] = j * 0x555;
        BioWave_Divide(corner, b->point, 0, 2);
        b++;
    }
}

/* 801DF444 */
void BioBanners_Step(void)
{
    BioBanner *b = g_BioBanners;
    s16 i, j;

    for (i = 0; i < 2; i++) {
        for (j = 1; j < 4; j++) {
            b->point[j * 2].vz = b->z + (SIN(b->phase[j]) * 0x20 >> 12);
            b->point[j * 2 + 1].vz = b->z + (SIN(b->phase[j]) * 0x20 >> 12);
            b->phase[j] += 0x40;
            b->phase[j] &= 0xFFF;
        }
        BioBanner_Draw(b->point);
        b++;
    }
}

/* 801DF534 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 154 of 168 words, same size; retail forms the address of g_PrimNext last. */
void BioBanner_Draw(SVECTOR *point)
{
    DVECTOR sxy[10];
    s32 sz[10];
    POLY_FT4 *p;
    s32 h = 12;
    s32 otz;
    s16 i, y;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(point, (s32 *)sxy, sz, 10);
    for (i = 0; i < 4; i++) {
        y = i * 12;
        if (i == 3)
            h = 11;
        p = (POLY_FT4 *)g_PrimNext;
        g_PrimNext = (u8 *)(p + 1);
        SetPolyFT4(p);
        p->r0 = 230;
        p->g0 = 230;
        p->b0 = 230;
        p->clut = g_BioSheets[2].clut;
        p->tpage = g_BioSheets[2].tpage;
        p->u0 = g_BioSheets[2].u + g_BioRects[1].u;
        p->v0 = g_BioSheets[2].v + g_BioRects[1].v + y;
        p->u1 = g_BioSheets[2].u + g_BioRects[1].u + g_BioRects[1].w - 1;
        p->v1 = g_BioSheets[2].v + g_BioRects[1].v + y;
        p->u2 = g_BioSheets[2].u + g_BioRects[1].u;
        p->v2 = g_BioSheets[2].v + g_BioRects[1].v + y + h;
        p->u3 = g_BioSheets[2].u + g_BioRects[1].u + g_BioRects[1].w - 1;
        p->v3 = g_BioSheets[2].v + g_BioRects[1].v + y + h;
        otz = ((sz[i * 2] + sz[i * 2 + 3]) >> 3) - 0x60;
        if (otz >= 0 && otz < 0x1000) {
            *(s32 *)&p->x0 = *(s32 *)&sxy[i * 2];
            *(s32 *)&p->x1 = *(s32 *)&sxy[i * 2 + 1];
            *(s32 *)&p->x2 = *(s32 *)&sxy[i * 2 + 2];
            *(s32 *)&p->x3 = *(s32 *)&sxy[i * 2 + 3];
            addPrim(&g_OrderingTable[otz - 100], p);
        }
    }
}

/* 801DF7D4 */
void BioSky_Init(void)
{
    s16 i;

    for (i = 0; i < 2; i++)
        g_BioClouds[i] = g_BioClouds0[i];
    for (i = 0; i < 3; i++)
        g_BioBolts[i] = g_BioBolts0[i];
}
