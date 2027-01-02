/*
 * bio_floor.c -- the lit floor of BAG2 Bi-O's stage: 14 rows of 10 pictures (the same routine as Comet's floor), and the
 * overlay's four entry points. Retail reconstruction.
 *
 * The 15 x 11 points lie 0x2E0 apart at height 0, x from -0xE60 to 0xE60, z from -0x1420. Rows are made one after the
 * other in the scratchpad (1F800000); two rows of screen points are kept in turn.
 */
#include "bio_stage.h"
#include "gte_asm.h"

typedef struct { u16 rg, b; } FloorColour;      /* a lit colour, copied as halfwords */
typedef struct {                /* the work memory at 1F800000 (scratchpad) */
    u32 colour[11];             /* +000 lit colours of the current row */
    s32 depthCue[11];           /* +02C */
    DVECTOR sxy[2][11];         /* +058 two rows of screen points, used in turn */
    u32 sz[2][11];              /* +0B0 */
    s16 x[11];                  /* +108 the x of each column */
} FloorPad;

extern s32 g_floor_hidden;              /* 8005E53C: below 0 the floor is not drawn */
extern u32 g_BioFloorNormal[2];         /* 801E2DEC */
extern u32 g_BioFloorColour;            /* 801E2DF4 */
extern s16 g_BioFloorMap[14][10];       /* 801E2DF8 picture of each piece, 0..7 */
extern POLY_FT4 *g_BioFloorQuads;       /* 801E4A48: 2 x 14 x 10 */
extern u8 g_BioLightColours[];          /* 801E2534 */
extern u8 g_BioLightMatrices[];         /* 801E2540 */
extern u8 g_BioLightParams[];           /* 801E25A0 */

void BioStage_Setup(StageRecordHead *stage);                      /* 801DB238 */
void BioStage_Step(StageRecordHead *stage);                       /* 801DB424 */
void BioStage_Nothing(void);                                      /* 801DB7BC */

void BioFloor_LightRow(s32 *depthCue, u32 *colour);               /* 801E1D3C */
void BioFloor_ProjectRow(s32 z, s16 *x, u32 *sxy, u32 *sz, s32 *depthCue);        /* 801E1DDC */
u8 *BioFloor_Init(u8 *arena);                                     /* 801E2234 */

/* 801E1D3C: light the 11 points of a row, three at a time */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 51 words, 44 bytes longer; hand-written assembly in retail (GTE loads through $t registers, an $at wait loop). */
void BioFloor_LightRow(s32 *depthCue, u32 *colour)
{
    u32 n;

    gte_lwc2(0, &g_BioFloorNormal[0]);
    gte_lwc2(1, &g_BioFloorNormal[1]);
    gte_lwc2(6, &g_BioFloorColour);
    for (n = 0; n < 9; n += 3) {
        gte_lwc2(8, depthCue);
        gte_cmd(GTE_NCDS);
        depthCue++;
        colour += 3;
        GTE_WAIT(5);
        gte_swc2(22, colour - 3);
        gte_swc2(22, colour - 2);
        gte_swc2(22, colour - 1);
    }
    gte_lwc2(8, depthCue);
    gte_cmd(GTE_NCDS);
    GTE_WAIT(5);
    gte_swc2(22, colour);
    gte_lwc2(8, depthCue + 1);
    gte_cmd(GTE_NCDS);
    GTE_WAIT(5);
    gte_swc2(22, colour + 1);
}

/* 801E1DDC: put the 11 points of a row on the screen; the next three are loaded while the last three are stored */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 95 words, 88 bytes longer; hand-written assembly in retail (GTE transfers in delay slots, $at wait loops). */
void BioFloor_ProjectRow(s32 z, s16 *x, u32 *sxy, u32 *sz, s32 *depthCue)
{
    u32 n, more;
    u32 a, b, c;
    u16 *p = (u16 *)x;

    gte_mtc2(z, 1);
    gte_mtc2(z, 3);
    gte_mtc2(z, 5);
    n = 0;
    a = p[0];
    b = p[1];
    c = p[2];
    gte_mtc2(a, 0);
    gte_mtc2(b, 2);
    gte_mtc2(c, 4);
    gte_cmd(GTE_RTPT);
    p += 3;
    sxy += 3;
    sz += 3;
    n += 3;
    depthCue++;
    a = p[0];
    b = p[1];
    c = p[2];
    GTE_WAIT(4);
    gte_mtc2(a, 0);
    gte_mtc2(b, 2);
    gte_mtc2(c, 4);
    gte_swc2(12, sxy - 3);
    gte_swc2(13, sxy - 2);
    gte_swc2(14, sxy - 1);
    gte_swc2(17, sz - 3);
    gte_swc2(18, sz - 2);
    gte_swc2(19, sz - 1);
    gte_swc2(8, depthCue - 1);
    do {
        gte_cmd(GTE_RTPT);
        p += 3;
        sxy += 3;
        sz += 3;
        n += 3;
        more = n < 9;
        depthCue++;
        a = p[0];
        b = p[1];
        c = p[2];
        GTE_WAIT(3);
        gte_mtc2(a, 0);
        gte_mtc2(b, 2);
        gte_mtc2(c, 4);
        gte_swc2(12, sxy - 3);
        gte_swc2(13, sxy - 2);
        gte_swc2(14, sxy - 1);
        gte_swc2(17, sz - 3);
        gte_swc2(18, sz - 2);
        gte_swc2(19, sz - 1);
        gte_swc2(8, depthCue - 1);
    } while (more);
    gte_mtc2(b, 4);                     /* two points are left: the second one twice */
    gte_cmd(GTE_RTPT);
    GTE_WAIT(5);
    gte_swc2(12, sxy);
    gte_swc2(13, sxy + 1);
    gte_swc2(17, sz);
    gte_swc2(18, sz + 1);
    gte_swc2(8, depthCue);
}

/* 801E1F00 */
void BioFloor_Draw(void)
{
    s32 i, z, side, row;
    s16 *x;
    DVECTOR *cur, *last;
    FloorColour *c;
    POLY_FT4 *q;
    FloorPad *pad = (FloorPad *)0x1F800000;

    if (g_floor_hidden < 0) return;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    SetLightMatrix(&g_StageObject->light);
    {
        s32 k = -0xE60, n;

        x = pad->x;
        for (n = 10; n >= 0; n--) {
            *x = k;
            k += 0x2E0;
            x++;
        }
    }
    side = 0;
    cur = pad->sxy[0];
    z = -0x1420;
    BioFloor_ProjectRow(-0x1420, pad->x, (u32 *)pad->sxy[0], pad->sz[0], pad->depthCue);
    for (row = 0; row < 14; row++) {
        side ^= 1;
        last = cur;
        cur = pad->sxy[side];
        z += 0x2E0;
        BioFloor_ProjectRow(z, pad->x, (u32 *)cur, pad->sz[side], pad->depthCue);
        c = (FloorColour *)pad->colour;
        BioFloor_LightRow(pad->depthCue, pad->colour);
        q = g_BioFloorQuads + g_DisplayBuffer * 140 + row * 10;
        for (i = 0; i < 10; i++) {
            if ((pad->sz[0][i] >> 2) - 0x60 < 0x1000) {                 /* always the first row of depths */
                if ((cur[i].vx >= 0 || cur[i + 1].vx >= 0 || last[i].vx >= 0 || last[i + 1].vx >= 0)
                    && (cur[i].vx < 0x200 || cur[i + 1].vx < 0x200 || last[i].vx < 0x200 || last[i + 1].vx < 0x200)) {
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

/* 801E2234: make the floor's packets at `arena`; returns the first free byte behind them */
u8 *BioFloor_Init(u8 *arena)
{
    TimSprite *sheet = &g_BioSheets[0];
    DVECTOR corner[8] = { { 24, 96 }, { 24, 136 }, { 24, 176 }, { 24, 215 }, { 48, 96 }, { 48, 136 }, { 48, 176 }, { 48, 215 } };
    u32 f, r, c;
    u8 u, v;
    POLY_FT4 *q;

    g_BioFloorQuads = (POLY_FT4 *)arena;
    for (f = 0; f < 2; f++) {
        for (r = 0; r < 14; r++) {
            for (c = 0; c < 10; c++) {
                q = g_BioFloorQuads + f * 140 + r * 10 + c;
                SetPolyFT4(q);
                u = corner[g_BioFloorMap[r][c]].vx & 0xFF;
                q->u0 = u;
                v = corner[g_BioFloorMap[r][c]].vy & 0xFF;
                q->v0 = v;
                q->clut = sheet->clut + 0x2C0;
                q->u1 = u + 47;
                q->v1 = v;
                q->tpage = sheet->tpage;
                q->u2 = u;
                q->v2 = v + 39;
                q->u3 = u + 47;
                q->v3 = v + 39;
                q->pad1 = 1;
            }
        }
    }
    return arena + 280 * sizeof(POLY_FT4);
}

/* 801E2468 */
void BioStage_UpdateCallback(StageRecordHead *stage)
{
}

/* 801E2470 */
void BioStage_PreDrawCallback(StageRecordHead *stage)
{
    Light_Update();
    BioStage_Step(stage);
}

/* 801E249C */
void BioStage_PostDrawCallback(StageRecordHead *stage)
{
    BioStage_Nothing();
}

/* 801E24BC */
u8 *BioStage_InitCallback(u8 *arena)
{
    Light_SetStageLights(g_BioLightColours, g_BioLightMatrices, g_BioLightParams);
    BioStage_Setup(g_StageObject);
    return BioFloor_Init(arena);
}
