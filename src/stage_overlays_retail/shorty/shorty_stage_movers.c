/* shorty_stage_movers.c -- the moving platform, the lift, the fireflies, the signs and the VRAM texture scrolls of
 * BAG2 Shorty's stage overlay (stage kind 5, entry 242 item 0, base 801DB1B8). How it works ------------ The
 * platform. Shorty's stage is a ride: root object 0 (the dance platform, with both dancers and the camera rig on
 * it, ShortyStage_Update) follows a closed path of 18 waypoints, the vertices 12..29 of the locator node 20 (a mesh
 * the designers used as a list of points). ShortyMover_Step 801DE8A8 is the whole vehicle model: 1. walk toward the
 * current waypoint with the Bresenham stepper (801DEB10): speed * g_FrameStep units along the major axis of the x/z
 * distance (speed 7, 12 with the Fever boost); arriving advances the waypoint; 2. aim at the midpoint between the
 * current and the next waypoint: heading = 0x400 - ratan2(dz, dx), so the platform turns into the corner before it
 * reaches it; 3. turn by 1/32 of the remaining heading error per frame (an exponential approach). Worked example:
 * error 0x200 (45 degrees) -> turn 0x10, then 0x0F, ... For a negative error the retail code keeps only the low
 * five bits ((d << 27) >> 27), so a left turn is never faster than 16 units a frame, a right turn unbounded. The
 * waypoint index is the script clock of ShortyStage_StepDispatcher (shorty_stage_core.c). The lift. Root object 1
 * (the lift with the lamp nodes 1..5) starts at the same corner at height -300 and follows the same path once the
 * platform has reached waypoint 1; in Fever (cue 0) its lamps light, rise 3 units a frame and their ordering-table
 * bias jumps to 0x180 so they draw in front. VRAM scrolls. ShortyTex_Scroll2/Scroll4 animate textures without
 * touching a polygon: they rotate a block of texels inside VRAM with two MoveImage copies, using the area below the
 * image as a temporary row buffer (copy the top s rows below the image, then move the whole image up by s). Four
 * column blocks with different s give the striped "flowing" signs. */
#include "shorty_stage.h"

typedef struct {
    s16 x, y, z;                /* +0x00 */
    s16 pad06;
    s16 speed;                  /* +0x08 */
    s16 heading;                /* +0x0A */
    s16 turn;                   /* +0x0C */
    s16 pad0e;
    s16 waypoint;               /* +0x10 */
} ShortyMover;

typedef struct { u8 pad[0x0E]; u8 u, v; u8 pad10[4]; u16 clut; u16 tpage; u8 pad18[0x10]; s16 img_x, img_y; u8 pad2c[4]; } TimRow;
typedef struct { s16 u, v, w, h; } ShortyRect;

typedef struct {                /* 801E6204, 30 records of 0x24 bytes */
    SVECTOR pos;                /* +0x00 */
    u8 pad08[0x10];
    s16 scale;                  /* +0x18 */
    s16 pad1a;
    s16 active;                 /* +0x1C */
    s16 alpha;                  /* +0x1E */
    u8 pad20[4];
} ShortyFirefly;

typedef struct {                /* 801E4DA4, 2 records of 0x2C bytes */
    POLY_FT4 *prim;             /* +0x00 the last packet built */
    u8 pad04[8];
    SVECTOR pt[4];              /* +0x0C */
} ShortySign;

extern ShortyMover g_ShortyPlatform;    /* 801E4A94 */
extern ShortyMover g_ShortyLift;        /* 801E4AB4 */
extern ShortyFirefly g_ShortyFireflies[30];   /* 801E6204 */
extern ShortySign g_ShortySigns[2];     /* 801E4DA4 */
extern TimRow g_TimRow55274;            /* 80055274 */
extern TimRow g_TimRow552D4;            /* 800552D4 */
extern TimRow g_TimRow55FCC;            /* 80055FCC */
extern TimRow g_TimRow56060;            /* 80056060 */
extern ShortyRect g_ShortyFireflyRect;  /* 801E4054 (data) */
extern ShortyRect g_ShortySignRect;     /* 801E40AC (data) */
extern ShortyRect g_ShortyLanternRect;  /* 801E415C (data) */
extern u16 g_ShortyLanternPhase[3];     /* 801E41C0 (data) */
extern s8  g_ShortyLampSway;            /* 801E41C6 (data): a signed byte, +-sway angle, flipped each frame */
extern u16 g_ShortyLiftToggle;          /* 801E437C (data) */

extern u8  g_ShortyFeverBoost;          /* 801E6643 */
extern u8  g_ShortyFeverLift;           /* 801E6644 */
extern u8  g_ShortyPlatformMoving;      /* 801E6645 */
extern s16 g_ShortyLiftTilt;            /* 801E5BE8 */
extern u16 g_ShortyLiftPhase;           /* 801E5BEA */
extern u16 g_ShortyLiftDelay;           /* 801E5BEC */
extern s16 g_ShortyLiftState;           /* 801E5BEE */

s32 Stepper(s16 x, s16 y, s16 tx, s16 ty, s16 *out, s16 n);  /* 801DEB10 */
s16 ShortyMover_Heading(SVECTOR *from, SVECTOR *to);        /* 801DD5F0 */
void ShortyMover_Step(ShortyMover *m);                      /* 801DE8A8 */
void ShortyTex_Scroll4(TimRow *row, s32 x, s32 y, s32 w, s32 h, s16 a, s16 b, s16 c, s16 d);   /* 801DD7AC */
void ShortyFx_SignQuads(void);                              /* 801DDB44 */
void ShortyFx_Lanterns(void);                               /* 801DD110 */
void ShortyFx_ResetFireflies(void);                         /* 801DE3D0 */
void ShortyFx_SpawnFirefly(void);                           /* 801DE41C */
void ShortyFx_DrawFireflies(void);                          /* 801DE514 */
void ShortyFx_LiftBob(StageRecordHead *st);                 /* 801DE65C */

#define SIN(a) g_SinTable[(a) & 0xFFF]
#define COS(a) g_SinTable[((a) & 0xFFF) + 0x400]
#define LOC20 (g_StageObject->node[20].mesh->v)

/* ============================================================================================================ */
/* 801DD094: the signs (VRAM scroll + two quads) and the three lanterns */
void ShortyFx_Signs(void)
{
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    ShortyTex_Scroll4(&g_TimRow55274, 0x78, 0, 0x40, 0x3E, 1, 2, 1, 2);
    ShortyFx_SignQuads();
    ShortyFx_Lanterns();
}

/* 801DD110: three swinging lantern quads between locator 20's vertices 9 and 10, semi-transparent, OT bias 0x180 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 188 words, 4 bytes shorter. */
void ShortyFx_Lanterns(void)
{
    SVECTOR p0, p1, p2, p3;
    s32 dummy, flag;
    SVECTOR *v = LOC20;
    s16 cx = (v[9].vx + v[10].vx) >> 1;
    s16 cy = v[9].vy + 0x1E;
    s16 cz = v[9].vz + 0x1E;
    s32 i;

    for (i = 0; i < 3; i = (s16)(i + 1)) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        u32 ph;
        s32 otz;

        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        SetSemiTrans(p, 1);
        p->r0 = 0x96;
        p->g0 = 0x96;
        p->b0 = 0xAA;
        p->u2 = p->u0 = g_TimRow552D4.u + (u8)g_ShortyLanternRect.u;
        p->v1 = p->v0 = g_TimRow552D4.v + (u8)g_ShortyLanternRect.v;
        p->clut = g_TimRow552D4.clut + 0x180;
        p->u3 = p->u1 = (u8)g_ShortyLanternRect.w + g_TimRow552D4.u + (u8)g_ShortyLanternRect.u - 1;
        p->tpage = g_TimRow552D4.tpage;
        p->v3 = p->v2 = (u8)g_ShortyLanternRect.h + g_TimRow552D4.v + (u8)g_ShortyLanternRect.v - 1;
        ph = g_ShortyLanternPhase[i];
        p0.vx = cx - 0x154;
        p0.vz = cz + (s16)i * 0x40;
        p0.vy = cy + (s16)((u32)(SIN(ph) * 5) >> 8) + 300 + (s16)i * -0x20;
        p1.vx = cx + 0x154;
        p2.vx = cx - 0x136;
        p3.vx = cx + 0x136;
        g_ShortyLanternPhase[i] = (ph + 0x280) & 0xFFF;
        p1.vy = p0.vy;
        p1.vz = p0.vz;
        p2.vy = cy;
        p2.vz = cz;
        p3.vy = cy;
        p3.vz = cz;
        otz = RotTransPers4(&p0, &p1, &p2, &p3, (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, (s32 *)&p->x3,
                            &dummy, &flag);
        if ((u32)(otz - 0x60) < 0x1000)
            ot_link(g_OrderingTable + (otz - 0x60) + 0x180, p);
    }
}

/* 801DD5F0: the heading from one point to another, 0x400 - ratan2(dz, dx) (4096 to the turn) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 27 words, 28 bytes shorter. */
s16 ShortyMover_Heading(SVECTOR *from, SVECTOR *to)
{
    return (s16)(0x400 - ratan2((s16)(to->vz - from->vz), (s16)(to->vx - from->vx)));
}

/* 801DD65C: rotate a block of a texture inside VRAM by |s| texel rows (mode 0) or columns (mode 1) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 84 words, 8 bytes shorter. */
void ShortyTex_Scroll2(TimRow *row, s32 x, s32 y, s32 w, s32 h, s32 s, s32 mode)
{
    RECT a, b;

    if (s < 0)
        s = -s;
    if (mode == 0) {
        x >>= 2;
        a.x = row->img_x + x;
        a.y = row->img_y + y;
        a.w = w >> 2;
        a.h = s;
        b.x = a.x;
        b.y = a.y + s;
        b.w = a.w;
        b.h = h;
        MoveImage(&a, row->img_x + x, row->img_y + y + h);
        MoveImage(&b, row->img_x + x, row->img_y + y);
    } else if (mode == 1) {
        a.x = row->img_x + x;
        a.y = row->img_y + y;
        a.w = s;
        a.h = h;
        b.x = a.x + s;
        b.y = a.y;
        b.w = w;
        b.h = h;
        MoveImage(&a, row->img_x + (w >> 2), row->img_y + y);
        MoveImage(&b, row->img_x + x, row->img_y + y);
    }
}

/* 801DD7AC: rotate four column blocks of a texture by a, b, c, d texel rows (the flowing signs) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 153 words, 36 bytes longer. */
void ShortyTex_Scroll4(TimRow *row, s32 x, s32 y, s32 w, s32 h, s16 a, s16 b, s16 c, s16 d)
{
    RECT r[8];
    s32 rem = w % 16;
    s16 bw, last;
    s16 x0, y0;

    last = rem ? (s16)(rem >> 2) : 0;
    x >>= 2;
    w >>= 4;
    bw = (s16)w;
    last = bw + last;
    x0 = row->img_x + (s16)x;
    y0 = row->img_y + (s16)y;
    r[0].x = x0;           r[0].y = y0;      r[0].w = bw;   r[0].h = a;
    r[1].x = x0;           r[1].y = y0 + a;  r[1].w = bw;   r[1].h = h;
    r[2].x = x0 + bw;      r[2].y = y0;      r[2].w = bw;   r[2].h = b;
    r[3].x = r[2].x;       r[3].y = y0 + b;  r[3].w = bw;   r[3].h = h;
    r[4].x = r[2].x + bw;  r[4].y = y0;      r[4].w = bw;   r[4].h = c;
    r[5].x = r[4].x;       r[5].y = y0 + c;  r[5].w = bw;   r[5].h = h;
    r[6].x = r[4].x + bw;  r[6].y = y0;      r[6].w = last; r[6].h = d;
    r[7].x = r[6].x;       r[7].y = y0 + d;  r[7].w = last; r[7].h = h;
    MoveImage(&r[0], row->img_x + x, row->img_y + y + h);
    MoveImage(&r[1], row->img_x + x, row->img_y + y);
    MoveImage(&r[2], row->img_x + x + w, row->img_y + y + h);
    MoveImage(&r[3], row->img_x + x + w, row->img_y + y);
    MoveImage(&r[4], row->img_x + x + w * 2, row->img_y + y + h);
    MoveImage(&r[5], row->img_x + x + w * 2, row->img_y + y);
    MoveImage(&r[6], row->img_x + x + w * 3, row->img_y + y + h);
    MoveImage(&r[7], row->img_x + x + w * 3, row->img_y + y);
}

/* 801DD9EC: the two sign quads' corners, locator 20's vertices 5..8 and 7..10 (model units, no >> 2) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 86 words, 144 bytes shorter. */
void ShortyFx_InitSigns(void)
{
    SVECTOR *v = LOC20;
    ShortySign *s = g_ShortySigns;
    s32 i;

    for (i = 0; i < 2; i = (s16)(i + 1), s++) {
        SVECTOR *q = &v[5 + 2 * i];
        s->pt[0].vx = q[0].vx; s->pt[0].vy = q[0].vy; s->pt[0].vz = q[0].vz;
        s->pt[1].vx = q[1].vx; s->pt[1].vy = q[1].vy; s->pt[1].vz = q[1].vz;
        s->pt[2].vx = q[2].vx; s->pt[2].vy = q[2].vy; s->pt[2].vz = q[2].vz;
        s->pt[3].vx = q[3].vx; s->pt[3].vy = q[3].vy;
        s->pt[3].vz = q[3].vz;
    }
}

/* 801DDB44: the two sign quads (texture upside down: v0 at the rectangle's bottom), OT bias 0x200 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 133 words, 12 bytes longer. */
void ShortyFx_SignQuads(void)
{
    ShortySign *s = g_ShortySigns;
    s32 dummy, flag;
    s32 i;

    for (i = 0; i < 2; i = (s16)(i + 1), s++) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        s32 otz;

        s->prim = p;
        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        s->prim->r0 = 0x82;
        s->prim->g0 = 0x82;
        s->prim->b0 = 0xBE;
        p = s->prim;
        p->u2 = p->u0 = g_TimRow55274.u + (u8)g_ShortySignRect.u;
        p = s->prim;
        p->v1 = p->v0 = (u8)g_ShortySignRect.h + g_TimRow55274.v + (u8)g_ShortySignRect.v - 3;
        s->prim->clut = g_TimRow55274.clut + 0xC0;
        p = s->prim;
        p->u3 = p->u1 = (u8)g_ShortySignRect.w + g_TimRow55274.u + (u8)g_ShortySignRect.u - 1;
        s->prim->tpage = g_TimRow55274.tpage;
        p = s->prim;
        p->v3 = p->v2 = g_TimRow55274.v + (u8)g_ShortySignRect.v;
        p = s->prim;
        otz = RotTransPers4(&s->pt[0], &s->pt[1], &s->pt[2], &s->pt[3], (s32 *)&p->x0, (s32 *)&p->x1,
                            (s32 *)&p->x2, (s32 *)&p->x3, &dummy, &flag);
        if ((u32)(otz - 0x60) < 0x1000)
            ot_link(g_OrderingTable + (otz - 0x60) + 0x200, s->prim);
    }
}

/* 801DDD4C: one step of the platform: move, carry root object 0 (x, z) and turn node 0 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 37 of 38 words, same size. */
void ShortyMover_StepPlatform(void)
{
    StageRecordHead *st;
    StageNode *n;

    ShortyMover_Step(&g_ShortyPlatform);
    st = g_StageObject;
    st->object[0].t[0] = g_ShortyPlatform.x;
    st->object[0].t[2] = g_ShortyPlatform.z;
    n = &st->node[0];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(g_ShortyPlatform.heading, n->local);
    if (g_ShortyFeverBoost == 1)
        g_ShortyPlatform.speed = 12;
}

/* 801DDDE4: the platform at locator 20's vertex 11, facing waypoint 0 (vertex 12) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 80 words, 40 bytes shorter. */
void ShortyMover_InitPlatform(ShortyMover *m)
{
    StageRecordHead *st = g_StageObject;
    SVECTOR *v;
    SVECTOR t;
    u16 c;
    s32 y;

    m->speed = 7;
    m->turn = 0;
    m->pad0e = 0;
    m->waypoint = 0;
    v = st->node[20].mesh->v;
    c = v[11].vx;
    st->object[0].t[0] = (s16)c >> 2;
    m->x = (s16)c >> 2;
    y = (v[11].vy >> 2) + 0x1E;
    st->object[0].t[1] = y;
    m->y = y;
    c = v[11].vz;
    st->object[0].t[2] = (s16)c >> 2;
    m->z = (s16)c >> 2;
    t.vx = v[12].vx >> 2;
    t.vy = v[12].vy >> 2;
    t.vz = v[12].vz >> 2;
    m->heading = ShortyMover_Heading((SVECTOR *)m, &t) & 0xFFF;
    {
        StageNode *n = &g_StageObject->node[0];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixY(m->heading, n->local);
    }
}

/* 801DDF24 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 16 words, 8 bytes longer. */
void ShortyFx_InitFireflies(void)
{
    g_ShortyLiftTilt = 0;
    g_ShortyLiftPhase = 0;
    g_ShortyLiftDelay = 0x6E;
    g_ShortyLiftState = 0;
    ShortyFx_ResetFireflies();
}

/* 801DDF5C: the lift: its path, the Fever lamp sequence (state 0 wait + sparks, 1 rise + sparks, 2 bob), the lamp
 * nodes' draw flags, its matrix (root object 1, node 1) and the swaying lamp nodes 3, 4, 5 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 26 of 285 words, 68 bytes shorter. */
void ShortyLift_Update(void)
{
    StageRecordHead *st;
    StageNode *n;
    s32 k;

    if (g_ShortyPlatform.waypoint == 1)
        g_ShortyPlatformMoving = 1;
    if (g_ShortyPlatformMoving == 1)
        ShortyMover_Step(&g_ShortyLift);
    st = g_StageObject;
    if (g_ShortyFeverBoost == 1)
        g_ShortyLift.speed = g_ShortyPlatform.speed;
    if (g_ShortyFeverLift == 1) {
        if (g_ShortyLiftState == 1) {
            st->ot_bias[1] = st->ot_bias[0];
            st->ot_bias[2] = st->ot_bias[0];
            st->ot_bias[3] = st->ot_bias[0];
            st->ot_bias[4] = st->ot_bias[0];
            g_ShortyLiftToggle = (g_ShortyLiftToggle + 1) & 1;
            st->ot_bias[5] = st->ot_bias[0];
            if (g_ShortyLiftToggle == 0)
                for (k = 0; k < 2; k++)
                    ShortyFx_SpawnFirefly();
            st = g_StageObject;
            g_ShortyLift.y += 3;
            if (g_ShortyLift.y > 0x1E) {
                st->ot_bias[1] = 0x180;
                st->ot_bias[2] = 0x180;
                st->ot_bias[3] = 0x180;
                st->ot_bias[4] = 0x180;
                st->ot_bias[5] = 0x180;
                g_ShortyLift.y = 0x1E;
                g_ShortyLiftState = 2;
            }
        } else if (g_ShortyLiftState < 2) {
            if (g_ShortyLiftState == 0) {
                s16 d;
                g_ShortyLiftToggle = (g_ShortyLiftToggle + 1) & 1;
                if (g_ShortyLiftToggle == 0)
                    for (k = 0; k < 2; k++)
                        ShortyFx_SpawnFirefly();
                d = g_ShortyLiftDelay - (u16)g_FrameStep;
                g_ShortyLiftDelay = d;
                if (d < 1)
                    g_ShortyLiftState = 1;
            }
        } else if (g_ShortyLiftState == 2) {
            ShortyFx_LiftBob(g_StageObject);
        }
    }
    ShortyFx_DrawFireflies();
    if (g_ShortyFeverLift == 0) {
        g_StageObject->draw[1] = 0;
        g_StageObject->draw[2] = 0;
        g_StageObject->draw[3] = 0;
        g_StageObject->draw[4] = 0;
        g_StageObject->draw[5] = 0;
    }
    if (g_ShortyLiftState > 0) {
        g_StageObject->draw[1] = 1;
        g_StageObject->draw[2] = 1;
        g_StageObject->draw[3] = 1;
        g_StageObject->draw[4] = 1;
        g_StageObject->draw[5] = 1;
    }
    st = g_StageObject;
    st->object[1].t[0] = g_ShortyLift.x;
    st->object[1].t[1] = g_ShortyLift.y;
    st->object[1].t[2] = g_ShortyLift.z;
    n = &st->node[1];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(g_ShortyLift.heading, n->local);
    n = &g_StageObject->node[5];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyLampSway, n->local);
    n = &g_StageObject->node[4];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyLampSway, n->local);
    n = &g_StageObject->node[3];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyLampSway, n->local);
    g_ShortyLampSway = -g_ShortyLampSway;
}

/* 801DE3D0 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 19 words, same size. */
void ShortyFx_ResetFireflies(void)
{
    ShortyFirefly *f = g_ShortyFireflies;
    s32 i;

    for (i = 0; i < 30; i = (s16)(i + 1), f++) {
        f->pos.vx = 0;
        f->pos.vy = 0;
        f->pos.vz = 0;
        f->scale = 0;
        f->active = 0;
        f->alpha = 0x80;
    }
}

/* 801DE41C: start one free firefly within +-256 units (x, z) of node 2, 70..197 units up */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 62 words, 4 bytes shorter. */
void ShortyFx_SpawnFirefly(void)
{
    ShortyFirefly *f = g_ShortyFireflies;
    StageNode *n = g_StageObject->node;
    s32 i;

    for (i = 0; i < 30; i = (s16)(i + 1), f++) {
        if (f->active == 0) {
            f->pos.vx = (s16)n[2].world.t[0] - 0x100 + rand() % 0x200;
            f->pos.vy = (rand() & 0x7F) + 0x46;
            f->pos.vz = (s16)n[2].world.t[2] - 0x100 + rand() % 0x200;
            f->scale = 0x78;
            f->active = 1;
            f->alpha = 0x80;
            return;
        }
    }
}

/* 801DE514: the fireflies rise 5 units a frame, grow and fade by 6 (additive sprites, OT entry 0x100) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 85 words, 12 bytes longer. */
void ShortyFx_DrawFireflies(void)
{
    ShortyFirefly *f = g_ShortyFireflies;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 30; i++, f++) {
        if (f->active == 1) {
            s16 a = f->alpha - 6;
            u8 c;

            f->alpha = a;
            f->scale++;
            f->pos.vy += 5;
            if (a < 1) {
                f->alpha = 0;
                f->active = 0;
            }
            c = (u8)f->alpha;
            Sprite3D_DrawFT4(c, c, c, &f->pos, g_TimRow55FCC.u + (u8)g_ShortyFireflyRect.u,
                             g_TimRow55FCC.v + (u8)g_ShortyFireflyRect.v, g_TimRow56060.clut + 0x2C0,
                             g_ShortyFireflyRect.w, g_ShortyFireflyRect.h, g_TimRow55FCC.tpage, f->scale, 2,
                             g_OrderingTable + 0x100);
        }
    }
}

/* 801DE65C: the lit lamps bob: node 2 tilts by 25/512 cos(phase) - 0x5A, phase += 20 g_FrameStep */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 22 of 48 words, same size. */
void ShortyFx_LiftBob(StageRecordHead *st)
{
    u32 a = g_ShortyLiftPhase;
    s16 next = a + g_FrameStep * 0x14;
    StageNode *n;

    g_ShortyLiftPhase = next;
    g_ShortyLiftTilt = (s16)(COS(a) * 0x19 >> 9) - 0x5A;
    if (next > 0x1000)
        g_ShortyLiftPhase = 0;
    n = &st->node[2];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyLiftTilt, n->local);
}

/* 801DE71C: the lift at locator 20's vertex 11, height -300, facing waypoint 0; lamp nodes hidden */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 27 of 99 words, 32 bytes shorter. */
void ShortyMover_InitLift(ShortyMover *m)
{
    s16 speed = g_ShortyPlatform.speed;
    StageRecordHead *st = g_StageObject;
    SVECTOR *v;
    SVECTOR t;
    u16 c;

    m->turn = 0;
    m->pad0e = 0;
    m->waypoint = 0;
    m->speed = speed;
    v = st->node[20].mesh->v;
    c = v[11].vx;
    st->object[1].t[0] = (s16)c >> 2;
    m->x = (s16)c >> 2;
    st->object[1].t[1] = -300;
    m->y = -300;
    c = v[11].vz;
    st->object[1].t[2] = (s16)c >> 2;
    m->z = (s16)c >> 2;
    t.vx = v[12].vx >> 2;
    t.vy = v[12].vy >> 2;
    t.vz = v[12].vz >> 2;
    m->heading = ShortyMover_Heading((SVECTOR *)m, &t);
    {
        StageNode *n = &g_StageObject->node[1];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixY(m->heading, n->local);
    }
    g_StageObject->draw[1] = 0;
    g_StageObject->draw[2] = 0;
    g_StageObject->draw[3] = 0;
    g_StageObject->draw[4] = 0;
    g_StageObject->draw[5] = 0;
}

/* 801DE8A8 (entry: loads g_StageObject, then 801DE8B0): one step along the waypoint path (see the top comment) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 132 words, 520 bytes longer. */
void ShortyMover_Step(ShortyMover *m)
{
    SVECTOR cur, wp, next, mid;
    SVECTOR *v = LOC20;
    s32 i = m->waypoint;
    s32 d;

    cur.vx = m->x;
    cur.vy = m->y;
    cur.vz = m->z;
    wp.vx = v[12 + i].vx >> 2;
    wp.vy = v[12 + i].vy >> 2;
    wp.vz = v[12 + i].vz >> 2;
    if (i < 17) {
        next.vx = v[13 + i].vx >> 2;
        next.vy = v[13 + i].vy >> 2;
        next.vz = v[13 + i].vz >> 2;
    } else if (i == 17) {
        next.vx = v[12].vx >> 2;
        next.vy = v[12].vy >> 2;
        next.vz = v[12].vz >> 2;
    }                                   /* waypoint > 17 never happens: retail would read stale stack words */
    if (Stepper(cur.vx, cur.vz, wp.vx, wp.vz, &m->x, (s16)(m->speed * (s16)g_FrameStep)) == 1)
        m->waypoint++;
    if (m->waypoint == 18) {
        m->waypoint = 0;
        m->heading -= 0x1000;
    }
    mid.vx = (wp.vx + next.vx) >> 1;
    mid.vy = (wp.vy + next.vy) >> 1;
    mid.vz = (wp.vz + next.vz) >> 1;
    d = (ShortyMover_Heading(&cur, &mid) - m->heading) >> 5;
    m->turn = d;
    if (d < 0)
        m->turn = (d << 27) >> 27;
    m->heading += m->turn;
}
