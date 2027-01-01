/*
 * comet_floor.c -- the lit floor of BAG2 Comet's stage (stage kind 2, BUST2.BIN entry 233 item 0, 801DB1B8): a grid of
 * 20 x 20 pictures. Shorty's stage and the ending TV studio hold dead copies of it. Retail reconstruction.
 *
 *   801E33A8  CometFloor_LightRow     light the 21 points of a row, three at a time
 *   801E3410  CometFloor_ProjectRow   put the 21 points of a row on the screen
 *   801E3508  CometFloor_Draw         called by the stage's pre-draw routine
 *   801E3834  CometFloor_Init         make the packets; returns the first free byte behind them
 *
 * The 21 x 21 points lie 0x280 apart, from -0x1900 to 0x1900 in x and z at height 0. Rows are made one after the other in
 * the scratchpad (1F800000); two rows of screen points are kept in turn. CometFloor_Init picks one of ten pictures per
 * piece (plain, inner line, four edges, four corners) and stores its number in an unused halfword of the packet.
 * CometFloor_Draw sorts a piece that many entries in front of the last one (0xFFF), so edges cover plain pieces.
 */
#include "comet_stage.h"
#include "gte_asm.h"

typedef struct { s16 x, y; } SXY;               /* a screen point */
typedef struct { u16 rg, b; } FloorColour;      /* a lit colour, copied as halfwords */
typedef struct {                /* the work memory at 1F800000 (scratchpad) */
    u32 colour[21];             /* +000 lit colours of the current row */
    s32 depthq[21];             /* +054 depth-cue values (IR0) */
    SXY sxy[2][21];             /* +0A8 two rows of screen points, used in turn */
    u32 sz[2][21];              /* +150 */
    s16 x[21];                  /* +1F8 the x of each column */
} FloorPad;

extern s32 g_floor_hidden;              /* 8005E53C: below 0 the floor is not drawn */
extern u32 g_CometFloorNormal[2];       /* 801E4438 */
extern u32 g_CometFloorRgb;             /* 801E4440 */
extern POLY_FT4 *g_CometFloorQuads;     /* 801E7120: 2 x 20 x 20 */

/* 801E33A8: VXY0/VZ0 = the floor normal, RGBC = the base colour; for each third point n: IR0 = depthq[n], NCDS,
 * RGB2 stored three times (points 3n .. 3n + 2 share one lit colour) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 30 words, 16 bytes longer; hand-written assembly in retail (GTE loads through $t registers, an $at wait loop). */
void CometFloor_LightRow(s32 *depthq, u32 *colours)                     /* 801E33A8 */
{
    s32 n;

    gte_lwc2(0, &g_CometFloorNormal[0]);
    gte_lwc2(1, &g_CometFloorNormal[1]);
    gte_lwc2(6, &g_CometFloorRgb);
    for (n = 0; n < 19; n += 3) {
        gte_lwc2(8, depthq);
        gte_cmd(GTE_NCDS);
        depthq++;
        colours += 3;
        GTE_WAIT(5);
        gte_swc2(22, colours - 3);
        gte_swc2(22, colours - 2);
        gte_swc2(22, colours - 1);
    }
}

/* 801E3410: the row at depth z: VZ0..2 = z, VXY = (xs[i], xs[i+1]) pairs read as (x, y) halfword triples, RTPT,
 * then SXY0..2, SZ1..3 and IR0 stored; software-pipelined: the next triple is loaded while the previous one's
 * results are stored */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 80 words, 72 bytes longer; hand-written assembly in retail (GTE transfers in delay slots, $at wait loops). */
void CometFloor_ProjectRow(s32 z, s16 *xs, u32 *sxy, u32 *sz, s32 *depthq)     /* 801E3410 */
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
        more = n < 19;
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
}

void CometFloor_Draw(void)                                              /* 801E3508 */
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
        s32 k = -0x1900, n;

        x = pad->x;
        for (n = 20; n >= 0; n--) {
            *x = k;
            k += 0x280;
            x++;
        }
    }
    side = 0;
    cur = pad->sxy[0];
    z = -0x1900;
    CometFloor_ProjectRow(-0x1900, pad->x, (u32 *)pad->sxy[0], pad->sz[0], pad->depthq);
    for (row = 0; row < 20; row++) {
        side ^= 1;
        last = cur;
        cur = pad->sxy[side];
        z += 0x280;
        CometFloor_ProjectRow(z, pad->x, (u32 *)cur, pad->sz[side], pad->depthq);
        c = (FloorColour *)pad->colour;
        CometFloor_LightRow(pad->depthq, pad->colour);
        q = g_CometFloorQuads + g_DisplayBuffer * 400 + row * 20;
        for (i = 0; i < 20; i++) {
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

u8 *CometFloor_Init(u8 *arena)                                          /* 801E3834 */
{
    u32 f, r, c;
    POLY_FT4 *q;
    TimSprite *s, *t;

    g_CometFloorQuads = (POLY_FT4 *)arena;
    s = &g_CometSheets[2];
    t = &g_CometSheets[5];
    for (f = 0; f < 2; f++) {
        for (r = 0; r < 20; r++) {
            for (c = 0; c < 20; c++) {
                u32 cell = 0;

                if (r % 3 == 0 && (c < 6 || c >= 14)) cell = 1;
                if (r == 0) cell = 2;
                if (r == 19) cell = 3;
                if (c == 0) cell = 4;
                if (c == 19) cell = 5;
                if (r == 0 && c == 0) cell = 6;
                if (r == 0 && c == 19) cell = 7;
                if (r == 19 && c == 0) cell = 8;
                if (r == 19 && c == 19) cell = 9;
                q = g_CometFloorQuads + f * 400 + r * 20 + c;
                SetPolyFT4(q);
                switch (cell) {
                case 0:
                    q->u0 = 0x8D;
                    q->v0 = 0xC8;
                    q->clut = s->clut + 0x100;
                    q->tpage = s->tpage;
                    q->u1 = 0xC4;
                    q->v1 = 0xC8;
                    q->u2 = 0x8D;
                    q->v2 = 0xFF;
                    q->u3 = 0xC4;
                    q->v3 = 0xFF;
                    break;
                case 1:                         /* an inner line */
                    q->u0 = 0x00;
                    q->v0 = 0x38;
                    q->clut = t->clut + 0x40;
                    q->tpage = t->tpage;
                    q->u1 = 0x37;
                    q->v1 = 0x38;
                    q->u2 = 0x00;
                    q->v2 = 0x6F;
                    q->u3 = 0x37;
                    q->v3 = 0x6F;
                    break;
                case 2:                         /* first row */
                    q->u0 = 0x38;
                    q->v0 = 0x6F;
                    q->u1 = 0x6F;
                    q->v1 = 0x6F;
                    q->u2 = 0x38;
                    q->v2 = 0x38;
                    q->u3 = 0x6F;
                    q->v3 = 0x38;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 3:                         /* last row */
                    q->u0 = 0x38;
                    q->v0 = 0x38;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    q->u1 = 0x6F;
                    q->v1 = 0x38;
                    q->u2 = 0x38;
                    q->v2 = 0x6F;
                    q->u3 = 0x6F;
                    q->v3 = 0x6F;
                    break;
                case 4:                         /* first column */
                    q->u1 = 0x6F;
                    q->v1 = 0x6F;
                    q->u0 = 0x6F;
                    q->v0 = 0x38;
                    q->u3 = 0x38;
                    q->v3 = 0x6F;
                    q->u2 = 0x38;
                    q->v2 = 0x38;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 5:                         /* last column */
                    q->u0 = 0x6F;
                    q->v0 = 0x6F;
                    q->u1 = 0x6F;
                    q->v1 = 0x38;
                    q->u2 = 0x38;
                    q->v2 = 0x6F;
                    q->u3 = 0x38;
                    q->v3 = 0x38;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 6:                         /* the four corners */
                    q->u3 = 0xFF;
                    q->v3 = 0xB7;
                    q->u2 = 0xFF;
                    q->v2 = 0x80;
                    q->u1 = 0xC8;
                    q->v1 = 0xB7;
                    q->u0 = 0xC8;
                    q->v0 = 0x80;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 7:
                    q->u2 = 0xFF;
                    q->v2 = 0xB7;
                    q->u3 = 0xFF;
                    q->v3 = 0x80;
                    q->u0 = 0xC8;
                    q->v0 = 0xB7;
                    q->u1 = 0xC8;
                    q->v1 = 0x80;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 8:
                    q->u1 = 0xFF;
                    q->v1 = 0xB7;
                    q->u0 = 0xFF;
                    q->v0 = 0x80;
                    q->u3 = 0xC8;
                    q->v3 = 0xB7;
                    q->u2 = 0xC8;
                    q->v2 = 0x80;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                case 9:
                    q->u0 = 0xFF;
                    q->v0 = 0xB7;
                    q->u1 = 0xFF;
                    q->v1 = 0x80;
                    q->u2 = 0xC8;
                    q->v2 = 0xB7;
                    q->u3 = 0xC8;
                    q->v3 = 0x80;
                    q->clut = t->clut + 0x180;
                    q->tpage = t->tpage;
                    break;
                }
                q->pad1 = cell;
            }
        }
    }
    return arena + 800 * sizeof(POLY_FT4);
}
