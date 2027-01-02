/*
 * kelly_manhole.c -- cue 1 of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): water throws the covers of two
 * manholes up, keeps them spinning on its column and lets them fall. Retail reconstruction.
 *
 *   801E2A0C  KellyManhole_Init
 *   801E2A68  KellyManholes_Step     every picture: both manholes, then the sparks (drops)
 *   801E2AE8  KellyManhole_Rest      801E6E10, the steps
 *   801E2B10  KellyManhole_Shake
 *   801E2C28  KellyManhole_Burst
 *   801E2D04  KellyManhole_Rise
 *   801E2DA8  KellyManhole_Spin
 *   801E2F50  KellyManhole_Drop
 *   801E301C  KellyManhole_Settle
 *   801E30E0  KellyManhole_End       the first one sets off the second
 *   801E3114  KellyManhole_DrawCover     a square in the air
 *   801E3458  KellyManhole_Splash        drops that reach the cover fly apart and push it
 *   801E356C  KellyManhole_DrawHole      a square in the street
 */
#include "kelly_stage.h"

typedef SVECTOR SquareCorners[4];
typedef s32 (*ManholeStep)(KellyManhole *m, s32 i);

#define COVER 0x200             /* the edge of a cover */

extern ManholeStep g_KellyManholeSteps[8];  /* 801E6E10 */

s32 KellyManhole_DrawCover(SVECTOR *pos, SVECTOR *rot, s32 size, s8 kind);         /* 801E3114 */
s32 KellyManhole_Splash(KellyManhole *m);                                          /* 801E3458 */
s32 KellyManhole_DrawHole(SVECTOR *pos, s32 size, s8 kind);                        /* 801E356C */

s32 KellyManhole_Init(KellyManhole *m, SVECTOR *pos)                    /* 801E2A0C */
{
    memset(m, 0, sizeof *m);
    m->pos = *pos;
    return 1;
}

s32 KellyManholes_Step(void)                                            /* 801E2A68 */
{
    s32 i;

    for (i = 0; i < 2; i++) g_KellyManholeSteps[g_KellyManholes[i].state](&g_KellyManholes[i], i);
    KellySparks_Draw();
    return 1;
}

s32 KellyManhole_Rest(KellyManhole *m, s32 i)                           /* 801E2AE8 */
{
    KellyManhole_DrawHole(&m->pos, COVER, 0);
    return 1;
}

s32 KellyManhole_Shake(KellyManhole *m, s32 i)                          /* 801E2B10 */
{
    SVECTOR v;
    s32 dx, dy;

    CLEAR(SVECTOR, &v)
    v = m->pos;
    dx = rand() % 40 - 20;
    dy = rand() % 20 - 10;
    v.vx += dx;
    v.vy += dy;
    KellyManhole_DrawHole(&v, COVER, 0);
    v.vx -= dx;
    v.vy -= dy;
    return 1;
}

s32 KellyManhole_Burst(KellyManhole *m, s32 n)                          /* 801E2C28 */
{
    s32 i;

    m->speed = 100;
    for (i = 0; i < 8; i++) KellySpark_Add(&m->pos, rand() % 40 - 20, 0, rand() % 40 - 20, 0, 0);
    m->time = 0;
    m->state++;
    return 1;
}

s32 KellyManhole_Rise(KellyManhole *m, s32 i)                           /* 801E2D04 */
{
    SVECTOR v;

    KellyManhole_DrawCover(&m->pos, &m->rot, COVER, 0);
    m->pos.vy += m->speed;
    m->speed -= 10;
    m->rot.vx += 0xC0;
    v = m->pos;
    v.vy = 0;
    KellyManhole_DrawHole(&v, COVER, 1);
    m->state += NEGATIVE(m->speed);
    return 1;
}

s32 KellyManhole_Spin(KellyManhole *m, s32 i)                           /* 801E2DA8 */
{
    SVECTOR v;

    m->pos.vy += m->speed;
    m->speed -= 10;
    setVector(&m->rot, 0, m->rot.vy + 0x80, 0x80);
    KellyManhole_DrawCover(&m->pos, &m->rot, COVER, 0);
    v = m->pos;
    v.vy = 0;
    KellyManhole_DrawHole(&v, COVER, 1);
    v.vx += rand() % 256 - 128;
    v.vz += rand() % 256 - 128;
    KellySpark_Add(&v, rand() % 8 - 4, 50, rand() % 8 - 4, 0, 0);
    KellyManhole_Splash(m);
    m->time++;
    m->state += NEGATIVE(0x80 - m->time);
    return 1;
}

s32 KellyManhole_Drop(KellyManhole *m, s32 i)                           /* 801E2F50 */
{
    SVECTOR v;

    m->pos.vy += m->speed;
    m->speed -= 10;
    setVector(&m->rot, 0, m->rot.vy + 0x10, m->rot.vz + 0x10);
    KellyManhole_DrawCover(&m->pos, &m->rot, COVER, 0);
    KellyManhole_Splash(m);
    v = m->pos;
    v.vy = 0;
    KellyManhole_DrawHole(&v, COVER, 1);
    m->state += NEGATIVE(m->pos.vy - (COVER * m->rot.vz >> 10));
    return 1;
}

s32 KellyManhole_Settle(KellyManhole *m, s32 i)                         /* 801E301C */
{
    SVECTOR v;

    v = m->pos;
    v.vy = 0;
    KellyManhole_DrawHole(&v, COVER, 1);
    m->pos.vy = COVER * m->rot.vz >> 10;
    setVector(&m->rot, 0, m->rot.vy + 0x100, m->rot.vz - 0x10);
    KellyManhole_DrawCover(&m->pos, &m->rot, COVER, 0);
    KellyManhole_Splash(m);
    m->state += NEGATIVE(m->rot.vz - 1);
    return 1;
}

/* Clears the first spark 64 times: the index is missing in retail. */
s32 KellyManhole_End(KellyManhole *m, s32 n)                            /* 801E30E0 */
{
    s32 i;

    m->state = 0;
    m->pos.vy = 0;
    if (n < 1) m[1].state = 2;
    for (i = 0; i < 64; i++) g_KellySparks->on = 0;
    return 1;
}

s32 KellyManhole_DrawCover(SVECTOR *pos, SVECTOR *rot, s32 size, s8 kind)          /* 801E3114 */
{
    SVECTOR v[4];
    DVECTOR xy[4];
    MATRIX m;
    s32 flag, depth;
    s32 otz;
    POLY_FT4 *p;

    m = g_IdentityMatrix;
    CLEAR(SquareCorners, v)
    size >>= 1;
    v[0].vx -= size;
    v[0].vz -= size;
    v[1].vx += size;
    v[1].vz -= size;
    v[2].vx -= size;
    v[2].vz += size;
    v[3].vx += size;
    v[3].vz += size;
    RotMatrix(rot, &m);
    SetRotMatrix(&m);
    m.t[0] = pos->vx;
    m.t[1] = pos->vy;
    m.t[2] = pos->vz;
    SetTransMatrix(&m);
    RotTransSV(&v[0], &v[0], &flag);
    RotTransSV(&v[1], &v[1], &flag);
    RotTransSV(&v[2], &v[2], &flag);
    RotTransSV(&v[3], &v[3], &flag);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotAverage4(&v[0], &v[1], &v[2], &v[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3],
                      &depth, &flag);
    if ((u32)(otz - 0x60) < 0x1000) {
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        setUVWH(p, kind * 0x28 + 0x80, 0, 0x27, 0x28);
        p->r0 = 0x80;
        p->g0 = 0x80;
        p->b0 = 0x80;
        SetSemiTrans(p, 0);
        p->tpage = g_KellySheets[0].tpage;
        p->clut = g_KellySheets[0].clut - (kind * 0x40 - 0x40);
        p->x0 = xy[0].vx;
        p->y0 = xy[0].vy;
        p->x1 = xy[1].vx;
        p->y1 = xy[1].vy;
        p->x2 = xy[2].vx;
        p->y2 = xy[2].vy;
        p->x3 = xy[3].vx;
        p->y3 = xy[3].vy;
        addPrim(g_OrderingTable + otz - 0x60, p);
    }
    return 1;
}

s32 KellyManhole_Splash(KellyManhole *m)                                /* 801E3458 */
{
    KellySpark *s;
    s32 i;

    for (i = 0, s = g_KellySparks; i < 64; i++, s++) {
        if (s->on && m->pos.vy < s->pos.vy) {
            m->speed += 8;
            s->vel.vy >>= 1;
            s->vel.vx = rand() % 40 - 20;
            s->vel.vz = rand() % 40 - 20;
            s->pos.vy = m->pos.vy;
        }
    }
    return 1;
}

s32 KellyManhole_DrawHole(SVECTOR *pos, s32 size, s8 kind)              /* 801E356C */
{
    SVECTOR v[4];
    DVECTOR xy[4];
    MATRIX m;
    s32 depth, flag;
    s32 otz;
    POLY_FT4 *p;

    m = g_IdentityMatrix;
    size >>= 1;
    v[0] = *pos;
    v[1] = *pos;
    v[2] = *pos;
    v[3] = *pos;
    v[0].vx -= size;
    v[0].vz -= size;
    v[1].vx += size;
    v[1].vz -= size;
    v[2].vx -= size;
    v[2].vz += size;
    v[3].vx += size;
    v[3].vz += size;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotAverage4(&v[0], &v[1], &v[2], &v[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3],
                      &depth, &flag);
    if ((u32)(otz - 0x60) < 0x1000) {
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        setUVWH(p, kind * 0x28 + 0x80, 0, 0x27, 0x28);
        p->r0 = 0x80;
        p->g0 = 0x80;
        p->b0 = 0x80;
        SetSemiTrans(p, 0);
        p->tpage = g_KellySheets[0].tpage;
        p->clut = g_KellySheets[0].clut - (kind * 0x40 - 0x40);
        p->x0 = xy[0].vx;
        p->y0 = xy[0].vy;
        p->x1 = xy[1].vx;
        p->y1 = xy[1].vy;
        p->x2 = xy[2].vx;
        p->y2 = xy[2].vy;
        p->x3 = xy[3].vx;
        p->y3 = xy[3].vy;
        addPrim(g_OrderingTable + otz + kind - 0x60, p);
    }
    return 1;
}
