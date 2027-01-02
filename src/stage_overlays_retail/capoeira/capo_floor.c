/* capo_floor.c -- Capoeira's round floor: eight triangles in the middle and 16 rings of eight pieces.
 *
 * All pieces show the same eighth of a round picture, every other one mirrored. That is why a piece does not run from
 * point n to n + 1: its even point `a` and its odd point `b` take turns (0 1, 2 1, 2 3, 4 3 ...). */
#include "capo_stage.h"

#define FLOOR_OT (g_OrderingTable + 0x830)

/* 801E1CD8, 1268 bytes: one colour for the whole floor; pieces with a point closer than 0x60 are left out */
s32 CapoFloor_Draw(void)
{
    DVECTOR xy[17][8];
    s32 z[17][8];
    SVECTOR up = { 0, 0x1000, 0 };
    DVECTOR centre;
    CVECTOR colour = { 0x80, 0x80, 0x80, 0 };
    s32 p, flag;
    POLY_FT3 *tri;
    POLY_FT4 *quad;
    DVECTOR *pa, *pb;
    s32 *za, *zb;
    s32 i, k;
    s16 a, b;

    NormalColorCol(&up, &colour, &colour);
    up.vy = 0;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(g_CapoBuffer->floor[0], (s32 *)xy, z[0], 17 * 8);
    RotTransPers(&up, (s32 *)&centre, &p, &flag);
    tri = g_CapoBuffer->centre;
    b = 1;
    a = 0;
    for (k = 0; k < 7; k++, tri++) {
        setRGB0(tri, colour.r, colour.g, colour.b);
        setXY3(tri, xy[0][a].vx, xy[0][a].vy, xy[0][b].vx, xy[0][b].vy, centre.vx, centre.vy);
        AddPrim(FLOOR_OT, tri);
        if (a < b)
            a += 2;
        else
            b += 2;
    }
    setRGB0(tri, colour.r, colour.g, colour.b);
    setXY3(tri, xy[0][0].vx, xy[0][0].vy, xy[0][b].vx, xy[0][b].vy, centre.vx, centre.vy);
    AddPrim(FLOOR_OT, tri);

    quad = g_CapoBuffer->ring[0];
    for (k = 0; k < 16; k++) {
        b = 1;
        a = 0;
        pa = xy[k];
        pb = pa + 1;
        za = z[k];
        zb = za + 1;
        for (i = 0; i < 7; i++, quad++) {
            if (za[8] - 0x60 > 0 && *zb - 0x60 > 0) {
                setRGB0(quad, colour.r, colour.g, colour.b);
                setXY4(quad, pa[8].vx, pa[8].vy, pb[8].vx, pb[8].vy,
                       pa->vx, pa->vy, pb->vx, pb->vy);
                AddPrim(FLOOR_OT, quad);
            }
            if (a < b)
                pa += 2, za += 2, a += 2;
            else
                pb += 2, zb += 2, b += 2;
        }
        if (z[k + 1][0] - 0x60 > 0 && *zb - 0x60 > 0) {
            setRGB0(quad, colour.r, colour.g, colour.b);
            setXY4(quad, xy[k + 1][0].vx, xy[k + 1][0].vy, pb[8].vx, pb[8].vy,
                   xy[k][0].vx, xy[k][0].vy, pb->vx, pb->vy);
            AddPrim(FLOOR_OT, quad);
        }
        quad++;
    }
    return 1;
}

/* the picture's corner, and how far the texture goes from it per ring, in 1/4096 dots */
#define FLOOR_U       255
#define FLOOR_V       227
#define FLOOR_U1(r)   ((r) * -37345 >> 12)
#define FLOOR_V1(r)   ((r) * -37827 >> 12)
#define FLOOR_V0(r)   ((r) * -54693 >> 12)

/* 801E21CC, 936 bytes: the points, each ring one point turned seven times by 45 degrees, and the pictures */
s32 CapoFloor_Init(CapoBuffer *buffer)
{
    MATRIX m;
    s32 flag;
    POLY_FT3 *tri;
    POLY_FT4 *quad;
    s32 i, j;

    VEC_SET(SVECTOR, &buffer->floor[0][0], 0, 0, -312);
    for (i = 1; i < 17; i++) {
        SVECTOR *w = &buffer->floor[i][0];
        s32 width;

        w->vx = 0;
        w->vy = 0;
        width = (-COS(i * 120) * 39 >> 10) + 312;
        w->vz = w[-8].vz - width;
    }
    m = g_IdentityMatrix;
    RotMatrixY(0x200, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 17; i++)
        for (j = 1; j < 8; j++)
            RotTransSV(&buffer->floor[i][j - 1], &buffer->floor[i][j], &flag);
    for (i = 0, tri = buffer->centre; i < 8; i++, tri++) {
        SetPolyFT3(tri);
        SetSemiTrans(tri, 0);
        setUV3(tri, 255, 213, 245, 217, 255, 227);
        tri->clut = g_CapoSheets[0].clut + 0x80;
        tri->tpage = g_CapoSheets[0].tpage;
    }
    quad = buffer->ring[0];
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 8; j++, quad++) {
            SetPolyFT4(quad);
            SetSemiTrans(quad, 0);
            setUV4(quad, FLOOR_U, FLOOR_V0(i + 2) + FLOOR_V, FLOOR_U1(i + 2) + FLOOR_U, FLOOR_V1(i + 2) + FLOOR_V,
                   FLOOR_U, FLOOR_V0(i + 1) + FLOOR_V, FLOOR_U1(i + 1) + FLOOR_U, FLOOR_V1(i + 1) + FLOOR_V);
            quad->clut = g_CapoSheets[0].clut + 0x80;
            quad->tpage = g_CapoSheets[0].tpage;
        }
    }
    return 1;
}
