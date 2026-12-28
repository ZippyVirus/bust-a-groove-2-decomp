/* shorty_stage_floor.c -- DEAD CODE in BAG2 Shorty's stage overlay (stage kind 5, entry 242 item 0, base 801DB1B8):
 * a copy of Comet's lit floor grid (readable/comet_floor_grid.c) at 801E27D0..801E2DAB that nothing in Shorty's
 * overlay or the executable calls (no jal, no pointer: Ghidra cross-references, task-owned project 2026-12-09). How
 * it works (as on Comet's stage, with two differences of this copy): ShortyFloor_Init 801E2C44(arena) builds 2 x
 * 400 POLY_FT4 (one set per display buffer) with fixed UVs and returns arena + 32000; ShortyFloor_Draw 801E2930
 * projects a 21 x 21 lattice (x, z = -6400 .. +6400 in 640 steps, y = 0) row by row with RTPT
 * (ShortyFloor_ProjectRow 801E2838, seven triples) and lights each row with seven NCDS (ShortyFloor_LightRow
 * 801E27D0), using the scratchpad (1F800000) as work memory. Differences from Comet's: every quad goes to ot[0xFFF]
 * (the back of the table) instead of a per-quad depth, and the screen test keeps a quad when any corner has x < 512
 * (Comet's: not all corners >= 512), the same thing written another way. The two GTE helpers are hand-written
 * assembly in retail (no C compiler emits "lwc2 IR0" loops); they are written here with one gte_asm.h macro per
 * instruction, so the C issues the same transfers and commands in the same order. */
#include "shorty_stage.h"
#include "gte_asm.h"

typedef struct { s16 x, y; } SXY;                /* a screen point */
typedef struct { u16 rg, b; } ShortyFloorRgb;   /* a lit colour, copied as halfwords */

typedef struct {                /* the work memory at 1F800000 (scratchpad) */
    u32 colour[21];             /* +0x000 lit colours of the current row */
    s32 depthq[21];             /* +0x054 IR0 depth-cue values */
    SXY sxy[2][21];             /* +0x0A8 two rows of screen points, used alternately */
    u32 sz[2][21];              /* +0x150 */
    s16 x[21];                  /* +0x1F8 the lattice x values */
} FloorPad;
#define PAD ((FloorPad *)0x1F800000)

extern s32 g_floor_hidden;              /* 8005E53C: < 0 hides the floor */
extern POLY_FT4 *g_ShortyFloorQuads;    /* 801E67D4 */
extern u32 g_ShortyFloorNormal[2];      /* 801E4358 (data) */
extern u32 g_ShortyFloorRgb;            /* 801E4360 (data) */
typedef struct { u8 pad[0x0E]; u8 u, v; u8 pad10[4]; u16 clut; u16 tpage; u8 pad18[0x18]; } TimRow;
extern TimRow g_TimRow55244;            /* 80055244 */

void ShortyFloor_ProjectRow(s32 z, s16 *xs, u32 *sxy, u32 *sz, s32 *depthq);   /* 801E2838 */
void ShortyFloor_LightRow(s32 *depthq, u32 *colours);                          /* 801E27D0 */

/* 801E27D0: VXY0/VZ0 = the floor normal, RGBC = the base colour; for each third point n: IR0 = depthq[n], NCDS,
 * RGB2 stored three times (points 3n .. 3n + 2 share one lit colour) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 30 words, 16 bytes longer; hand-written assembly in retail (GTE loads through $t registers, an $at wait loop). */
void ShortyFloor_LightRow(s32 *depthq, u32 *colours)
{
    s32 n;

    gte_lwc2(0, &g_ShortyFloorNormal[0]);
    gte_lwc2(1, &g_ShortyFloorNormal[1]);
    gte_lwc2(6, &g_ShortyFloorRgb);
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

/* 801E2838: the row at depth z: VZ0..2 = z, VXY = (xs[i], xs[i+1]) pairs read as (x, y) halfword triples, RTPT,
 * then SXY0..2, SZ1..3 and IR0 stored; software-pipelined: the next triple is loaded while the previous one's
 * results are stored */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 80 words, 72 bytes longer; hand-written assembly in retail (GTE transfers in delay slots, $at wait loops). */
void ShortyFloor_ProjectRow(s32 z, s16 *xs, u32 *sxy, u32 *sz, s32 *depthq)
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

/* 801E2930 (entry: loads g_floor_hidden, then 801E2938) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 26 of 199 words, 8 bytes longer; the scratchpad addresses are formed in another order, which moves the saved registers. */
void ShortyFloor_Draw(void)
{
    s32 i, z, side, row;
    s16 *x;
    SXY *cur, *a, *b;
    ShortyFloorRgb *c;
    POLY_FT4 *q, *p;

    if (g_floor_hidden < 0)
        return;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    SetLightMatrix(&g_StageObject->light);
    {
        s32 k = -0x1900;

        x = PAD->x;
        for (i = 20; i >= 0; i--) {
            *x++ = k;
            k += 0x280;
        }
    }
    side = 0;
    cur = PAD->sxy[0];
    z = -0x1900;
    ShortyFloor_ProjectRow(-0x1900, PAD->x, (u32 *)PAD->sxy[0], PAD->sz[0], PAD->depthq);
    for (row = 0; row < 20; row++) {
        side ^= 1;
        b = cur;
        cur = PAD->sxy[side];
        z += 0x280;
        ShortyFloor_ProjectRow(z, PAD->x, (u32 *)cur, PAD->sz[side], PAD->depthq);
        c = (ShortyFloorRgb *)PAD->colour;
        ShortyFloor_LightRow(PAD->depthq, PAD->colour);
        a = cur;
        q = g_ShortyFloorQuads + g_DisplayBuffer * 400 + row * 20;
        p = q;
        i = 0;
        do {
            if ((PAD->sz[0][i] >> 2) - 0x60 < 0x1000) {     /* always the first depth row (as on Comet's stage) */
                if ((a[0].x >= 0 || a[1].x >= 0 || b[0].x >= 0 || b[1].x >= 0)
                    && (a[0].x < 0x200 || a[1].x < 0x200 || b[0].x < 0x200 || b[1].x < 0x200)) {
                    *(u32 *)&p->x0 = *(u32 *)&a[0];
                    *(u32 *)&p->x1 = *(u32 *)&a[1];
                    *(u32 *)&p->x2 = *(u32 *)&b[0];
                    *(u32 *)&p->x3 = *(u32 *)&b[1];
                    *(u16 *)&p->r0 = c->rg;
                    p->b0 = c->b;
                    addPrim(&g_OrderingTable[0xFFF], p);
                }
            }
            c++;
            b++;
            a++;
            p++;
            i++;
        } while ((s32)p < (s32)(q + 20));
    }
}

/* 801E2C44: two frames x 20 x 20 floor quads from `arena` (UVs (0x40, 0x24) .. (0x7F, 0x63), CLUT + 0x80) */
u8 *ShortyFloor_Init(u8 *arena)
{
    u32 f, r, c;
    POLY_FT4 *q;
    TimSprite *s;

    g_ShortyFloorQuads = (POLY_FT4 *)arena;
    s = &g_StageSheets[0];
    for (f = 0; f < 2; f++) {
        for (r = 0; r < 20; r++) {
            for (c = 0; c < 20; c++) {
                q = g_ShortyFloorQuads + f * 400 + r * 20 + c;
                SetPolyFT4(q);
                q->u0 = 0x40;
                q->v0 = 0x24;
                q->clut = s->clut + 0x80;
                q->u1 = 0x7F;
                q->v1 = 0x24;
                q->tpage = s->tpage;
                q->u2 = 0x40;
                q->v2 = 0x63;
                q->u3 = 0x7F;
                q->v3 = 0x63;
            }
        }
    }
    return arena + 800 * sizeof(POLY_FT4);
}
