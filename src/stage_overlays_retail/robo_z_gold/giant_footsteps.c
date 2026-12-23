/*
 * giant_footsteps.c -- the footsteps of the full-size dancer on Robo-Z Gold's stage (stage kind 11; BUST2.BIN entry
 * 241 item 0: DBI_ body 0xB414 bytes at 801DB1B8, body sha1 9dbf7b82..79aa).
 * RETAIL RECONSTRUCTION, written for PsyQ CC1PSX 2.95.2 -O2 -G0.
 *
 * Each frame GiantFootsteps_Update looks at the two foot nodes of the giant. A foot below y 0x1B8 stands on the
 * ground (y grows downwards in screen terms, the giant's base is at -0x1B8 in stage space):
 *   - it sends the stomp events 0x85D / 0x85E to the actor, at most three frames in a row;
 *   - every 4th frame it starts one dust ring, a truncated cone of 8 textured quads.
 * A ring lives 0x800 / (32 * g_FrameStep) frames: 32 frames at 30 fps. Two planted feet therefore start 2 rings
 * every 4 frames and would keep 16 alive; the pool holds 15, so it is full most of the time.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { s16 x, y; } DVECTOR;
typedef struct { unsigned addr : 24; unsigned len : 8; } P_TAG;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    DVECTOR xy0; u8 u0, v0; u16 clut;
    DVECTOR xy1; u8 u1, v1; u16 tpage;
    DVECTOR xy2; u8 u2, v2; u16 pad1;
    DVECTOR xy3; u8 u3, v3; u16 pad2;
} POLY_FT4;

typedef struct {
    u8 pad00[0x2C];
    MATRIX world;                   /* +0x2C, translation at +0x40 */
    u8 pad4c[0x64];
} ActorNode;                        /* 0xB0 */

typedef struct {
    u8 shown[3];                    /* +0x00 all three are 1 while the dancer is drawn */
    u8 pad03[0x25];
    ActorNode *node;                /* +0x28 */
    u8 pad2c[0x7E0];
    u8 foot[2];                     /* +0x80C node index of each foot */
} Actor;

typedef struct { Actor *actor, *companion; } ActorSlot;

typedef struct {
    u8 pad00[0xE];
    u8 u, v;                        /* +0x0E texture origin in its page */
    u8 pad10[4];
    u16 clut, tpage;                /* +0x14 */
} StageTexture;

typedef struct {
    SVECTOR centre;                 /* +0x00 */
    SVECTOR top[8];                 /* +0x08 the raised rim */
    SVECTOR base[8];                /* +0x48 the rim on the ground */
    s16 angle;                      /* +0x88 */
    s16 age;                        /* +0x8A 0..0x7FF, half a sine wave */
    s16 unused8c;                   /* +0x8C written, never read here */
    s16 rise;                       /* +0x8E greatest height of the raised rim */
    s16 height;                     /* +0x90 */
    s16 radius;                     /* +0x92 of the raised rim; grows in the second half of the life */
    s16 growth;                     /* +0x94 */
    u8 shade;                       /* +0x96 */
    u8 active;                      /* +0x97 */
    s16 two_sided;                  /* +0x98 */
    s16 pad9a;
} DustRing;                         /* 0x9C */

#define DUST_RINGS 15
#define GROUND_Y   0x1B8

extern s16 g_GameType;              /* 8005E6A4 */
extern s8 g_StageCut;               /* 8005FC07 */
extern ActorSlot g_Actors[2];       /* 80060E30 */
extern s8 g_Stage11Side;            /* 801EA08C the side that is full size */
extern s16 g_StompFramesA;          /* 801E6812 */
extern s16 g_StompFramesB;          /* 801E6814 */
extern s16 g_DustTick;              /* 801E6816 */
extern DustRing g_DustRings[DUST_RINGS]; /* 801E972C */
extern s16 g_SinTable[];            /* 8004F800 */
extern s32 g_FrameStep;             /* 8006EE8C */
extern u32 *g_OrderingTable;        /* 8006EE88 */
extern MATRIX g_CameraView;         /* 8005E4D0 */
extern POLY_FT4 *g_PrimNext;        /* 80052E10 */
extern StageTexture g_DustTexture;  /* 80055E44 */

int rand(void);                                                         /* 8004B5DC */
void Actor_SendEvent(Actor *actor, int event);                          /* 80030600 */
void SetRotMatrix(MATRIX *m);                                           /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                         /* 80045FDC */
void PointList_Project(SVECTOR *v, DVECTOR *xy, s32 *z, int count);     /* 8001F278 */
void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out);                  /* 80047B4C */
void SetPolyFT4(POLY_FT4 *p);                                           /* 8004AE6C */
void SetSemiTrans(void *p, int on);                                     /* 8004AD9C */

void DustRing_Spawn(SVECTOR *at, u8 where);                             /* 801E57F0 */
void DustRings_Update(void);                                            /* 801E5AE8 */
void DustRing_Draw(DustRing *ring, u32 *ot);                            /* 801E5C7C */

void GiantFootsteps_Update(void)                                        /* 801E5570 */
{
    Actor *actor;
    ActorNode *foot_a, *foot_b;
    SVECTOR at;

    if (g_GameType != 3) {
        if (g_Stage11Side == 1)
            actor = g_Actors[1].actor;
        else
            actor = g_Actors[0].actor;
    } else {
        if (g_Stage11Side == 0)
            actor = g_Actors[0].actor;
        else
            actor = g_Actors[1].actor;
    }
    foot_a = &actor->node[7];
    foot_b = &actor->node[5];
    if (foot_a->world.t[1] < GROUND_Y && g_StompFramesA < 3
        && (actor->shown[0] & actor->shown[1] & actor->shown[2]) == 1) {
        Actor_SendEvent(actor, 0x85D);
        g_StompFramesA++;
    } else if (foot_a->world.t[1] > GROUND_Y) {
        g_StompFramesA = 0;
    }
    if (foot_b->world.t[1] < GROUND_Y && g_StompFramesA < 3      /* retail tests foot A's counter here */
        && (actor->shown[0] & actor->shown[1] & actor->shown[2]) == 1) {
        Actor_SendEvent(actor, 0x85E);
        g_StompFramesB++;
    } else if (foot_b->world.t[1] > GROUND_Y) {
        g_StompFramesB = 0;
    }
    at.vx = foot_a->world.t[0];
    at.vy = 0;
    at.vz = foot_a->world.t[2];
    at.vx = foot_b->world.t[0];
    at.vy = 0;
    at.vz = foot_b->world.t[2];
    if (g_DustTick == 0 && g_StageCut != 1
        && (actor->shown[0] & actor->shown[1] & actor->shown[2]) == 1) {
        if (foot_a->world.t[1] < GROUND_Y)
            DustRing_Spawn(&at, 0);
        if (foot_b->world.t[1] < GROUND_Y)
            DustRing_Spawn(&at, 1);
    }
    g_DustTick = (g_DustTick + 1) & 3;
    DustRings_Update();
}

void DustRings_Reset(void)                                              /* 801E57CC */
{
    DustRing *ring = g_DustRings;
    int i;

    for (i = 0; i < DUST_RINGS; i++, ring++)
        ring->active = 0;
}

/* where: 0 / 1 = under foot 0 / 1, 2 = at `at` (a wider, two-sided ring). */
void DustRing_Spawn(SVECTOR *at, u8 where)                              /* 801E57F0 */
{
    DustRing *ring = g_DustRings;
    Actor *actor;
    int i, j, base;
    s16 angle;

    if (g_Stage11Side == 1)
        actor = g_Actors[1].actor;
    else
        actor = g_Actors[0].actor;
    for (i = 0; i < DUST_RINGS; i++, ring++) {
        base = 0;
        if (ring->active == 0) {
            ring->active = 1;
            ring->two_sided = 0;
            switch (where) {
            case 0:
                ring->centre.vx = actor->node[actor->foot[0]].world.t[0];
                ring->centre.vy = 0;
                ring->centre.vz = actor->node[actor->foot[0]].world.t[2];
                ring->radius = (rand() & 0xFF) + 0x100;
                base = (rand() & 0x7F) | 0x100;
                ring->rise = (rand() & 0x7F) + 0x96;
                ring->unused8c = (rand() & 0x1F) + 0x30;
                break;
            case 1:
                ring->centre.vx = actor->node[actor->foot[1]].world.t[0];
                ring->centre.vy = 0;
                ring->centre.vz = actor->node[actor->foot[1]].world.t[2];
                ring->radius = (rand() & 0xFF) + 0x100;
                base = (rand() & 0x7F) | 0x100;
                ring->rise = (rand() & 0x7F) + 0x96;
                ring->unused8c = (rand() & 0x1F) + 0x30;
                break;
            case 2:
                ring->centre.vx = at->vx;
                ring->centre.vy = at->vy;
                ring->centre.vz = at->vz;
                ring->two_sided = 1;
                base = 0x80;
                ring->radius = (rand() & 0x3F) + 0xA0;
                ring->rise = (rand() & 0xFF) + 0x190;
                ring->unused8c = (rand() & 0x1F) + 0x30;
                break;
            }
            ring->age = 0;
            ring->angle = rand() & 0x1FF;
            ring->growth = (rand() & 7) + 8;
            for (j = 0; j < 8; j++) {
                SVECTOR *top = &ring->top[j];
                SVECTOR *foot = &ring->base[j];

                angle = ring->angle + j * 0x200;
                top->vx = (g_SinTable[angle] * ring->radius) >> 12;
                top->vy = 0;
                top->vz = (g_SinTable[angle + 0x400] * ring->radius) >> 12;
                foot->vx = (g_SinTable[angle] * base) >> 12;
                foot->vy = 0;
                foot->vz = (g_SinTable[angle + 0x400] * base) >> 12;
            }
            ring->shade = 0;
            return;
        }
    }
}

/* NONMATCHING: 99/101 words under CC1PSX 2.95.2 -O2 -G0; the instructions at 801E5B18 and 801E5B20 are swapped. */
void DustRings_Update(void)                                             /* 801E5AE8 */
{
    DustRing *ring = g_DustRings;
    int i, j;
    s16 angle;

    for (i = 0; i < DUST_RINGS; i++, ring++) {
        if (ring->active == 1) {
            ring->age += g_FrameStep * 32;
            if (ring->age >= 0x800) {
                ring->age = 0;
                ring->active = 0;
            }
            ring->shade = (g_SinTable[ring->age & 0xFFF] * 0x80) >> 12;
            ring->height = (g_SinTable[ring->age & 0xFFF] * ring->rise) >> 12;
            if (ring->age > 0x400) {
                ring->radius += ring->growth * g_FrameStep;
                for (j = 0; j < 8; j++) {
                    angle = ring->angle + j * 0x200;
                    ring->top[j].vx = (g_SinTable[angle] * ring->radius) >> 12;
                    ring->top[j].vz = (g_SinTable[angle + 0x400] * ring->radius) >> 12;
                }
            }
            DustRing_Draw(ring, g_OrderingTable);
        }
    }
}

void DustRing_Draw(DustRing *ring, u32 *ot)                             /* 801E5C7C */
{
    DVECTOR xy[16];
    s32 z[16];
    SVECTOR v[16];
    VECTOR e0, e1, n;
    DVECTOR *q;
    POLY_FT4 *p;
    int depth;
    StageTexture *tex = &g_DustTexture;
    s16 i;

    for (i = 0; i < 16; i++) {
        v[i].vx = ring->centre.vx + ring->top[i].vx;
        v[i].vz = ring->centre.vz + ring->top[i].vz;
        if (i < 8)
            v[i].vy = ring->centre.vy + ring->height;
        else
            v[i].vy = ring->centre.vy;
    }
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(v, xy, z, 16);
    for (i = 0; i < 8; i++) {
        q = &xy[i];
        if (i != 7) {
            depth = (z[i] + z[i + 9]) >> 3;
            e0.vx = q[1].x - q[0].x;
            e0.vy = q[1].y - q[0].y;
            e0.vz = 0;
            e1.vx = q[8].x - q[0].x;
            e1.vy = q[8].y - q[0].y;
            e1.vz = 0;
        } else {
            depth = (z[7] + z[8]) >> 3;
            e0.vx = q[-7].x - q[0].x;
            e0.vy = q[-7].y - q[0].y;
            e0.vz = 0;
            e1.vx = q[1].x - q[0].x;
            e1.vy = q[1].y - q[0].y;
            e1.vz = 0;
        }
        OuterProduct0(&e0, &e1, &n);
        if (ring->two_sided == 1)
            n.vz = 1;
        if ((u32)(depth - 0x60) < 0x1000 && n.vz > 0) {
            p = g_PrimNext;
            g_PrimNext = p + 1;
            SetPolyFT4(p);
            SetSemiTrans(p, 1);
            p->r0 = ring->shade;
            p->g0 = ring->shade;
            p->b0 = ring->shade;
            p->u0 = p->u2 = tex->u + (i & 1) * 0x60;
            p->v0 = p->v1 = tex->v + 0x98;
            p->clut = tex->clut + 0xC0;
            p->u1 = p->u3 = tex->u + (i & 1) * 0x60 + 0x5F;
            p->tpage = tex->tpage;
            p->v2 = p->v3 = tex->v - 9;
            if (i != 7) {
                *(u32 *)&p->xy0 = *(u32 *)&xy[i];
                *(u32 *)&p->xy1 = *(u32 *)&xy[i + 1];
                *(u32 *)&p->xy2 = *(u32 *)&xy[i + 8];
                *(u32 *)&p->xy3 = *(u32 *)&xy[i + 9];
            } else {
                *(u32 *)&p->xy0 = *(u32 *)&xy[7];
                *(u32 *)&p->xy1 = *(u32 *)&xy[0];
                *(u32 *)&p->xy2 = *(u32 *)&xy[15];
                *(u32 *)&p->xy3 = *(u32 *)&xy[8];
            }
            ((P_TAG *)p)->addr = ((P_TAG *)&ot[depth - 0x146])->addr;
            ((P_TAG *)&ot[depth - 0x146])->addr = (u32)p;
        }
    }
}