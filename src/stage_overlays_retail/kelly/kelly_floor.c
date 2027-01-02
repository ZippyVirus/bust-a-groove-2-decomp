/*
 * kelly_floor.c -- the lit street of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): 24 rows of 12 quads,
 * 0x1B8 world units each, and eight more rows behind them that grow dark. Retail reconstruction.
 *
 *   801DB248  KellyFloor_LightRow     light the 13 points of a row, three at a time
 *   801DB2CC  KellyFloor_ProjectRow   put the 13 points of a row on the screen
 *   801DB3E4  KellyFloor_Draw         called by the stage's pre-draw routine
 *   801E5E2C  KellyFloor_DrawFar      the street's end; packets made each picture
 *   801E6254  KellyFloor_Init         make the packets; returns the first free byte behind them
 *   801E631C  KellyFloor_InitTile     the 4 x 4 quads of one tile, turned by quarter turns
 *
 * The street is 3 x 6 tiles. Each byte of g_KellyFloorTiles names a tile's picture (bits 0 to 2) and turn (bits 3 and 4).
 */
#include "kelly_stage.h"
#include "gte_asm.h"

typedef struct { s16 x, y; } SXY;               /* a screen point */
typedef struct { u16 rg, b; } FloorColour;      /* a lit colour, copied as halfwords */
typedef struct {                /* the work memory at 1F800000 (scratchpad) */
    u32 colour[13];             /* +000 lit colours of the current row */
    s32 depthq[13];             /* +034 depth-cue values (IR0) */
    SXY sxy[2][13];             /* +068 two rows of screen points, used in turn */
    u32 sz[2][13];              /* +0D0 */
    s16 x[13];                  /* +138 the x of each column */
} FloorPad;
typedef struct {                /* PsyQ, 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2; u8 u2, v2; u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3; u8 u3, v3; u16 pad3;
} POLY_GT4;

extern s32 g_floor_hidden;              /* 8005E53C: below 0 the floor is not drawn */
extern u32 g_KellyFloorNormal[2];       /* 801E6964 */
extern u32 g_KellyFloorRgb;             /* 801E696C */
extern POLY_FT4 *g_KellyFloorQuads;     /* 801E6F70: 2 x 24 x 12 */
extern u8 g_KellyFloorTiles[6][3];      /* 801E6F40 */
extern SVECTOR g_KellyFarNormal;        /* 801E6F38 */
extern CVECTOR g_KellyFarColour;        /* 801DB244 */

void SetPolyGT4(void *p);                                         /* 8004AEAC */
void SetColorMatrix(MATRIX *m);                                   /* 80045FAC */
void NormalColorCol(SVECTOR *normal, CVECTOR *in, CVECTOR *out);  /* 80047ACC */
void KellyFloor_InitTile(POLY_FT4 *quads, TimSprite *sheet, s32 buffer, s32 row, s32 column);   /* 801E631C */

/* 801DB248: VXY0/VZ0 = the floor normal, RGBC = the base colour; for each third point n: IR0 = depthq[n], NCDS,
 * RGB2 stored three times (points 3n .. 3n + 2 share one lit colour) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 6 of 39 words, 24 bytes longer; hand-written assembly in retail (GTE loads through $t registers, an $at wait loop). */
void KellyFloor_LightRow(s32 *depthq, u32 *colours)                     /* 801DB248 */
{
    s32 n;

    gte_lwc2(0, &g_KellyFloorNormal[0]);
    gte_lwc2(1, &g_KellyFloorNormal[1]);
    gte_lwc2(6, &g_KellyFloorRgb);
    for (n = 0; n < 11; n += 3) {
        gte_lwc2(8, depthq);
        gte_cmd(GTE_NCDS);
        depthq++;
        colours += 3;
        GTE_WAIT(5);
        gte_swc2(22, colours - 3);
        gte_swc2(22, colours - 2);
        gte_swc2(22, colours - 1);
    }
    gte_lwc2(8, depthq);
    gte_cmd(GTE_NCDS);
    GTE_WAIT(5);
    gte_swc2(22, colours);
}

/* 801DB2CC: the row at depth z: VZ0..2 = z, VXY = three x read as halfwords, RTPT, then SXY0..2, SZ1..3 and IR0 stored; the
 * next three are loaded while the previous results are stored. The 13th point is done alone (RTPS). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 90 words, 80 bytes longer; hand-written assembly in retail (GTE transfers in delay slots, $at wait loops). */
void KellyFloor_ProjectRow(s32 z, s16 *xs, u32 *sxy, u32 *sz, s32 *depthq)     /* 801DB2CC */
{
    u32 n;
    u16 *p = (u16 *)xs;

    gte_mtc2(z, 1);
    gte_mtc2(z, 3);
    gte_mtc2(z, 5);
    gte_mtc2(p[0], 0);
    gte_mtc2(p[1], 2);
    gte_mtc2(p[2], 4);
    gte_cmd(GTE_RTPT);
    p += 3;
    sxy += 3;
    sz += 3;
    n = 3;
    depthq++;
    {
        u32 a = p[0], b = p[1], c = p[2];
        GTE_WAIT(4);
        gte_mtc2(a, 0);
        gte_mtc2(b, 2);
        gte_mtc2(c, 4);
    }
    gte_swc2(12, sxy - 3);
    gte_swc2(13, sxy - 2);
    gte_swc2(14, sxy - 1);
    gte_swc2(17, sz - 3);
    gte_swc2(18, sz - 2);
    gte_swc2(19, sz - 1);
    gte_swc2(8, depthq - 1);
    do {
        u32 more;
        gte_cmd(GTE_RTPT);
        p += 3;
        sxy += 3;
        sz += 3;
        n += 3;
        more = n < 11;
        depthq++;
        {
            u32 a = p[0], b = p[1], c = p[2];
            GTE_WAIT(3);
            gte_mtc2(a, 0);
            gte_mtc2(b, 2);
            gte_mtc2(c, 4);
        }
        gte_swc2(12, sxy - 3);
        gte_swc2(13, sxy - 2);
        gte_swc2(14, sxy - 1);
        gte_swc2(17, sz - 3);
        gte_swc2(18, sz - 2);
        gte_swc2(19, sz - 1);
        gte_swc2(8, depthq - 1);
        if (!more)
            break;
    } while (1);
    gte_cmd(GTE_RTPS);
    GTE_WAIT(5);
    gte_swc2(14, sxy);
    gte_swc2(19, sz);
    gte_swc2(8, depthq);
}

void KellyFloor_Draw(void)                                              /* 801DB3E4 */
{
    s32 i, z, side, row;
    s16 *x;
    SXY *cur, *last;
    FloorColour *c;
    POLY_FT4 *q;
    FloorPad *pad = (FloorPad *)0x1F800000;

    if (g_floor_hidden < 0) return;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    SetLightMatrix(&g_StageObject->light);
    {
        s32 k = -0xA50, n;

        x = pad->x;
        for (n = 12; n >= 0; n--) {
            *x = k;
            k += 0x1B8;
            x++;
        }
    }
    side = 0;
    cur = pad->sxy[0];
    z = -0xDC0;
    KellyFloor_ProjectRow(-0xDC0, pad->x, (u32 *)pad->sxy[0], pad->sz[0], pad->depthq);
    for (row = 0; row < 24; row++) {
        side ^= 1;
        last = cur;
        cur = pad->sxy[side];
        z += 0x1B8;
        KellyFloor_ProjectRow(z, pad->x, (u32 *)cur, pad->sz[side], pad->depthq);
        c = (FloorColour *)pad->colour;
        KellyFloor_LightRow(pad->depthq, pad->colour);
        q = g_KellyFloorQuads + g_DisplayBuffer * 288 + row * 12;
        for (i = 0; i < 12; i++) {
            if ((pad->sz[0][i] >> 2) - 0x60 < 0x1000) {                 /* always the first row of depths */
                if ((cur[i].x >= 0 || cur[i + 1].x >= 0 || last[i].x >= 0 || last[i + 1].x >= 0)
                    && (cur[i].x < 0x200 || cur[i + 1].x < 0x200 || last[i].x < 0x200 || last[i + 1].x < 0x200)) {
                    u16 blue;

                    *(u32 *)&q[i].x0 = *(u32 *)&cur[i];
                    *(u32 *)&q[i].x1 = *(u32 *)&cur[i + 1];
                    *(u32 *)&q[i].x2 = *(u32 *)&last[i];
                    *(u32 *)&q[i].x3 = *(u32 *)&last[i + 1];
                    *(u16 *)&q[i].r0 = c->rg;
                    blue = c->b;
                    q[i].b0 = blue;
                    addPrim(g_OrderingTable - (q[i].pad1 - 0xFFF), &q[i]);
                }
            }
            c++;
        }
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 185 of 268 words, 8 bytes longer; retail forms the address of g_PrimNext inside the inner loop, the C before it. */
s32 KellyFloor_DrawFar(void)                                            /* 801E5E2C */
{
    SVECTOR point[8][13];
    SVECTOR *row0, *row1, *row2, *row3, *row4, *row5, *row6, *row7;
    DVECTOR xy[8][13];
    s32 sz[8][13];
    CVECTOR colour = g_KellyFarColour;
    CVECTOR shade;
    DVECTOR *near, *far;
    POLY_GT4 *p;
    POLY_FT4 *q;
    s32 i, k;

    SetLightMatrix(&g_StageObject->light);
    SetColorMatrix(&g_StageObject->colour);
    NormalColorCol(&g_KellyFarNormal, &colour, &colour);
    row0 = point[0];
    row1 = point[1];
    row2 = point[2];
    row3 = point[3];
    row4 = point[4];
    row5 = point[5];
    row6 = point[6];
    row7 = point[7];
    for (k = 0; k < 13; k++, row0++, row1++, row2++, row3++, row4++, row5++, row6++, row7++) {
        setVector(&row7[0], k * 0x1B8 - 0xA50, 0, 0x1B80);
        setVector(&row6[0], k * 0x1B8 - 0xA50, 0, 0x1EF0);
        setVector(&row5[0], k * 0x1B8 - 0xA50, 0, 0x2260);
        setVector(&row4[0], k * 0x1B8 - 0xA50, 0, 0x25D0);
        setVector(&row3[0], k * 0x1B8 - 0xA50, 0, 0x2940);
        setVector(&row2[0], k * 0x1B8 - 0xA50, 0, 0x2CB0);
        setVector(&row1[0], k * 0x1B8 - 0xA50, 0, 0x3020);
        setVector(&row0[0], k * 0x1B8 - 0xA50, 0, 0x3390);
    }
    PointList_Project(point[0], (s32 *)xy, sz[0], 8 * 13);
    shade = colour;
    for (k = 7; k > 0; k--) {
        near = xy[k];
        far = xy[k - 1];
        q = g_KellyFloorQuads + 23 * 12;
        for (i = 0; i < 12; i++) {
            p = NEXT_PRIM(POLY_GT4);
            SetPolyGT4(p);
            p->r0 = shade.r;
            p->g0 = shade.g;
            p->b0 = shade.b;
            p->r1 = shade.r;
            p->g1 = shade.g;
            p->b1 = shade.b;
            p->r2 = shade.r - (colour.r >> 3);
            p->g2 = shade.g - (colour.g >> 3);
            p->b2 = shade.b - (colour.b >> 3);
            p->r3 = shade.r - (colour.r >> 3);
            p->g3 = shade.g - (colour.g >> 3);
            p->b3 = shade.b - (colour.b >> 3);
            p->u0 = q[i].u0;
            p->v0 = q[i].v0;
            p->u1 = q[i].u1;
            p->v1 = q[i].v0;
            p->u2 = q[i].u0;
            p->v2 = q[i].v2;
            p->u3 = q[i].u1;
            p->v3 = q[i].v2;
            p->clut = q[i].clut;
            p->tpage = q[i].tpage;
            p->x0 = near[i].vx;
            p->y0 = near[i].vy;
            p->x1 = near[i + 1].vx;
            p->y1 = near[i + 1].vy;
            p->x2 = far[i].vx;
            p->y2 = far[i].vy;
            p->x3 = far[i + 1].vx;
            p->y3 = far[i + 1].vy;
            addPrim(&g_OrderingTable[0xFFF], p);
        }
        shade.r -= colour.r >> 3;
        shade.g -= colour.g >> 3;
        shade.b -= colour.b >> 3;
    }
    return 1;
}

u8 *KellyFloor_Init(u8 *arena)                                          /* 801E6254 */
{
    TimSprite *sheet;
    u32 buffer, row, column;

    g_KellyFloorQuads = (POLY_FT4 *)arena;
    sheet = &g_KellySheets[4];
    for (buffer = 0; buffer < 2; buffer++)
        for (row = 0; row < 6; row++)
            for (column = 0; column < 3; column++)
                KellyFloor_InitTile(g_KellyFloorQuads, sheet, buffer, row, column);
    return arena + 2 * 24 * 12 * sizeof(POLY_FT4);
}

/* The corner coordinates of the tile's picture are exchanged for its turn; then each quad takes a 4 x 4th of it. */
void KellyFloor_InitTile(POLY_FT4 *quads, TimSprite *sheet, s32 buffer, s32 row, s32 column)     /* 801E631C */
{
    DVECTOR uv[4];
    POLY_FT4 *p;
    u32 x, y;
    u32 turn;
    u8 tile = g_KellyFloorTiles[row][column];
    u32 picture;

    uv[0].vx = (tile & 1) * 0x40 + 0x80;
    uv[0].vy = ((tile & 6) >> 1) * 0x40 + 0x40;
    uv[1].vx = (tile & 1) * 0x40 + 0xBF;
    uv[1].vy = ((tile & 6) >> 1) * 0x40 + 0x40;
    uv[2].vx = (tile & 1) * 0x40 + 0x80;
    uv[2].vy = ((tile & 6) >> 1) * 0x40 + 0x7F;
    uv[3].vx = (tile & 1) * 0x40 + 0xBF;
    uv[3].vy = ((tile & 6) >> 1) * 0x40 + 0x7F;
    picture = tile & 7;
    turn = tile >> 3;
    {
        DVECTOR t;

        switch (turn) {
        case 1:
            t = uv[1];
            uv[1] = uv[0];
            uv[0] = uv[2];
            uv[2] = uv[3];
            uv[3] = t;
            break;
        case 2:
            t = uv[3];
            uv[3] = uv[0];
            uv[0] = t;
            t = uv[2];
            uv[2] = uv[1];
            uv[1] = t;
            break;
        case 3:
            t = uv[2];
            uv[2] = uv[0];
            uv[0] = uv[1];
            uv[1] = uv[3];
            uv[3] = t;
            break;
        }
    }
    {
    DVECTOR across, down;

    across.vx = (uv[1].vx - uv[0].vx) >> 2;
    across.vy = (uv[1].vy - uv[0].vy) >> 2;
    down.vx = (uv[2].vx - uv[0].vx) >> 2;
    down.vy = (uv[2].vy - uv[0].vy) >> 2;
    for (y = 0; y < 4; y++) {
        for (x = 0; x < 4; x++) {
            p = g_KellyFloorQuads + buffer * 288 + (row * 4 + (3 - y)) * 12 + (column * 4 + x);
            SetPolyFT4(p);
            p->u0 = uv[0].vx;
            p->v0 = uv[0].vy;
            p->clut = sheet->clut + 0x1C0;
            p->u1 = uv[0].vx + across.vx;
            p->v1 = uv[0].vy + across.vy;
            p->tpage = sheet->tpage;
            p->u2 = uv[0].vx + down.vx;
            p->v2 = uv[0].vy + down.vy;
            p->u3 = uv[0].vx + down.vx + across.vx;
            p->v3 = uv[0].vy + down.vy + across.vy;
            p->pad1 = picture;
            uv[0].vx += across.vx;
            uv[0].vy += across.vy;
        }
        uv[0].vx = uv[0].vx + down.vx - (across.vx << 2);
        uv[0].vy = uv[0].vy + down.vy - (across.vy << 2);
    }
    }
}
