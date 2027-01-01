/*
 * tv_studio_cone.c -- the spotlight cone of the ending TV studio (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8).
 * Retail reconstruction.
 *
 *   801DF85C  Studio_UnitFall      scale a direction so that it falls by exactly 1.0
 *   801DF8B8  Studio_ClipToFloor   move a point back along its line to height 0
 *   801DF948  Studio_DrawCone
 *
 * 16 rays leave the lamp. The cone is built downwards in rings of 16 points: every ring is 0x200 further along the rays,
 * until the floor is reached. Between two rings lie 16 four-cornered pieces, shaded from the colour of the upper ring to
 * that of the lower one, which is 8 darker. They are added to the picture (blend mode 1), so the light fades on its way
 * down. At the floor 16 triangles around the middle of the last ring make the pool of light.
 */
#include "tv_studio_stage.h"

void Studio_UnitFall(VECTOR *v)                                         /* 801DF85C */
{
    v->vx = -(v->vx << 12) / v->vy;
    v->vz = -(v->vz << 12) / v->vy;
    v->vy = -0x1000;
}

void Studio_ClipToFloor(SVECTOR *from, SVECTOR *to)                     /* 801DF8B8 */
{
    s32 up = -from->vy;
    s32 dy = to->vy - from->vy;

    to->vx = from->vx + (to->vx - from->vx) * up / dy;
    to->vy = 0;
    to->vz = from->vz + (to->vz - from->vz) * up / dy;
}

void Studio_DrawCone(VECTOR *at, SVECTOR *turn, CVECTOR *colour, s32 size)      /* 801DF948 */
{
    MATRIX m;
    VECTOR ray[16];
    SVECTOR rim[16];
    s32 sxy[2][16];             /* two rings on the screen, used in turn */
    s32 sz[2][16];
    CVECTOR shade[2];
    SVECTOR v, next, middle;
    s32 middleXY;
    s32 flag, depth;
    u32 i;
    s32 ring;

    RotMatrixZYX(turn, &m);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 16; i++) {
        s32 a = (i << 8) & 0xFFF;

        v.vx = (size * g_SinTable[a + 0x400]) >> 12;
        v.vy = -0x1000;
        v.vz = (size * g_SinTable[a]) >> 12;
        RotTrans(&v, &ray[i], &flag);
        Studio_UnitFall(&ray[i]);
    }
    for (i = 0; i < 16; i++) {
        rim[i].vx = at->vx + ((ray[i].vx * 0x80) >> 12);
        rim[i].vy = at->vy + ((ray[i].vy * 0x80) >> 12);
        rim[i].vz = at->vz + ((ray[i].vz * 0x80) >> 12);
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(rim, sxy[1], sz[1], 16);
    shade[1].r = colour->r >> 1;
    shade[1].g = colour->g >> 1;
    shade[1].b = colour->b >> 1;
    for (ring = 0; ; ring++) {
        s32 cur = ring & 1;
        s32 last;

        for (i = 0; i < 16; i++) {
            next.vx = rim[i].vx + ((ray[i].vx * 0x200) >> 12);
            next.vy = rim[i].vy + ((ray[i].vy * 0x200) >> 12);
            next.vz = rim[i].vz + ((ray[i].vz * 0x200) >> 12);
            if (next.vy < 0) Studio_ClipToFloor(&rim[i], &next);
            rim[i].vx = next.vx;
            rim[i].vy = next.vy;
            rim[i].vz = next.vz;
        }
        PointList_Project(rim, sxy[cur], sz[cur], 16);
        last = (ring - 1) & 1;
        if (shade[last].r || shade[last].g || shade[last].b) {
            shade[cur].r = shade[last].r - 8 < 0 ? 0 : shade[last].r - 8;
            shade[cur].g = shade[last].g - 8 < 0 ? 0 : shade[last].g - 8;
            shade[cur].b = shade[last].b - 8 < 0 ? 0 : shade[last].b - 8;
            for (i = 0; i < 16; i++) {
                s32 j = (i + 1) & 15;
                s32 xy1 = sxy[last][j];
                s32 xy2 = sxy[cur][i];
                s32 xy3 = sxy[cur][j];

                if (NormalClip(xy1, xy2, xy3) > 0) {                    /* only the side facing the camera */
                    s32 z = ((sz[cur][i] + sz[cur][j]) >> 3) - 0x60;

                    if ((u32)z < 0x1000) {
                        DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
                        POLY_G4 *p;

                        g_PrimNext += sizeof(DR_TPAGE) + sizeof(POLY_G4);
                        SetDrawTPage(mode, 1, 1, 0x20);                 /* blend mode 1: add */
                        p = (POLY_G4 *)(mode + 1);
                        SetPolyG4(p);
                        SetSemiTrans(p, 1);
                        p->r0 = p->r1 = shade[last].r;
                        p->g0 = p->g1 = shade[last].g;
                        p->b0 = p->b1 = shade[last].b;
                        p->r2 = p->r3 = shade[cur].r;
                        p->g2 = p->g3 = shade[cur].g;
                        p->b2 = p->b3 = shade[cur].b;
                        *(s32 *)&p->x0 = sxy[last][i];
                        *(s32 *)&p->x1 = xy1;
                        *(s32 *)&p->x2 = xy2;
                        *(s32 *)&p->x3 = xy3;
                        addPrim(&g_OrderingTable[z], p);
                        addPrim(&g_OrderingTable[z], mode);
                    }
                }
            }
        } else {
            shade[cur].r = shade[cur].g = shade[cur].b = 0;
        }
        if (rim[0].vy <= 0) {                                           /* the floor: the pool of light */
            DR_TPAGE *mode;

            middle.vx = (rim[0].vx + rim[8].vx) >> 1;
            middle.vy = (rim[0].vy + rim[8].vy) >> 1;
            middle.vz = (rim[0].vz + rim[8].vz) >> 1;
            RotTransPers(&middle, &middleXY, &depth, &flag);
            for (i = 0; i < 16; i++) {
                POLY_F3 *p = (POLY_F3 *)g_PrimNext;

                g_PrimNext += sizeof(POLY_F3);
                SetPolyF3(p);
                SetSemiTrans(p, 1);
                p->r0 = colour->r;
                p->g0 = colour->g;
                p->b0 = colour->b;
                *(s32 *)&p->x0 = middleXY;
                *(s32 *)&p->x1 = sxy[cur][i];
                *(s32 *)&p->x2 = sxy[cur][(i + 1) & 15];
                addPrim(&g_OrderingTable[0xFF0], p);
            }
            mode = (DR_TPAGE *)g_PrimNext;
            g_PrimNext += sizeof(DR_TPAGE);
            SetDrawTPage(mode, 1, 1, 0x20);
            addPrim(&g_OrderingTable[0xFF0], mode);
            break;
        }
    }
}
