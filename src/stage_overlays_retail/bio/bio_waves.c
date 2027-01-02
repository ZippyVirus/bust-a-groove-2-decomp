/*
 * bio_waves.c -- the two sheets that wave like cloth in front of BAG2 Bi-O's first scene. Retail reconstruction.
 */
#include "bio_stage.h"

typedef struct {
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
void SetPolyGT4(POLY_GT4 *p);               /* 8004AEAC */

/* a sheet of 5 x 9 points */
typedef struct {                /* 0x2D0 bytes */
    SVECTOR point[45];          /* +0x000 */
    s32 phase[45];              /* +0x168 */
    s16 shade[45];              /* +0x21C */
    s16 edge[45];               /* +0x276 1: this point stays black */
} BioWave;
extern BioWave g_BioWaves[2];               /* 801E3090 */

void BioWave_Draw(s16 n, SVECTOR *point, s16 nx, s16 ny, s16 *edge);      /* 801DD390 */

/* 801DCB98 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 225 words, 12 bytes shorter; retail's outer loops are not optimised; `goto` loops come close but are no readable source. */
void BioWaves_Init(void)
{
    StageMesh *m = NODE(4)->mesh;
    SVECTOR a[4], b[4];
    s32 flip = 0;
    s32 cols = 5;
    s16 i, j, k;

    a[0].vx = (m->v[30].vx >> 2) - 5000;
    a[0].vy = -500;
    a[0].vz = m->v[30].vz >> 1;
    a[1].vx = m->v[31].vx >> 2;
    a[1].vy = -500;
    a[1].vz = m->v[31].vz >> 1;
    a[2].vx = (m->v[32].vx >> 2) - 5000;
    a[2].vy = -500;
    a[2].vz = m->v[32].vz >> 1;
    a[3].vx = m->v[33].vx >> 2;
    a[3].vy = -500;
    a[3].vz = m->v[33].vz >> 1;
    b[0].vx = m->v[34].vx >> 2;
    b[0].vy = -500;
    b[0].vz = m->v[34].vz >> 1;
    b[1].vx = (m->v[35].vx >> 2) + 5000;
    b[1].vy = -500;
    b[1].vz = m->v[35].vz >> 1;
    b[2].vx = m->v[36].vx >> 2;
    b[2].vy = -500;
    b[2].vz = m->v[36].vz >> 1;
    b[3].vx = (m->v[37].vx >> 2) + 5000;
    b[3].vy = -500;
    b[3].vz = m->v[37].vz >> 1;
    BioWave_Divide(a, g_BioWaves[0].point, 2, 3);
    BioWave_Divide(b, g_BioWaves[1].point, 2, 3);
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 9; j++) {
            k = i + j * cols;
            g_BioWaves[0].shade[k] = 0;
            g_BioWaves[1].shade[k] = 0;
            g_BioWaves[0].phase[k] = i * -0x300 - flip * 0x400;
            g_BioWaves[1].phase[k] = i * -0x300 - flip * 0x400;
            flip ^= 1;
        }
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 9; j++) {
            k = i + j * cols;
            if (i == 0)
                g_BioWaves[0].edge[k] = 1;
            else if (i == 4)
                g_BioWaves[1].edge[k] = 1;
            if (j == 0 || j == 8) {
                g_BioWaves[0].edge[k] = 1;
                g_BioWaves[1].edge[k] = 1;
            }
        }
    }
}

/* 801DCF1C */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 98 words, 16 bytes longer; retail's outer loops are not optimised, as in BioWaves_Init. */
void BioWaves_Step(void)
{
    BioWave *w = g_BioWaves;
    s32 cols = 5;
    s32 n, i, j;
    s16 k;

    for (n = 0; n < 2; n++) {
        BioWave_Draw(n, w->point, 2, 3, w->edge);
        for (i = 0; i < 5; i++) {
            for (j = 0; j < 9; j++) {
                k = i + j * cols;
                w->point[k].vy = (SIN(w->phase[k]) * 25 >> 11) - 500;
                if (k != j * cols) {
                    w->point[k].vy = (SIN(w->phase[k]) * 25 >> 9) - 500;
                    w->shade[k] = COS(w->phase[k]) * 5 >> 10;
                }
                w->phase[k] += 0x40;
                w->phase[k] &= 0xFFF;
            }
        }
        w++;
    }
}

/* 801DD094 */
void BioWave_Divide(SVECTOR *corner, SVECTOR *out, s16 nx, s16 ny)
{
    SVECTOR p[4];
    s32 cols, rows;
    s32 i, j, n;

    n = 0;
    cols = (1 << nx) + 1;
    rows = (1 << ny) + 1;
    SET_VECTOR(p[0], corner[0].vx, corner[0].vy, corner[0].vz);
    SET_VECTOR(p[1], corner[1].vx, corner[1].vy, corner[1].vz);
    SET_VECTOR(p[2], corner[2].vx, corner[2].vy, corner[2].vz);
    SET_VECTOR(p[3], corner[3].vx, corner[3].vy, corner[3].vz);
    for (i = 0; i < cols; i++) {
        out[i].vx = p[0].vx + ((p[1].vx - p[0].vx) >> nx) * i;
        out[i].vy = p[0].vy + ((p[1].vy - p[0].vy) >> nx) * i;
        out[i].vz = p[0].vz + ((p[1].vz - p[0].vz) >> nx) * i;
        out[i + cols * (rows - 1)].vx = p[2].vx + ((p[3].vx - p[2].vx) >> nx) * i;
        out[i + cols * (rows - 1)].vy = p[2].vy + ((p[3].vy - p[2].vy) >> nx) * i;
        out[i + cols * (rows - 1)].vz = p[2].vz + ((p[3].vz - p[2].vz) >> nx) * i;
    }
    for (j = 0; j < rows - 2; j++) {
        for (i = 0; i < cols; i++) {
            out[cols + n].vx = out[i].vx + ((out[i + cols * (rows - 1)].vx - out[i].vx) >> ny) * (j + 1);
            out[cols + n].vy = out[i].vy + ((out[i + cols * (rows - 1)].vy - out[i].vy) >> ny) * (j + 1);
            out[cols + n].vz = out[i].vz + ((out[i + cols * (rows - 1)].vz - out[i].vz) >> ny) * (j + 1);
            n++;
        }
    }
}

/* 801DD390 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 302 of 308 words, same size; one address is formed in another register. */
void BioWave_Draw(s16 n, SVECTOR *point, s16 nx, s16 ny, s16 *edge)
{
    DVECTOR sxy[45];
    s32 sz[45];
    POLY_GT4 *p;
    s16 cols, rows;
    s16 i, j, k;
    s16 mx, my;
    s32 otz;
    s16 *shade, *e, *sh2, *e2;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    cols = (1 << nx) + 1;
    rows = (1 << ny) + 1;
    PointList_Project(point, (s32 *)sxy, sz, cols * rows);
    for (i = 0; i < (1 << ny); i++) {
        for (j = 0; j < (1 << nx); j++) {
            p = NEXT_PRIM(POLY_GT4);
            k = j + i * cols;
            SetPolyGT4(p);
            p->clut = g_BioSheets[3].clut + 0x100;
            p->tpage = g_BioSheets[3].tpage;
            p->u0 = g_BioSheets[3].u + g_BioRects[0].u;
            p->v0 = g_BioSheets[3].v + g_BioRects[0].v;
            p->u1 = g_BioSheets[3].u + g_BioRects[0].u + g_BioRects[0].w - 1;
            p->v1 = g_BioSheets[3].v + g_BioRects[0].v;
            p->u2 = g_BioSheets[3].u + g_BioRects[0].u;
            p->v2 = g_BioSheets[3].v + g_BioRects[0].v + g_BioRects[0].h - 1;
            p->u3 = g_BioSheets[3].u + g_BioRects[0].u + g_BioRects[0].w - 1;
            p->v3 = g_BioSheets[3].v + g_BioRects[0].v + g_BioRects[0].h - 1;
            shade = &g_BioWaves[0].shade[k];
            p->r0 = shade[0] + 20;
            p->g0 = shade[0] + 40;
            p->b0 = shade[0] + 50;
            p->r1 = shade[1] + 20;
            p->g1 = shade[1] + 40;
            p->b1 = shade[1] + 50;
            p->r2 = shade[cols] + 20;
            p->g2 = shade[cols] + 40;
            p->b2 = shade[cols] + 50;
            p->r3 = shade[cols + 1] + 20;
            p->g3 = shade[cols + 1] + 40;
            p->b3 = shade[cols + 1] + 50;
            if (edge[k] == 1) {
                p->r0 = 0;
                p->g0 = 0;
                p->b0 = 0;
            }
            if ((edge + k)[1] == 1) {
                p->r1 = 0;
                p->g1 = 0;
                p->b1 = 0;
            }
            if ((edge + k)[cols] == 1) {
                p->r2 = 0;
                p->g2 = 0;
                p->b2 = 0;
            }
            if ((edge + k + cols)[1] == 1) {
                p->r3 = 0;
                p->g3 = 0;
                p->b3 = 0;
            }
            otz = ((sz[k] + sz[k + cols + 1]) >> 3) - 0x60;
            mx = (sxy[k].vx + sxy[k + 1].vx) >> 1;
            my = (sxy[k].vy + sxy[k + 1].vy) >> 1;
            if (otz >= 0 && otz < 0x1000) {
                *(s32 *)&p->x0 = *(s32 *)&sxy[k];
                *(s32 *)&p->x1 = *(s32 *)&sxy[k + 1];
                *(s32 *)&p->x2 = *(s32 *)&sxy[k + cols];
                *(s32 *)&p->x3 = *(s32 *)&sxy[k + cols + 1];
                if ((my > -300 && my < 500) && (mx > -300 && mx < 812))
                    addPrim(&g_OrderingTable[0xFEC], p);
            }
        }
    }
}
