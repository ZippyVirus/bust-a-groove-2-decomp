/*
 * kelly_scenery.c -- the fixed parts of BAG2 Kelly's stage that are drawn as single quads: lamp posts, the street's far end,
 * the turning beacon and the poster that changes (BUST2.BIN entry 236 item 0, 801DB1B8). Retail reconstruction.
 *
 *   801DD210  KellyScenery_Draw
 *   801DD450  KellyScenery_DrawFar       only while the camera looks that way
 *   801DDBDC  KellyBeacon_Draw           object 4 and its light
 *   801DDF48  KellyPoster_Step
 *   801DE218  KellyPoster_Blend          801E6C28, the two ways to change
 *   801DE404  KellyPoster_Roll
 */
#include "kelly_stage.h"

typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2, x3, y3; } POLY_F4;     /* PsyQ */

typedef s32 (*PosterStep)(s32 *time, ShortyRect *from, ShortyRect *to, s32 fromClut, s32 toClut);

extern s32 g_KellyPosterTime;               /* 801E6F54 pictures: below 64 it stands, then 64 pictures of change */
extern s32 g_KellyPosterWay;                /* 801E6F58 */
extern s16 g_KellyPosterShown;              /* 801E6F5C */
extern s16 g_KellyPosterNext;               /* 801E6F5E */
extern ShortyRect g_KellyPosterRects[3];    /* 801E6C04 */
extern s32 g_KellyPosterCluts[3];           /* 801E6C1C */
extern PosterStep g_KellyPosterSteps[2];    /* 801E6C28 */
extern u32 g_FrameCounter;                  /* 8006EE78 */
extern MATRIX g_CameraRot;                  /* 8005E500 its third row is the way the camera looks */

void SetPolyF4(void *p);                                          /* 8004AE4C */
s32 KellyPoster_Step(void);                                       /* 801DDF48 */
s32 KellyBeacon_Draw(void);                                       /* 801DDBDC */
s32 KellyScenery_DrawFar(void);                                   /* 801DD450 */

#define POST(i) mesh->v[30 + (i)]

s32 KellyScenery_Draw(void)                                             /* 801DD210 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR v;
    s32 i, angle, side, d;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 4; i++) {
        side = (i & 2) >> 1;
        v.vx = POST(i).vx >> 2;
        v.vy = POST(i).vy >> 2;
        v.vz = POST(i).vz >> 2;
        v.vy += 2000;
        KellyPanel_Draw(128, 128, 128, &v, 0x80, 0x28, g_KellySheets[0].clut + 0x180, 0x26, 0x50, g_KellySheets[0].tpage,
                        side * -1600 + 800, 2000, 2, 0, g_OrderingTable);
        d = side * -1200 + 600;
        VEC_ADD(SVECTOR, v, d, -100, 0)
        Sprite3D_DrawFT4(128, 128, 128, &v, 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage,
                         0x60, 2, g_OrderingTable);
    }
    KellyPoster_Step();
    KellyBeacon_Draw();
    angle = ratan2(g_CameraRot.m[2][2], g_CameraRot.m[2][0]);
    if (angle > 0 && angle < 0x800) KellyScenery_DrawFar();
    return 1;
}

s32 KellyScenery_DrawFar(void)                                          /* 801DD450 */
{
    SVECTOR v[2];
    s32 i, k;
    u8 c;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    KellyFloor_DrawFar();
    for (i = 0; i < 3; i++) {
        setVector(&v[0], -1500, i * 128 + 128, i * 2000 + 11000);
        for (k = 0; k < 4; k++) {
            Sprite3D_DrawFT4(255, 255, 255, &v[0], 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage,
                             0x40, 2, g_OrderingTable);
            { s32 y_ = 0; v[0].vx += 250; v[0].vy += y_; v[0].vz += y_; }
            Sprite3D_DrawFT4(255, 255, 255, &v[0], 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage,
                             0x40, 2, g_OrderingTable);
            { s32 y_ = 0; v[0].vx += 700; v[0].vy += y_; v[0].vz += y_; }
        }
    }
    for (i = 0; i < 4; i++) {
        setVector(&v[0], i * 1300 - 2500, 400, 9800);
        KellyPanel_Draw(128, 128, 128, &v[0], 0x70, 0x40, g_KellySheets[0].clut + 0x1C0, -0x30, 0x20,
                        g_KellySheets[0].tpage, 1200, 400, 0, 0, g_OrderingTable);
    }
    for (i = 0; i < 3; i++) {
        c = 0x60 - i * 0x20;
        setVector(&v[0], g_KellyPath[18].pos.vx - 1700, 4000 - i * 200, i * 2000 + 11000);
        setVector(&v[1], v[0].vx, v[0].vy - (4000 - i * 200), i * 2000 + 13000);
        KellyWall_Draw(c, c, c, &v[0], &v[1], 0xAF, 0x70, g_KellySheets[3].clut, 0x4F, 0x8F, g_KellySheets[3].tpage,
                       0, 0, g_OrderingTable);
        setVector(&v[0], g_KellyPath[0].pos.vx, 4000 - i * 200, i * 2000 + 13000);
        setVector(&v[1], v[0].vx, v[0].vy - (4000 - i * 200), i * 2000 + 11000);
        KellyWall_Draw(c, c, c, &v[0], &v[1], 0xAF, 0x70, g_KellySheets[3].clut, 0x4F, 0x8F, g_KellySheets[3].tpage,
                       0, 0, g_OrderingTable);
    }
    setVector(&v[0], -500, 4000, 15000);
    setVector(&v[1], 500, 2000, 15000);
    KellyWall_Draw(0x30, 0x30, 0x30, &v[0], &v[1], 0xAF, 0x70, g_KellySheets[3].clut, 0x4F, 0x8F, g_KellySheets[3].tpage,
                   0, 0, g_OrderingTable);
    setVector(&v[0], -2500, 3000, 15000);
    setVector(&v[1], -1500, 1000, 15000);
    KellyWall_Draw(0x60, 0x60, 0x60, &v[0], &v[1], 0xAF, 0x70, g_KellySheets[3].clut, 0x4F, 0x8F, g_KellySheets[3].tpage,
                   0, 0, g_OrderingTable);
    setVector(&v[0], 500, 4000, 15000);
    setVector(&v[1], 2500, 1000, 15000);
    KellyWall_Draw(0x20, 0x20, 0x20, &v[0], &v[1], 0xAF, 0x70, g_KellySheets[3].clut, 0x4F, 0x8F, g_KellySheets[3].tpage,
                   0, 0, g_OrderingTable);
    setVector(&v[0], -2700, 2500, 12000);
    Sprite3D_DrawFT4(128, 128, 128, &v[0], 0, 0, g_KellySheets[2].clut + 0xC0, 0x4F, 0x4D, g_KellySheets[2].tpage,
                     0x80, 0, g_OrderingTable);
    setVector(&v[0], -2700, 1500, 14000);
    Sprite3D_DrawFT4(95, 95, 95, &v[0], 0, 0x50, g_KellySheets[2].clut + 0x300, 0x3B, 0x53, g_KellySheets[2].tpage,
                     0x40, 0, g_OrderingTable);
    setVector(&v[0], -2700, 3000, 10000);
    Sprite3D_DrawFT4(195, 195, 195, &v[0], 0xD8, 0x93, g_KellySheets[2].clut + 0x1C0, 0x28, 0x6C, g_KellySheets[2].tpage,
                     0x80, 0, g_OrderingTable);
    setVector(&v[0], 3100, 1200, 12000);
    Sprite3D_DrawFT4(128, 128, 128, &v[0], 0x50, 0x83, g_KellySheets[2].clut + 0x40, 0x30, 0x7C, g_KellySheets[2].tpage,
                     0x60, 0, g_OrderingTable);
    setVector(&v[0], 3100, 2500, 13000);
    Sprite3D_DrawFT4(95, 95, 95, &v[0], 0, 0xA8, g_KellySheets[2].clut + 0x100, 0x40, 0x45, g_KellySheets[2].tpage,
                     0x80, 0, g_OrderingTable);
    setVector(&v[0], 3100, 3000, 14500);
    Sprite3D_DrawFT4(80, 80, 80, &v[0], 0x50, 0, g_KellySheets[2].clut, 100, 0x3D, g_KellySheets[2].tpage,
                     0x80, 0, g_OrderingTable);
    return 1;
}

s32 KellyBeacon_Draw(void)                                              /* 801DDBDC */
{
    SVECTOR pos, c;
    SVECTOR v[4];
    s32 xy[4];
    s32 depth, flag, otz;
    POLY_F4 *p;
    MATRIX *m = NODE(13)->local;
    VECTOR *at;
    SVECTOR *q;

    COPY_ROTATION(m, &g_IdentityMatrix);
    RotMatrixY(g_FrameCounter << 2, NODE(13)->local);
    if (g_StageObject->visible[4]) {
        c.vx = (COS(g_FrameCounter << 4) >> 6) + 0xA0;
        c.vz = c.vy = (COS(g_FrameCounter << 4) >> 9) + 0x30;
        pos.vx = g_StageObject->object[4].t[0];
        pos.vy = g_StageObject->object[4].t[1] + 600;
        pos.vz = g_StageObject->object[4].t[2];
        KellySprite_Draw(c.vx, c.vy, c.vz, &pos, 0xD8, 0x20, g_KellySheets[0].clut, 0x28, 0x30, g_KellySheets[0].tpage,
                         400 - (SIN(g_FrameCounter << 2) >> 6), 400, 2, -300, g_OrderingTable);
    }
    at = (VECTOR *)g_StageObject->object[4].t;
    q = v;
    setVector(q, at->vx, at->vy, at->vz);
    q++;
    setVector(q, at->vx + 50, at->vy, at->vz);
    q++;
    setVector(q, at->vx, 0, at->vz);
    q++;
    setVector(q, at->vx + 50, 0, at->vz);
    q++;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers4(&v[0], &v[1], &v[2], &v[3], &xy[0], &xy[1], &xy[2], &xy[3],
                        &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 <= 0x1000 && flag >= 0) {
        p = NEXT_PRIM(POLY_F4);
        SetPolyF4(p);
        p->x0 = xy[0];
        p->x1 = xy[1];
        p->x2 = xy[2];
        p->x3 = xy[3];
        p->y0 = xy[0] >> 16;
        p->y1 = xy[1] >> 16;
        p->y2 = xy[2] >> 16;
        p->y3 = xy[3] >> 16;
        p->r0 = 0xC0;
        p->g0 = 0xC0;
        p->b0 = 0xC0;
        addPrim(&g_OrderingTable[otz - 156], p);
    }
    return 1;
}

#define CORNER(c, n) ((c).vx = mesh->v[n].vx >> 2, (c).vy = mesh->v[n].vy >> 2, (c).vz = mesh->v[n].vz >> 2)

s32 KellyPoster_Step(void)                                              /* 801DDF48 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR v[2];
    s32 c;

    if ((g_KellyPosterTime >> 6) & 1) {
        g_KellyPosterTime++;
        if ((g_KellyPosterTime >> 7) & 1) {
            g_KellyPosterTime = 0;
            g_KellyPosterShown = g_KellyPosterNext;
        }
        g_KellyPosterSteps[g_KellyPosterWay](&g_KellyPosterTime, &g_KellyPosterRects[g_KellyPosterShown],
                                              &g_KellyPosterRects[g_KellyPosterNext],
                                              g_KellyPosterCluts[g_KellyPosterShown],
                                              g_KellyPosterCluts[g_KellyPosterNext]);
        return 1;
    } else {
        c = ((g_KellyPosterTime >> 1) & 1) * 4 + 0x7C;
        CORNER(v[0], 39);
        CORNER(v[1], 38);
        KellyWall_Draw(c, c, c, &v[0], &v[1], g_KellyPosterRects[g_KellyPosterShown].u,
                       g_KellyPosterRects[g_KellyPosterShown].v,
                       g_KellySheets[5].clut + g_KellyPosterCluts[g_KellyPosterShown] * 0x40,
                       g_KellyPosterRects[g_KellyPosterShown].w, g_KellyPosterRects[g_KellyPosterShown].h,
                       g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
        g_KellyPosterNext = rand() % 3;
        g_KellyPosterTime += g_KellyPosterNext % 2;
        g_KellyPosterNext = rand() % 3;
        g_KellyPosterWay = rand() % 2;
    }
    return 1;
}

s32 KellyPoster_Blend(s32 *time, ShortyRect *from, ShortyRect *to, s32 fromClut, s32 toClut)      /* 801DE218 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR v[2];
    u8 c;
    u8 t;

    CORNER(v[0], 39);
    CORNER(v[1], 38);
    t = *time & 0x3F;
    c = 0x80 - t * 2;
    KellyWall_Draw(c, c, c, &v[0], &v[1], from->u, from->v, g_KellySheets[5].clut + fromClut * 0x40, from->w, from->h,
                   g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
    t = *time & 0x3F;
    c = t * 2;
    KellyWall_Draw(c, c, c, &v[0], &v[1], to->u, to->v, g_KellySheets[5].clut + toClut * 0x40, to->w, to->h,
                   g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
    return 1;
}

/* The old picture's halves close towards its edges and the new one opens between them. */
s32 KellyPoster_Roll(s32 *time, ShortyRect *from, ShortyRect *to, s32 fromClut, s32 toClut)       /* 801DE404 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR v[3];
    s32 h;
    s16 w, d;

    CORNER(v[0], 39);
    CORNER(v[1], 38);
    w = v[1].vx - v[0].vx;
    h = v[1].vy - v[0].vy;
    d = (h >> 1) - (h >> 6) * ((*time & 0x3F) >> 1);
    v[1].vy = v[0].vy + d;
    KellyWall_Draw(64, 64, 64, &v[0], &v[1], from->u, from->v, g_KellySheets[5].clut + fromClut * 0x40, from->w,
                   from->h >> 1, g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
    v[2] = v[1];
    v[2].vx -= w;
    CORNER(v[0], 39);
    CORNER(v[1], 38);
    h = v[1].vy - v[0].vy;
    d = (h >> 1) - (h >> 6) * ((*time & 0x3F) >> 1);
    v[0].vy = v[1].vy - d;
    h = (from->h - 1) >> 1;
    KellyWall_Draw(64, 64, 64, &v[0], &v[1], from->u, from->v + h, g_KellySheets[5].clut + fromClut * 0x40, from->w,
                   h, g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
    v[0].vx += w;
    KellyWall_Draw(128, 128, 128, &v[2], &v[0], to->u, to->v, g_KellySheets[5].clut + toClut * 0x40, to->w, to->h,
                   g_KellySheets[5].tpage, 1, -500, g_OrderingTable);
    return 1;
}
