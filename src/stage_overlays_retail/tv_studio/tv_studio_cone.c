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

#define NEXT_PRIM(type) ((*(type **)&g_PrimNext)++)
#define XY(at) (*(s32 *)&(at))          /* a screen point as one word */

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

#define CUR (ring & 1)                  /* the ring being made; written out each time, as in retail */
#define LAST ((ring - 1) & 1)           /* the ring above it */
#define DARKER(c)                                                                                                   \
    if (shade[LAST].c - 8 >= 0) shade[CUR].c = shade[LAST].c - 8;                                                   \
    else shade[CUR].c = 0;

/*
 * The corner i of the last loop is written `i << 2 >> 2`. Its value is i. Written as plain `i`, the compiler makes a
 * moving pointer of it, which retail does not have; the two shifts stop that and leave no instruction. What the original
 * source had there is not known.
 */
void Studio_DrawCone(VECTOR *at, SVECTOR *turn, CVECTOR *colour, s32 size)      /* 801DF948 */
{
    MATRIX m;
    VECTOR ray[16];
    SVECTOR rim[16];
    DVECTOR sxy[2][16];         /* two rings on the screen, used in turn */
    s32 sz[2][16];
    CVECTOR shade[2];
    SVECTOR v, next, middle;
    DVECTOR middleXY;
    s32 flag, depth;
    u32 i;
    s32 ring;
    s32 xy1, xy2, xy3;
    DR_TPAGE *mode;

    RotMatrixZYX(turn, &m);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    v.vy = -0x1000;
    for (i = 0; i < 16; i++) {
        s32 a = (i << 8) & 0xFFF;

        v.vx = (size * g_SinTable[a + 0x400]) >> 12;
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
    PointList_Project(rim, (s32 *)sxy[1], sz[1], 16);
    shade[1].r = colour->r >> 1;
    shade[1].g = colour->g >> 1;
    shade[1].b = colour->b >> 1;
    for (ring = 0; ; ring++) {
        for (i = 0; i < 16; i++) {
            next.vx = rim[i].vx + ((ray[i].vx * 0x200) >> 12);
            next.vy = rim[i].vy + ((ray[i].vy * 0x200) >> 12);
            next.vz = rim[i].vz + ((ray[i].vz * 0x200) >> 12);
            if (next.vy < 0) Studio_ClipToFloor(&rim[i], &next);
            rim[i].vx = next.vx;
            rim[i].vy = next.vy;
            rim[i].vz = next.vz;
        }
        PointList_Project(rim, (s32 *)sxy[CUR], sz[CUR], 16);
        if (shade[LAST].r || shade[LAST].g || shade[LAST].b) {
            DARKER(r)
            DARKER(g)
            DARKER(b)
            for (i = 0; i < 16; i++) {
                s32 j = (i + 1) & 15;

                xy1 = XY(sxy[LAST][j]);
                xy2 = XY(sxy[CUR][i]);
                xy3 = XY(sxy[CUR][j]);
                if (NormalClip(xy1, xy2, xy3) > 0) {                    /* only the side facing the camera */
                    s32 z = ((sz[CUR][i] + sz[LAST][j]) >> 3) - 0x60;   /* half the mean depth of the diagonal */

                    if ((u32)z < 0x1000) {
                        POLY_G4 *p;

                        mode = (DR_TPAGE *)g_PrimNext;
                        p = (POLY_G4 *)(mode + 1);
                        g_PrimNext = (u8 *)(p + 1);
                        SetDrawTPage(mode, 1, 1, 0x20);                 /* blend mode 1: add */
                        SetPolyG4(p);
                        SetSemiTrans(p, 1);
                        p->r0 = p->r1 = shade[LAST].r;
                        p->g0 = p->g1 = shade[LAST].g;
                        p->b0 = p->b1 = shade[LAST].b;
                        p->r2 = p->r3 = shade[CUR].r;
                        p->g2 = p->g3 = shade[CUR].g;
                        p->b2 = p->b3 = shade[CUR].b;
                        XY(p->x0) = XY(sxy[LAST][i]);
                        XY(p->x1) = xy1;
                        XY(p->x2) = xy2;
                        XY(p->x3) = xy3;
                        addPrim(&g_OrderingTable[z], p);
                        addPrim(&g_OrderingTable[z], mode);
                    }
                }
            }
        } else {
            shade[CUR].r = shade[CUR].g = shade[CUR].b = 0;
        }
        if (rim[0].vy <= 0) {                                           /* the floor: the pool of light */
            middle.vx = (rim[0].vx + rim[8].vx) >> 1;
            middle.vy = (rim[0].vy + rim[8].vy) >> 1;
            middle.vz = (rim[0].vz + rim[8].vz) >> 1;
            RotTransPers(&middle, (s32 *)&middleXY, &depth, &flag);
            for (i = 0; i < 16; i++) {
                POLY_F3 *p = NEXT_PRIM(POLY_F3);

                SetPolyF3(p);
                SetSemiTrans(p, 1);
                p->r0 = colour->r;
                p->g0 = colour->g;
                p->b0 = colour->b;
                XY(p->x0) = XY(middleXY);
                XY(p->x1) = XY(sxy[CUR][i << 2 >> 2]);
                XY(p->x2) = XY(sxy[CUR][(i + 1) & 15]);
                addPrim(&g_OrderingTable[0xFF0], p);
            }
            mode = NEXT_PRIM(DR_TPAGE);
            SetDrawTPage(mode, 1, 1, 0x20);
            addPrim(&g_OrderingTable[0xFF0], mode);
            break;
        }
    }
}
