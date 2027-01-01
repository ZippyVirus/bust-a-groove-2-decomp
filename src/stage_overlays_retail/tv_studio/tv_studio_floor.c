/*
 * tv_studio_floor.c -- DEAD CODE in the ending TV studio's overlay (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8): a
 * third copy of the lit floor grid of Comet's and Shorty's stages (stage_overlays_retail/shorty/shorty_stage_floor.c).
 * No call and no pointer leads to StudioFloor_Draw or StudioFloor_Init. Retail reconstruction.
 *
 *   801E026C  StudioFloor_LightRow     light the 33 points of a row, three at a time
 *   801E02D4  StudioFloor_ProjectRow   put the 33 points of a row on the screen
 *   801E03CC  StudioFloor_Draw
 *   801E06E0  StudioFloor_Init         make the packets; returns the first free byte behind them
 *
 * The grid has 33 x 33 points, 0x1B8 apart, from -0x1B80 to 0x1B80 in x and z at height 0, and so 32 x 32 pieces. Rows are
 * made one after the other from z = -0x1B80 in the scratchpad (1F800000); two rows of screen points are kept in turn.
 * Different from Shorty's copy: the size, and the picture. Each 2 x 2 block of pieces shows a picture of 2 x 2 cells of 0x30
 * points. StudioFloor_Init stores the cell's number 0..3 in an unused halfword of the packet, and StudioFloor_Draw sorts
 * the piece that many entries in front of the last one (0xFFF).
 */
#include "tv_studio_stage.h"
#include "gte_asm.h"

typedef struct { u16 rg, b; } FloorColour;      /* a lit colour, copied as halfwords */
typedef struct {                /* the work memory at 1F800000 (scratchpad) */
    u32 colour[33];             /* +000 lit colours of the current row */
    s32 depthCue[33];           /* +084 */
    DVECTOR sxy[2][33];         /* +108 two rows of screen points, used in turn */
    u32 sz[2][33];              /* +210 */
    s16 x[33];                  /* +318 the x of each column */
} FloorPad;

extern s32 g_floor_hidden;              /* 8005E53C: below 0 the floor is not drawn */
extern s32 g_DisplayBuffer;             /* 8006EE90: 0 or 1 */
extern u32 g_StudioFloorNormal[2];      /* 801E83EC */
extern u32 g_StudioFloorColour;         /* 801E83F4 */
extern POLY_FT4 *g_StudioFloorQuads;    /* 801E9510: 2 x 32 x 32 */

extern void SetLightMatrix(MATRIX *m);  /* 80045F7C */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 30 words, 16 bytes longer; hand-written assembly in retail (GTE loads through $t
 * registers, a wait loop on $at). */
void StudioFloor_LightRow(s32 *depthCue, u32 *colour)                   /* 801E026C */
{
    s32 n;

    gte_lwc2(0, &g_StudioFloorNormal[0]);
    gte_lwc2(1, &g_StudioFloorNormal[1]);
    gte_lwc2(6, &g_StudioFloorColour);
    for (n = 0; n < 31; n += 3) {
        gte_lwc2(8, depthCue);
        gte_cmd(GTE_NCDS);
        depthCue++;
        colour += 3;
        GTE_WAIT(5);
        gte_swc2(22, colour - 3);
        gte_swc2(22, colour - 2);
        gte_swc2(22, colour - 1);
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 80 words, 72 bytes longer; hand-written assembly in retail (the next three points are
 * loaded while the last three are stored). */
void StudioFloor_ProjectRow(s32 z, s16 *x, u32 *sxy, u32 *sz, s32 *depthCue)    /* 801E02D4 */
{
    u32 n;
    u16 *p = (u16 *)x;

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
    depthCue++;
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
    gte_swc2(8, depthCue - 1);
    for (;;) {
        u32 more;

        gte_cmd(GTE_RTPT);
        p += 3;
        sxy += 3;
        sz += 3;
        n += 3;
        more = n < 31;
        depthCue++;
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
        gte_swc2(8, depthCue - 1);
        if (!more) break;
    }
}

void StudioFloor_Draw(void)                                             /* 801E03CC */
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
        s32 k = -0x1B80, n;

        x = pad->x;
        for (n = 32; n >= 0; n--) {
            *x = k;
            k += 0x1B8;
            x++;
        }
    }
    side = 0;
    cur = pad->sxy[0];
    z = -0x1B80;
    StudioFloor_ProjectRow(-0x1B80, pad->x, (u32 *)pad->sxy[0], pad->sz[0], pad->depthCue);
    for (row = 0; row < 32; row++) {
        side ^= 1;
        last = cur;
        cur = pad->sxy[side];
        z += 0x1B8;
        StudioFloor_ProjectRow(z, pad->x, (u32 *)cur, pad->sz[side], pad->depthCue);
        c = (FloorColour *)pad->colour;
        StudioFloor_LightRow(pad->depthCue, pad->colour);
        q = g_StudioFloorQuads + g_DisplayBuffer * 1024 + row * 32;
        for (i = 0; i < 32; i++) {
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

u8 *StudioFloor_Init(u8 *arena)                                         /* 801E06E0 */
{
    u32 f, r, c;
    POLY_FT4 *q;
    SpriteRecord *s;

    g_StudioFloorQuads = (POLY_FT4 *)arena;
    s = &g_StageSprites[0];
    for (f = 0; f < 2; f++) {
        for (r = 0; r < 32; r++) {
            for (c = 0; c < 32; c++) {
                u32 cell = (r & 1) * 2 + (c & 1);

                q = g_StudioFloorQuads + f * 1024 + r * 32 + c;
                SetPolyFT4(q);
                q->u0 = (cell & 1) * 0x30 + 0xD0;
                q->v0 = (cell >> 1) * 0x30 + 0x30;
                q->clut = s->clut + 0xC0;
                q->u1 = (cell & 1) * 0x30 + 0xFF;
                q->v1 = (cell >> 1) * 0x30 + 0x30;
                q->tpage = s->tpage;
                q->u2 = (cell & 1) * 0x30 + 0xD0;
                q->v2 = (cell >> 1) * 0x30 + 0x5F;
                q->u3 = (cell & 1) * 0x30 + 0xFF;
                q->v3 = (cell >> 1) * 0x30 + 0x5F;
                q->pad1 = cell;
            }
        }
    }
    return arena + 2048 * sizeof(POLY_FT4);
}
