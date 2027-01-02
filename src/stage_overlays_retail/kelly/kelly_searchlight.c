/*
 * kelly_searchlight.c -- the light show of BAG2 Kelly's stage (cue 0; BUST2.BIN entry 236 item 0, 801DB1B8): two
 * searchlights whose spots wander along the walls of the street. The walls are one path of 19 pieces seen from above; a
 * light keeps how far along it its spot is and how high. Retail reconstruction.
 *
 *   801E3898  KellyPath_Init             the lengths, angles and starts of the path's pieces
 *   801E3A70  KellySearchlight_Sweep
 *   801E3B1C  KellySearchlight_Init
 *   801E3C74  KellySearchlight_Move      801E3D34 and 801E3D98 are the middle of it, not routines
 *   801E3E40  KellyLightShow_Step        801E6E7C, the steps
 *   801E3E80  KellyLightShow_Start
 *   801E3FA4  KellyLightShow_Run
 *   801E403C  KellyLightShow_End
 *   801E404C  KellySearchlight_Turn      the lamp's head, towards its spot
 *   801E4368  KellySearchlight_Draw      the spot, cut where the path bends, and the beam to it
 *   801E47D4  KellyBeam_Draw             three shaded sides
 *   801E4E10  KellySearchlight_DrawSpot  one piece of the spot
 */
#include "kelly_stage.h"

typedef struct {                /* 0x3C bytes */
    s16 at;                     /* +0x00 the spot's place: how far along the path */
    s16 height;                 /* +0x02 */
    s16 speed;                  /* +0x04 along the path, each picture */
    s16 climb;                  /* +0x06 */
    s16 last, first;            /* +0x08 the pieces of the path it turns back at */
    s16 piece;                  /* +0x0C the piece of the path it is on */
    s16 piece_before;           /* +0x0E */
    s16 offset;                 /* +0x10 how far along that piece */
    s16 size;                   /* +0x12 of the spot */
    s8 node;                    /* +0x14 the lamp's head */
    s8 node2;                   /* +0x15 */
    s8 object;                  /* +0x16 */
    s8 on;                      /* +0x17 */
    SVECTOR from, mid, to;      /* +0x18 the spot's corners and its middle */
    SVECTOR lamp;               /* +0x30 */
    s32 angle;                  /* +0x38 of the beam */
} KellySearchlight;

typedef struct { SVECTOR from, to; } KellySpot;
typedef struct { s32 corner[3][4]; } BeamSides;
typedef struct { s16 x, y, w, h; } SpotRect;
typedef s32 (*LightShowStep)(void);

extern KellySearchlight g_KellySearchlights[2];     /* 801E7334 */
extern LightShowStep g_KellyLightShowSteps[3];      /* 801E6E7C */
extern s32 g_KellySpotHeights[19];          /* 801E6E30 the height the spot goes to on each piece of the path */
extern s32 g_KellyPathLength;               /* 801E732C */
extern u8 g_KellyFlicker;                   /* 801E6F6C 0..31 */
extern BeamSides g_KellyBeamSides;          /* 801DB214 the four corners of each side */

s32 KellySearchlight_Init(KellySearchlight *h, SVECTOR *lamp, s32 at, s32 height, s32 size, s32 last, s32 first, /* 801E3B1C */
                          s8 node, s8 node2, s8 object);
s32 KellySearchlight_Move(KellySearchlight *h, s32 along, s32 climb);     /* 801E3C74 */
s32 KellySearchlight_Turn(KellySearchlight *h);                   /* 801E404C */
s32 KellySearchlight_Draw(KellySearchlight *h);                   /* 801E4368 */
KellySpot KellySearchlight_DrawSpot(KellySearchlight *h, SVECTOR *v, KellyPathPoint *way, SpotRect *rect, u8 shade); /* 801E4E10 */

s32 KellyPath_Init(void)                                                /* 801E3898 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    KellyPathPoint *p, *before;
    SVECTOR from, to, aim;
    s32 i, start;
    s16 x, z;

    p = g_KellyPath;
    memset(p, 0, sizeof g_KellyPath);
    before = p;
    setVector(&to, mesh->v[0].vx >> 1, mesh->v[0].vy >> 1, mesh->v[0].vz >> 1);
    for (i = 0, start = 0; i < 19; i++, p++) {
        p->start = start;
        from = to;
        to.vx = mesh->v[i + 1].vx >> 1;
        x = to.vx - from.vx;
        to.vz = mesh->v[i + 1].vz >> 1;
        z = to.vz - from.vz;
        p->length = SquareRoot0(x * x + z * z);
        aim = KellyStage_Aim(&from, &to);
        p->angle = aim.vy;
        p->pos = from;
        start += p->length;
        p->before = before;
        before->behind = p;
        before = p;
    }
    g_KellyPathLength = start;
    return 1;
}

s32 KellySearchlight_Sweep(KellySearchlight *h)                         /* 801E3A70 */
{
    if (h->piece != h->piece_before) {
        if (h->piece == h->first || h->piece == h->last) h->speed *= -1;
        h->piece_before = h->piece;
    }
    h->climb = (g_KellySpotHeights[h->piece] - h->height) >> 4;
    KellySearchlight_Move(h, h->speed, h->climb);
    return 1;
}

s32 KellySearchlight_Init(KellySearchlight *h, SVECTOR *lamp, s32 at, s32 height, s32 size, s32 last, s32 first, /* 801E3B1C */
                          s8 node, s8 node2, s8 object)
{
    KellyPathPoint *p;
    s32 i;

    h->on = 1;
    h->at = at;
    h->height = height;
    h->node = node;
    h->node2 = node2;
    h->object = object;
    h->size = size;
    h->lamp = *lamp;
    h->last = last;
    h->first = first;
    h->piece = 999;
    h->offset = 0;
    h->angle = 0x400;
    h->speed = (rand() % 5 - 2) * 30 + 10;
    h->climb = 0;
    for (i = 0, p = g_KellyPath; i < 18; i++, p++)
        if (h->at - p->start - p->length < 0) break;
    h->piece = i;
    h->offset = h->at - g_KellyPath[h->piece].start;
    return 1;
}

s32 KellySearchlight_Move(KellySearchlight *h, s32 along, s32 climb)    /* 801E3C74 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;

    h->at += along;
    h->height += climb;
    h->offset = h->at - g_KellyPath[h->piece].start;
    if (h->offset > g_KellyPath[h->piece].length) {
        if (h->piece == h->last) {
            h->at = g_KellyPath[h->piece + 1].start - 1;
            h->offset = g_KellyPath[h->piece].length - 1;
            return 0;
        }
        h->offset -= g_KellyPath[h->piece].length;
        h->piece++;
    }
    if (h->offset < 0) {
        if (h->piece == h->first) {
            h->at = g_KellyPath[h->piece].start + 1;
            h->offset = 1;
            return 0;
        }
        h->piece--;
        h->offset = g_KellyPath[h->piece].length + h->offset;
    }
    if (h->height > (mesh->v[20].vy >> 2) - (mesh->v[0].vy >> 2)) h->height = (mesh->v[20].vy >> 2) - (mesh->v[0].vy >> 2);
    if (h->height < (mesh->v[21].vy >> 2) - (mesh->v[0].vy >> 2)) h->height = (mesh->v[21].vy >> 2) - (mesh->v[0].vy >> 2);
    return 1;
}

s32 KellyLightShow_Step(void)                                           /* 801E3E40 */
{
    g_KellyLightShowSteps[g_KellyLightShow.state]();
    return 1;
}

s32 KellyLightShow_Start(void)                                          /* 801E3E80 */
{
    SVECTOR a, b;

    setVector(&a, g_StageObject->object[0].t[0], g_StageObject->object[0].t[1], g_StageObject->object[0].t[2]);
    setVector(&b, g_StageObject->object[1].t[0], g_StageObject->object[1].t[1], g_StageObject->object[1].t[2]);
    KellySearchlight_Init(&g_KellySearchlights[0], &a, g_KellyPath[9].start, 0, 0x400, 15, 3, 0, 1, 0);
    KellySearchlight_Init(&g_KellySearchlights[1], &b, g_KellyPath[9].start, 0, 0x400, 15, 3, 2, 3, 1);
    g_KellyLightShow.time = 0;
    g_KellyLightShow.state = 1;
    return 1;
}

s32 KellyLightShow_Run(void)                                            /* 801E3FA4 */
{
    s32 i, count = 0;

    for (i = 0; i < 2; i++) {
        if (g_KellySearchlights[i].on) {
            KellySearchlight_Sweep(&g_KellySearchlights[i]);
            KellySearchlight_Draw(&g_KellySearchlights[i]);
            KellySearchlight_Turn(&g_KellySearchlights[i]);
            count++;
        }
    }
    g_KellyLightShow.state += (u32)(count - 1) >> 31;
    return 1;
}

s32 KellyLightShow_End(void)                                            /* 801E403C */
{
    g_KellyLightShow.state = 0;
    return 1;
}

s32 KellySearchlight_Turn(KellySearchlight *h)                          /* 801E404C */
{
    SVECTOR aim, here;

    g_StageObject->object[h->object] = g_IdentityMatrix;
    g_StageObject->object[h->object].t[0] = g_StageObject->origin[h->object].vx;
    g_StageObject->object[h->object].t[1] = g_StageObject->origin[h->object].vy;
    g_StageObject->object[h->object].t[2] = g_StageObject->origin[h->object].vz;
    setVector(&here, g_StageObject->object[h->object].t[0], g_StageObject->object[h->object].t[1],
              g_StageObject->object[h->object].t[2]);
    if (g_StageObject->origin[h->object].vx < 0) {
        aim = KellyStage_Aim(&here, &h->mid);
        *NODE(h->node)->local = g_IdentityMatrix;
        RotMatrixY(aim.vy, NODE(h->node)->local);
    } else {
        aim = KellyStage_Aim(&h->mid, &here);
        *NODE(h->node)->local = g_IdentityMatrix;
        RotMatrixY(aim.vy, NODE(h->node)->local);
    }
    return 1;
}

s32 KellySearchlight_Draw(KellySearchlight *h)                          /* 801E4368 */
{
    SVECTOR v[4];
    KellySpot spot[10];
    KellySearchlight s;
    SpotRect rect;
    s32 i = 0, count, far, rest, scale;

    s = *h;
    count = 0;
    while (s.piece >= 0 && s.size > 1) {
        scale = (0x1000 - SIN(h->angle - abs(g_KellyPath[s.piece].angle))) * 4 + 0x1000;
        far = s.size * scale >> 12;
        rest = 0;
        if (s.offset < far) {
            rest = ((far - s.offset + 5) << 12) / scale;
            far = s.offset + 5;
        }
        setVector(&v[0], s.offset, s.height, 0);
        setVector(&v[2], s.offset, s.height - h->size, 0);
        setVector(&v[1], s.offset - far, s.height, 0);
        setVector(&v[3], s.offset - far, s.height - h->size, 0);
        rect.x = ((h->size - s.size) >> 4) + 0x40;
        rect.y = 0;
        rect.w = (s.size - rest) >> 4;
        rect.h = 0x3F;
        if (rect.x + rect.w > 0x7F) rect.w = 0x7F - rect.x;
        spot[i++] = KellySearchlight_DrawSpot(&s, v, &g_KellyPath[s.piece], &rect, abs(0x10 - g_KellyFlicker) + 0x60);
        count++;
        s.size = rest;
        s.piece--;
        s.offset = g_KellyPath[s.piece].length + 5;
    }
    h->from = spot[0].from;
    h->to = spot[count - 1].to;
    setVector(&h->mid, (spot[0].from.vx + spot[i - 1].to.vx) >> 1, (spot[0].from.vy + spot[i - 1].to.vy) >> 1,
              (spot[0].from.vz + spot[i - 1].to.vz) >> 1);
    v[0] = KellyStage_Aim(&h->lamp, &h->mid);
    h->angle = v[0].vy;
    KellyBeam_Draw(&h->lamp, &h->mid, 100, 420, abs(0x10 - g_KellyFlicker) + 0x30, 0);
    g_KellyFlicker = (g_KellyFlicker + 2) & 0x1F;
    return 1;
}

s32 KellyBeam_Draw(SVECTOR *from, SVECTOR *to, s32 near, s32 far, u8 shade, u8 way)     /* 801E47D4 */
{
    SVECTOR v[8];
    DVECTOR xy[8];
    MATRIX m;
    s32 otz[4];
    BeamSides side;
    s32 p, flag;
    s32 i;

    m = g_IdentityMatrix;
    memset(v, 0, sizeof v);
    v[0] = *from;
    v[4] = *to;
    switch (way) {
    case 0:
        v[1].vy = near;
        v[5].vy = far;
        RotMatrixZ(0x555, &m);
        SetRotMatrix(&m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = 0;
        SetTransMatrix(&m);
        break;
    case 1:
        v[1].vz = near;
        v[5].vz = far;
        RotMatrixY(0x555, &m);
        SetRotMatrix(&m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = 0;
        SetTransMatrix(&m);
        break;
    }
    RotTransSV(&v[1], &v[2], &flag);
    RotTransSV(&v[2], &v[3], &flag);
    RotTransSV(&v[5], &v[7], &flag);
    RotTransSV(&v[7], &v[6], &flag);
    v[1].vx += v[0].vx;
    v[1].vy += v[0].vy;
    v[1].vz += v[0].vz;
    v[2].vx += v[0].vx;
    v[2].vy += v[0].vy;
    v[2].vz += v[0].vz;
    v[3].vx += v[0].vx;
    v[3].vy += v[0].vy;
    v[3].vz += v[0].vz;
    v[5].vx += v[4].vx;
    v[5].vy += v[4].vy;
    v[5].vz += v[4].vz;
    v[6].vx += v[4].vx;
    v[6].vy += v[4].vy;
    v[6].vz += v[4].vz;
    v[7].vx += v[4].vx;
    v[7].vy += v[4].vy;
    v[7].vz += v[4].vz;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz[0] = RotAverage4(&v[0], &v[1], &v[2], &v[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3], &p, &flag);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz[1] = RotAverage4(&v[4], &v[5], &v[6], &v[7], (s32 *)&xy[4], (s32 *)&xy[5], (s32 *)&xy[6], (s32 *)&xy[7], &p, &flag);
    if ((u32)(otz[0] - 0x60) < 0x1000) {
        side = g_KellyBeamSides;
        for (i = 0; i < 3; i++) {
            POLY_G4 *g = NEXT_PRIM(POLY_G4);

            SetPolyG4(g);
            g->r1 = shade;
            g->g1 = shade;
            g->b1 = shade;
            g->r3 = shade;
            g->g3 = shade;
            g->b3 = shade;
            g->r0 = 0;
            g->g0 = 0;
            g->b0 = 0;
            g->r2 = 0;
            g->g2 = 0;
            g->b2 = 0;
            SetSemiTrans(g, 1);
            g->x0 = xy[side.corner[i][0]].vx;
            g->y0 = xy[side.corner[i][0]].vy;
            g->x1 = xy[side.corner[i][1]].vx;
            g->y1 = xy[side.corner[i][1]].vy;
            g->x2 = xy[side.corner[i][2]].vx;
            g->y2 = xy[side.corner[i][2]].vy;
            g->x3 = xy[side.corner[i][3]].vx;
            g->y3 = xy[side.corner[i][3]].vy;
            addPrim(g_OrderingTable + otz[0] - 0x60, g);
            g->code |= 2;
            *(u32 *)g_PrimNext = 0x1000000;
            p = 0xE1000620;
            ((DR_TPAGE *)g_PrimNext)->code[0] = p;
            addPrim(g_OrderingTable + otz[0] - 0x60, g_PrimNext);
            g_PrimNext += sizeof(DR_TPAGE);
        }
    }
    return 1;
}

KellySpot KellySearchlight_DrawSpot(KellySearchlight *h, SVECTOR *v, KellyPathPoint *way, SpotRect *rect, u8 shade) /* 801E4E10 */
{
    MATRIX m;
    s32 xy[4];
    s32 flag, depth;
    s32 otz;
    KellySpot spot;

    m = g_IdentityMatrix;
    RotMatrixY(way->angle, &m);
    m.t[0] = way->pos.vx;
    m.t[1] = way->pos.vy;
    m.t[2] = way->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v[0], &v[0], &flag);
    RotTransSV(&v[1], &v[1], &flag);
    RotTransSV(&v[2], &v[2], &flag);
    RotTransSV(&v[3], &v[3], &flag);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers4(&v[0], &v[1], &v[2], &v[3], &xy[0], &xy[1], &xy[2], &xy[3], &depth, &flag);
    if ((u32)(otz - 0x92) < 0x1000 && h->piece != 3 && h->piece != 15 && ((DVECTOR *)xy)[0].vx > ((DVECTOR *)xy)[1].vx) {
        POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

        SetPolyFT4(p);
        p->r0 = shade;
        p->g0 = shade;
        p->b0 = shade;
        SetSemiTrans(p, 1);
        p->tpage = g_KellySheets[0].tpage | 0x20;
        p->clut = g_KellySheets[0].clut;
        setUVWH(p, rect->x, rect->y, rect->w, rect->h);
        p->x0 = ((DVECTOR *)xy)[0].vx;
        p->y0 = ((DVECTOR *)xy)[0].vy;
        p->x1 = ((DVECTOR *)xy)[1].vx;
        p->y1 = ((DVECTOR *)xy)[1].vy;
        p->x2 = ((DVECTOR *)xy)[2].vx;
        p->y2 = ((DVECTOR *)xy)[2].vy;
        p->x3 = ((DVECTOR *)xy)[3].vx;
        p->y3 = ((DVECTOR *)xy)[3].vy;
        addPrim(g_OrderingTable + otz - 0x18C, p);
    }
    spot.from = v[0];
    spot.to = v[3];
    return spot;
}
