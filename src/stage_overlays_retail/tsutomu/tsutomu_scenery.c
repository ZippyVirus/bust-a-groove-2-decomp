/*
 * tsutomu_scenery.c -- the parts of BAG2 Tsutomu's stage that hang between moving objects, so their corners are taken
 * from the nodes every frame: ropes, the string of lamps, the water and the walls. Retail reconstruction.
 *
 *   801E0090  TsutomuStage_DrawRope      a dark red quad between four nodes
 *   801E0340  TsutomuLamps_Draw          twelve nodes joined by a line, with a lamp on all but the ends
 *   801E06A8  TsutomuMesh_Init           lays out the water's points and packets in the stage's memory
 *   801E0A3C  TsutomuMesh_Draw
 *   801E0C64  TsutomuStage_DrawWall      a wall of n columns and two rows
 */
#include "tsutomu_stage.h"

typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2, x3, y3; } POLY_F4;     /* PsyQ */

extern s32 g_GeomScreenH;                   /* 8006EE84 distance from the eye to the picture */
extern u32 g_FrameCounter;                  /* 8006EE78 */
extern s16 g_TsutomuLampNodes[12];          /* 801E20EC */
extern SVECTOR g_TsutomuMeshNormal;         /* 801E2104 */
extern CVECTOR g_TsutomuMeshColour;         /* 801DB1FC */

s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004619C */
                  s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void SetColorMatrix(MATRIX *m);                                   /* 80045FAC */
void NormalColorCol(SVECTOR *normal, CVECTOR *in, CVECTOR *out);  /* 80047ACC */

#define NODE_PLACE(v, n) ((v).vx = NODE(n)->world.t[0], (v).vy = NODE(n)->world.t[1], (v).vz = NODE(n)->world.t[2])

s32 TsutomuStage_DrawRope(s16 a, s16 b, s16 c, s16 d)                   /* 801E0090 */
{
    SVECTOR v[4];
    DVECTOR xy[4];
    s32 depth, flag, z;
    POLY_F4 *p;

    NODE_PLACE(v[0], a);
    NODE_PLACE(v[1], b);
    NODE_PLACE(v[2], c);
    NODE_PLACE(v[3], d);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    z = RotTransPers4(&v[0], &v[1], &v[2], &v[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3],
                      &depth, &flag);
    if ((u32)(z + 404) < 0x1000) {
        p = NEXT_PRIM(POLY_F4);
        ((u8 *)p)[3] = 5;                                               /* PsyQ setPolyF4 */
        p->code = 0x28;
        p->r0 = 1;
        p->g0 = 0;
        p->b0 = 0;
        p->x0 = xy[0].vx;
        p->y0 = xy[0].vy;
        p->x1 = xy[1].vx;
        p->y1 = xy[1].vy;
        p->x2 = xy[2].vx;
        p->y2 = xy[2].vy;
        p->x3 = xy[3].vx;
        p->y3 = xy[3].vy;
        addPrim(&g_OrderingTable[z + 596], p);
    }
    return 1;
}

s32 TsutomuLamps_Draw(void)                                             /* 801E0340 */
{
    SVECTOR v[12];
    DVECTOR xy[12];
    s32 sz[12];
    s32 i, z, scale, w, h;
    u8 light;

    for (i = 0; i < 12; i++)
        VEC_SET(SVECTOR, &v[i], NODE(g_TsutomuLampNodes[i])->world.t[0], NODE(g_TsutomuLampNodes[i])->world.t[1],
                NODE(g_TsutomuLampNodes[i])->world.t[2])
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(v, (s32 *)xy, sz, 12);
    for (i = 1; i < 11; i++) {
        z = (sz[i] >> 2) + 400;
        if ((u32)(z - 96) < 0x1000) {
            scale = z * 0x18000 / g_GeomScreenH;
            w = 0xE66600 / scale;
            h = 0xBD0000 / scale;
            w >>= 1;
            TsutomuLine_Draw(50, 50, 50, 50, 50, 50, xy[i].vx, xy[i].vy, xy[i - 1].vx, xy[i - 1].vy, 0,
                             g_OrderingTable + z + 1);
            light = (SIN(((g_FrameCounter << 5) & 0xFFF) << (i & 3)) >> 8) - 128;
            TsutomuSprite_Draw(light, light, light, xy[i].vx - w, xy[i].vy, w * 2, h, 0x80, 0xC0,
                               g_TsutomuSheets[5].clut + 0x1C0, 0x30, 0x3F, g_TsutomuSheets[5].tpage, 0,
                               g_OrderingTable + z);
        }
    }
    z = (sz[i] >> 2) + 400;
    if ((u32)(z - 96) < 0x1000)
        TsutomuLine_Draw(50, 50, 50, 50, 50, 50, xy[i].vx, xy[i].vy, xy[i - 1].vx, xy[i - 1].vy, 0,
                         g_OrderingTable + z + 1);
    return 1;
}

#define NODE_FILE_PLACE(v, n) ((v).vx = NODE(n)->pos[0], (v).vy = 0, (v).vz = NODE(n)->pos[2])

/* NONMATCHING (CC1PSX 2.95.2 -O2): 228 of 229 words, same size; one copy of the argument comes from another register with the same value. Same behaviour: tools/stage_near_miss_diff.py. */
u8 *TsutomuMesh_Init(u8 *arena)                                         /* 801E06A8 */
{
    SVECTOR corner[4];
    SVECTOR side[2];
    SVECTOR step;
    SVECTOR row[8];
    SVECTOR *from, *out;
    TsutomuMesh *mesh;
    POLY_FT4 *p;
    s32 x, y, buffer;

    out = (SVECTOR *)arena;
    mesh = (TsutomuMesh *)arena;
    g_TsutomuMesh = (TsutomuMesh *)arena;
    mesh++;
    p = (POLY_FT4 *)(out + 48);
    from = corner;
    NODE_FILE_PLACE(corner[0], 27);
    NODE_FILE_PLACE(corner[1], 25);
    NODE_FILE_PLACE(corner[2], 26);
    NODE_FILE_PLACE(corner[3], 24);
    setVector(&side[0], corner[1].vx - corner[0].vx, corner[1].vy - corner[0].vy, corner[1].vz - corner[0].vz);
    setVector(&side[1], corner[2].vx - corner[0].vx, corner[2].vy - corner[0].vy, corner[2].vz - corner[0].vz);
    for (y = 0; y < 8; y++) {
        row[y].vx = from->vx + side[0].vx * y / 7;
        row[y].vy = from->vy;
        row[y].vz = from->vz + side[0].vz * y / 7;
    }
    for (y = 0; y < 6; y++) {
        setVector(&step, side[1].vx * y / 5, side[1].vy * y / 5, side[1].vz * y / 5);
        for (x = 0, from = row; x < 8; x++, from++, out++) {
            out->vx = (from->vx + step.vx) >> 2;
            out->vy = (from->vy + step.vy) >> 2;
            out->vz = (from->vz + step.vz) >> 2;
        }
    }
    out = corner;           /* not used again, but it makes the compiler reload `side` in the loop above, as retail does */
    for (buffer = 0; buffer < 2; buffer++) {
        for (y = 0; y < 5; y++) {
            for (x = 0; x < 7; x++, p++) {
                SetPolyFT4(p);
                setUVWH(p, 0x40, 0xC0, 0x3F, 0x3F);
                p->clut = g_TsutomuSheets[5].clut + (((y + x) & 1) * 3 + 9) * 0x40;
                p->tpage = g_TsutomuSheets[5].tpage;
            }
        }
    }
    return (u8 *)mesh;
}

s32 TsutomuMesh_Draw(void)                                              /* 801E0A3C */
{
    DVECTOR xy[6][8];
    s32 sz[6][8];
    CVECTOR colour = g_TsutomuMeshColour;
    DVECTOR *far, *near;
    POLY_FT4 *p;
    s32 *z;
    s32 otz, x, y;

    SetLightMatrix(&g_StageObject->light);
    SetColorMatrix(&g_StageObject->colour);
    NormalColorCol(&g_TsutomuMeshNormal, &colour, &colour);
    PointList_Project(g_TsutomuMesh->point[0], (s32 *)xy, sz[0], 48);
    otz = sz[2][3] >> 2;
    otz += 304;
    if ((u32)(otz - 96) < 0x1000) {
        for (y = 0; y < 5; y++) {
            far = xy[y];
            near = xy[y + 1];
            z = sz[y];
            p = g_TsutomuMesh->quad[g_DisplayBuffer][y];
            for (x = 0; x < 7; x++, far++, near++, p++, z++) {
                if ((u32)((*z >> 2) - 96) < 0x1000) {
                    p->r0 = colour.r;
                    p->g0 = colour.g;
                    p->b0 = colour.b;
                    p->x0 = far[0].vx;
                    p->y0 = far[0].vy;
                    p->x1 = far[1].vx;
                    p->y1 = far[1].vy;
                    p->x2 = near[0].vx;
                    p->y2 = near[0].vy;
                    p->x3 = near[1].vx;
                    p->y3 = near[1].vy;
                    addPrim(&g_OrderingTable[otz], p);
                }
            }
        }
    }
    return 1;
}

/* The wall stands on the line from node c to node d. Its lower edge is as high as node a, its middle as node b, and its
 * upper edge at 0. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 293 of 297 words, same size; two stack slots change places. Same behaviour: tools/stage_near_miss_diff.py. */
s32 TsutomuStage_DrawWall(s16 a, s16 b, s16 c, s16 d, s16 n)            /* 801E0C64 */
{
    SVECTOR v[n + 1][3];
    DVECTOR xy[n + 1][3];
    s32 sz[n + 1][3];
    SVECTOR *lower = &v[0][0], *centre = &v[0][1], *upper = &v[0][2];
    SVECTOR end[3];
    DVECTOR *left, *right;
    POLY_FT4 *p;
    s32 z, i, k;
    s16 low, middle;

    NODE_FILE_PLACE(end[0], c);
    NODE_FILE_PLACE(end[1], d);
    middle = NODE(b)->pos[1] >> 2;
    low = NODE(a)->pos[1] >> 2;
    /* retail reads past the list's end here and never uses the result */
    setVector(&end[2], end[3].vx - end[2].vx, end[3].vy - end[2].vy, end[3].vz - end[2].vz);
    for (i = 0; i < n + 1; i++, lower += 3, centre += 3, upper += 3) {
        VEC_SET(SVECTOR, upper, (end[0].vx + (end[1].vx - end[0].vx) * i / n) >> 2, end[0].vy,
                (end[0].vz + (end[1].vz - end[0].vz) * i / n) >> 2)
        VEC_SET(SVECTOR, centre, upper->vx, middle, upper->vz)
        VEC_SET(SVECTOR, lower, upper->vx, low, upper->vz)
    }
    PointList_Project(v[0], (s32 *)xy, sz[0], (n + 1) * 3);
    z = (sz[n >> 1][1] >> 2) - 96;
    if ((u32)z < 0x1000) {
        for (i = 0; i < n; i++) {
            left = xy[i];
            right = xy[i + 1];
            for (k = 0; k < 2; k++, left++, right++) {
                p = NEXT_PRIM(POLY_FT4);
                SetPolyFT4(p);
                p->r0 = 128;
                p->g0 = 128;
                p->b0 = 128;
                setUVWH(p, 0x98, 0x80 + k * 32, 0x67, 32);
                p->clut = g_TsutomuSheets[5].clut + 0xC0;
                p->tpage = g_TsutomuSheets[5].tpage;
                p->x0 = left[0].vx;
                p->y0 = left[0].vy;
                p->x1 = right[0].vx;
                p->y1 = right[0].vy;
                p->x2 = left[1].vx;
                p->y2 = left[1].vy;
                p->x3 = right[1].vx;
                p->y3 = right[1].vy;
                addPrim(&g_OrderingTable[z], p);
            }
        }
    }
    return 1;
}
