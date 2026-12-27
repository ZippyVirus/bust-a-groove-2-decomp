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
extern u16 g_ShortyLanternPhase[3];     /* 801E41C0 (data) */
extern s8  g_ShortyLampSway;            /* 801E41C6 (data): a signed byte, +-sway angle, flipped each frame */
extern u16 g_ShortyLiftToggle;          /* 801E437C (data) */

extern s8  g_ShortyFeverBoost;          /* 801E6643 */
extern u8  g_ShortyFeverLift;           /* 801E6644 */
extern u8  g_ShortyPlatformMoving;      /* 801E6645 */
typedef struct { s16 pad[2]; s16 tilt, phase, delay, state; } ShortyLiftLamp;    /* the lit lamps of the lift */
extern ShortyLiftLamp g_ShortyLiftLamp; /* 801E5BE4 */

s32 Stepper(s16 x, s16 y, s16 tx, s16 ty, s16 *out, s16 n);  /* 801DEB10 */
s16 ShortyMover_Heading(SVECTOR *from, SVECTOR *to);        /* 801DD5F0 */
void ShortyMover_Step(ShortyMover *m);                      /* 801DE8A8 */
void ShortyTex_Scroll4(TimSprite *row, s32 x, s32 y, s32 w, s32 h, s32 a, s32 b, s32 c, s32 d);   /* 801DD7AC */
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
    ShortyTex_Scroll4(&g_StageSheets[1], 0x78, 0, 0x40, 0x3E, 1, 2, 1, 2);
    ShortyFx_SignQuads();
    ShortyFx_Lanterns();
}

/* 801DD110: three swinging lantern quads between locator 20's vertices 9 and 10, semi-transparent, OT bias 0x180 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 188 words, 4 bytes shorter. */
void ShortyFx_Lanterns(void)
{
    SVECTOR base, p[4];
    s32 dummy, flag;
    StageMesh *m = g_StageObject->node[20].mesh;
    POLY_FT4 *f;
    s32 otz;
    s16 i;

    base.vx = (m->v[9].vx + m->v[10].vx) >> 1;
    base.vy = m->v[9].vy + 0x1E;
    base.vz = m->v[9].vz + 0x1E;
    for (i = 0; i < 3; i++) {
        f = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(f);
        SetSemiTrans(f, 1);
        f->r0 = 0x96;
        f->g0 = 0x96;
        f->b0 = 0xAA;
        f->u0 = f->u2 = g_StageSheets[3].u + g_ShortyRects[27].u;
        f->v0 = f->v1 = g_StageSheets[3].v + g_ShortyRects[27].v;
        f->clut = g_StageSheets[3].clut + 0x180;
        f->u1 = f->u3 = g_StageSheets[3].u + g_ShortyRects[27].u + g_ShortyRects[27].w - 1;
        f->tpage = g_StageSheets[3].tpage;
        f->v2 = f->v3 = g_StageSheets[3].v + g_ShortyRects[27].v + g_ShortyRects[27].h - 1;
        p[0].vx = base.vx - 0x154;
        p[0].vy = (SIN(g_ShortyLanternPhase[i]) * 5 >> 8) + (base.vy + 300) - i * 0x20;
        p[0].vz = base.vz + i * 0x40;
        p[1].vx = base.vx + 0x154;
        p[1].vy = p[0].vy;
        p[1].vz = p[0].vz;
        p[2].vx = base.vx - 0x136;
        p[2].vy = base.vy;
        p[2].vz = base.vz;
        p[3].vx = base.vx + 0x136;
        p[3].vy = base.vy;
        p[3].vz = base.vz;
        g_ShortyLanternPhase[i] = (g_ShortyLanternPhase[i] + 0x280) & 0xFFF;
        otz = RotTransPers4(&p[0], &p[1], &p[2], &p[3], (s32 *)&f->x0, (s32 *)&f->x1, (s32 *)&f->x2, (s32 *)&f->x3, &dummy, &flag);
        otz -= 0x60;
        if (otz >= 0 && otz < 0x1000)
            addPrim(&g_OrderingTable[otz + 0x180], f);
    }
}

/* 801DD5F0: the heading from one point to another, 0x400 - ratan2(dz, dx) (4096 to the turn) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 27 words, 28 bytes shorter. */
s16 ShortyMover_Heading(SVECTOR *from, SVECTOR *to)
{
    SVECTOR d;

    d.vx = to->vx - from->vx;
    d.vy = to->vy - from->vy;
    d.vz = to->vz - from->vz;
    return -ratan2(d.vz, d.vx) + 0x400;
}

/* 801DD65C: rotate a block of a texture inside VRAM by |s| texel rows (mode 0) or columns (mode 1) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 84 words, 8 bytes shorter. */
void ShortyTex_Scroll2(TimSprite *row, s32 x, s32 y, s32 w, s32 h, s32 s, s32 mode)
{
    RECT a, b;

    if (s < 0)
        s = -s;
    switch (mode) {
    case 0:
        a.x = row->pixel_rect.x + (x >> 2);
        a.y = row->pixel_rect.y + y;
        a.w = w >> 2;
        a.h = s;
        b.x = a.x;
        b.y = a.y + s;
        b.w = a.w;
        b.h = h;
        MoveImage(&a, row->pixel_rect.x + (x >> 2), row->pixel_rect.y + y + h);
        MoveImage(&b, row->pixel_rect.x + (x >> 2), row->pixel_rect.y + y);
        break;
    case 1:
        a.x = row->pixel_rect.x + x;
        a.y = row->pixel_rect.y + y;
        a.w = s;
        a.h = h;
        b.x = a.x + s;
        b.y = a.y;
        b.w = w;
        b.h = h;
        MoveImage(&a, row->pixel_rect.x + (w >> 2), row->pixel_rect.y + y);
        MoveImage(&b, row->pixel_rect.x + x, row->pixel_rect.y + y);
        break;
    }
}

/* 801DD7AC: rotate four column blocks of a texture by a, b, c, d texel rows (the flowing signs) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 153 words, 36 bytes longer. */
void ShortyTex_Scroll4(TimSprite *row, s32 x, s32 y, s32 w, s32 h, s32 a, s32 b, s32 c, s32 d)
{
    RECT r[8];
    s32 rem, bw;

    rem = w % 16;
    if (rem != 0)
        rem >>= 2;
    x >>= 2;
    bw = w >> 4;
    r[0].x = row->pixel_rect.x + x;
    r[0].y = row->pixel_rect.y + y;
    r[0].w = bw;
    r[0].h = a;
    r[1].x = row->pixel_rect.x + x;
    r[1].y = row->pixel_rect.y + y + a;
    r[1].w = bw;
    r[1].h = h;
    r[2].x = row->pixel_rect.x + x + bw;
    r[2].y = row->pixel_rect.y + y;
    r[2].w = bw;
    r[2].h = b;
    r[3].x = row->pixel_rect.x + x + bw;
    r[3].y = row->pixel_rect.y + y + b;
    r[3].w = bw;
    r[3].h = h;
    r[4].x = row->pixel_rect.x + x + bw + bw;
    r[4].y = row->pixel_rect.y + y;
    r[4].w = bw;
    r[4].h = c;
    r[5].x = row->pixel_rect.x + x + bw + bw;
    r[5].y = row->pixel_rect.y + y + c;
    r[5].w = bw;
    r[5].h = h;
    r[6].x = row->pixel_rect.x + x + bw + bw + bw;
    r[6].y = row->pixel_rect.y + y;
    r[6].w = bw + rem;
    r[6].h = d;
    r[7].x = row->pixel_rect.x + x + bw + bw + bw;
    r[7].y = row->pixel_rect.y + y + d;
    r[7].w = bw + rem;
    r[7].h = h;
    MoveImage(&r[0], row->pixel_rect.x + x, row->pixel_rect.y + y + h);
    MoveImage(&r[1], row->pixel_rect.x + x, row->pixel_rect.y + y);
    MoveImage(&r[2], row->pixel_rect.x + x + bw, row->pixel_rect.y + y + h);
    MoveImage(&r[3], row->pixel_rect.x + x + bw, row->pixel_rect.y + y);
    MoveImage(&r[4], row->pixel_rect.x + x + bw + bw, row->pixel_rect.y + y + h);
    MoveImage(&r[5], row->pixel_rect.x + x + bw + bw, row->pixel_rect.y + y);
    MoveImage(&r[6], row->pixel_rect.x + x + bw + bw + bw, row->pixel_rect.y + y + h);
    MoveImage(&r[7], row->pixel_rect.x + x + bw + bw + bw, row->pixel_rect.y + y);
}

/* 801DD9EC: the two sign quads' corners, locator 20's vertices 5..8 and 7..10 (model units, no >> 2) */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 86 words, 144 bytes shorter. */
void ShortyFx_InitSigns(void)
{
    ShortySign *s = g_ShortySigns;
    StageMesh *m = g_StageObject->node[20].mesh;
    s16 i;

    for (i = 0; i < 2; i++) {
        s->pt[0].vx = m->v[i * 2 + 5].vx;
        s->pt[0].vy = m->v[i * 2 + 5].vy;
        s->pt[0].vz = m->v[i * 2 + 5].vz;
        s->pt[1].vx = m->v[i * 2 + 6].vx;
        s->pt[1].vy = m->v[i * 2 + 6].vy;
        s->pt[1].vz = m->v[i * 2 + 6].vz;
        s->pt[2].vx = m->v[i * 2 + 7].vx;
        s->pt[2].vy = m->v[i * 2 + 7].vy;
        s->pt[2].vz = m->v[i * 2 + 7].vz;
        s->pt[3].vx = m->v[i * 2 + 8].vx;
        s->pt[3].vy = m->v[i * 2 + 8].vy;
        s->pt[3].vz = m->v[i * 2 + 8].vz;
        s++;
    }
}

/* 801DDB44: the two sign quads (texture upside down: v0 at the rectangle's bottom), OT bias 0x200 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 133 words, 12 bytes longer. */
void ShortyFx_SignQuads(void)
{
    ShortySign *s = g_ShortySigns;
    s32 dummy, flag;
    s32 otz;
    s16 i;

    for (i = 0; i < 2; i++) {
        s->prim = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(s->prim);
        s->prim->r0 = 0x82;
        s->prim->g0 = 0x82;
        s->prim->b0 = 0xBE;
        s->prim->u0 = s->prim->u2 = g_StageSheets[1].u + g_ShortyRects[5].u;
        s->prim->v0 = s->prim->v1 = g_StageSheets[1].v + g_ShortyRects[5].v + g_ShortyRects[5].h - 3;
        s->prim->clut = g_StageSheets[1].clut + 0xC0;
        s->prim->u1 = s->prim->u3 = g_StageSheets[1].u + g_ShortyRects[5].u + g_ShortyRects[5].w - 1;
        s->prim->tpage = g_StageSheets[1].tpage;
        s->prim->v2 = s->prim->v3 = g_StageSheets[1].v + g_ShortyRects[5].v;
        otz = RotTransPers4(&s->pt[0], &s->pt[1], &s->pt[2], &s->pt[3], (s32 *)&s->prim->x0, (s32 *)&s->prim->x1,
                            (s32 *)&s->prim->x2, (s32 *)&s->prim->x3, &dummy, &flag);
        otz -= 0x60;
        if (otz >= 0 && otz < 0x1000)
            addPrim(&g_OrderingTable[otz + 0x200], s->prim);
        s++;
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
    StageMesh *mesh;
    StageNode *n;
    SVECTOR t;

    m->speed = 7;
    m->turn = 0;
    m->pad0e = 0;
    m->waypoint = 0;
    mesh = st->node[20].mesh;
    m->x = st->object[0].t[0] = mesh->v[11].vx >> 2;
    m->y = st->object[0].t[1] = (mesh->v[11].vy >> 2) + 0x1E;
    m->z = st->object[0].t[2] = mesh->v[11].vz >> 2;
    t.vx = mesh->v[12].vx >> 2;
    t.vy = mesh->v[12].vy >> 2;
    t.vz = mesh->v[12].vz >> 2;
    m->heading = ShortyMover_Heading((SVECTOR *)m, &t) & 0xFFF;
    n = &g_StageObject->node[0];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(m->heading, n->local);
}

/* 801DDF24 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 16 words, 8 bytes longer. */
void ShortyFx_InitFireflies(StageRecordHead *stage)      /* unused: retail's caller passes it */
{
    g_ShortyLiftLamp.tilt = 0;
    g_ShortyLiftLamp.phase = 0;
    g_ShortyLiftLamp.delay = 0x6E;
    g_ShortyLiftLamp.state = 0;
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
        if (g_ShortyLiftLamp.state == 1) {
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
                g_ShortyLiftLamp.state = 2;
            }
        } else if (g_ShortyLiftLamp.state < 2) {
            if (g_ShortyLiftLamp.state == 0) {
                s16 d;
                g_ShortyLiftToggle = (g_ShortyLiftToggle + 1) & 1;
                if (g_ShortyLiftToggle == 0)
                    for (k = 0; k < 2; k++)
                        ShortyFx_SpawnFirefly();
                d = g_ShortyLiftLamp.delay - (u16)g_FrameStep;
                g_ShortyLiftLamp.delay = d;
                if (d < 1)
                    g_ShortyLiftLamp.state = 1;
            }
        } else if (g_ShortyLiftLamp.state == 2) {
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
    if (g_ShortyLiftLamp.state > 0) {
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
    s16 i;

    for (i = 0; i < 30; i++) {
        f->pos.vx = 0;
        f->pos.vy = 0;
        f->pos.vz = 0;
        f->scale = 0;
        f->active = 0;
        f->alpha = 0x80;
        f++;
    }
}

/* 801DE41C: start one free firefly within +-256 units (x, z) of node 2, 70..197 units up */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 62 words, 4 bytes shorter. */
void ShortyFx_SpawnFirefly(void)
{
    ShortyFirefly *f = g_ShortyFireflies;
    StageNode *n = &g_StageObject->node[2];
    s16 i;

    for (i = 0; i < 30; i++) {
        if (f->active == 0) {
            f->pos.vx = n->world.t[0] + (rand() % 0x200 - 0x100);
            f->pos.vy = (rand() & 0x7F) + 0x46;
            f->pos.vz = n->world.t[2] + (rand() % 0x200 - 0x100);
            f->scale = 0x78;
            f->active = 1;
            f->alpha = 0x80;
            return;
        }
        f++;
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
    for (i = 0; i < 30; i++) {
        if (f->active == 1) {
            f->alpha -= 6;
            f->scale++;
            f->pos.vy += 5;
            if (f->alpha < 1) {
                f->alpha = 0;
                f->active = 0;
            }
            Sprite3D_DrawFT4(f->alpha, f->alpha, f->alpha, &f->pos, g_EffectSheets[0].u + (u8)g_ShortyFxRects[10].u,
                             g_EffectSheets[0].v + (u8)g_ShortyFxRects[10].v, g_EffectSheets[3].clut + 0x2C0,
                             g_ShortyFxRects[10].w, g_ShortyFxRects[10].h, g_EffectSheets[0].tpage, f->scale, 2,
                             g_OrderingTable + 0x100);
        }
        f++;
    }
}

/* 801DE65C: the lit lamps bob: node 2 tilts by 25/512 cos(phase) - 0x5A, phase += 20 g_FrameStep */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 22 of 48 words, same size. */
void ShortyFx_LiftBob(StageRecordHead *st)
{
    StageNode *n;

    g_ShortyLiftLamp.tilt = (COS(g_ShortyLiftLamp.phase) * 0x19 >> 9) - 0x5A;
    g_ShortyLiftLamp.phase += g_FrameStep * 0x14;
    if (g_ShortyLiftLamp.phase > 0x1000)
        g_ShortyLiftLamp.phase = 0;
    n = &st->node[2];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixX(g_ShortyLiftLamp.tilt, n->local);
}

/* 801DE71C: the lift at locator 20's vertex 11, height -300, facing waypoint 0; lamp nodes hidden */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 27 of 99 words, 32 bytes shorter. */
void ShortyMover_InitLift(ShortyMover *m)
{
    u16 speed = g_ShortyPlatform.speed;
    StageRecordHead *st = g_StageObject;
    StageMesh *mesh;
    StageNode *n;
    SVECTOR t;

    m->speed = speed;
    m->turn = 0;
    m->pad0e = 0;
    m->waypoint = 0;
    mesh = st->node[20].mesh;
    m->x = st->object[1].t[0] = mesh->v[11].vx >> 2;
    m->y = st->object[1].t[1] = -300;
    m->z = st->object[1].t[2] = mesh->v[11].vz >> 2;
    t.vx = mesh->v[12].vx >> 2;
    t.vy = mesh->v[12].vy >> 2;
    t.vz = mesh->v[12].vz >> 2;
    m->heading = ShortyMover_Heading((SVECTOR *)m, &t);
    n = &g_StageObject->node[1];
    Node_RotMatrix(&n->rot, n->local);
    RotMatrixY(m->heading, n->local);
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
    s32 d;
    s32 h;
    StageMesh *mesh = g_StageObject->node[20].mesh;

    cur.vx = m->x;
    cur.vy = m->y;
    cur.vz = m->z;
    wp.vx = mesh->v[m->waypoint + 12].vx >> 2;
    wp.vy = mesh->v[m->waypoint + 12].vy >> 2;
    wp.vz = mesh->v[m->waypoint + 12].vz >> 2;
    if (m->waypoint < 17) {
        next.vx = mesh->v[m->waypoint + 13].vx >> 2;
        next.vy = mesh->v[m->waypoint + 13].vy >> 2;
        next.vz = mesh->v[m->waypoint + 13].vz >> 2;
    } else if (m->waypoint == 17) {
        next.vx = mesh->v[12].vx >> 2;
        next.vy = mesh->v[12].vy >> 2;
        next.vz = mesh->v[12].vz >> 2;
    }                                   /* waypoint > 17 never happens: retail would read stale stack words */
    if (Stepper(cur.vx, cur.vz, wp.vx, wp.vz, &m->x, m->speed * g_FrameStep) == 1)
        m->waypoint++;
    if (m->waypoint == 18) {
        m->waypoint = 0;
        m->heading -= 0x1000;
    }
    mid.vx = (wp.vx + next.vx) >> 1;
    mid.vy = (wp.vy + next.vy) >> 1;
    mid.vz = (wp.vz + next.vz) >> 1;
    h = ShortyMover_Heading(&cur, &mid);
    d = ((s16)h - m->heading) >> 5;
    m->turn = d;
    if (d < 0)
        m->turn = (d << 27) >> 27;
    m->heading += m->turn;
}
