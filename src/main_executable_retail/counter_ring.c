/*
 * counter_ring.c -- the counter ring, effect 21 (Main Executable 80018BE0, 80018DD8, 80018FCC, 80019470, 80019690).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/counter_ring.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * A ball of light over a dancer's head with up to 24 sparks that fall into it. The effect runs in four phases; with
 * h = length / 2 they end at these ticks (phases 1 and 2 are in ring_phases.c):
 *     0 grow   h                       the sparks light up, six every 8 frames, and fall inwards; the ball grows
 *     1 hold   h/2 + h/4 + h           the ball blinks at a constant size
 *     2 flash  h/8 + h/2 + h/4 + h
 *     3 close  h/2 + h/4 + 2h          the sparks fly outwards; then the effect ends
 * Example: length 60 gives h = 30 and ends at 30, 52, 55 and 82.
 *
 * A spark is a point on a circle: x = centre + sin(angle) * radius, y = centre + cos(angle) * radius. The sine table holds 4096 for 1.0,
 * so each product is shifted down by 12 bits.
 */

typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 vx, vy; } DVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { unsigned addr : 24, len : 8; } P_TAG;
typedef struct {                        /* PsyQ libgpu: a textured quad, 40 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;
typedef struct TimSprite {              /* 0x30 bytes, as in font_text.c */
    char *name; s16 unk_04, vram_clut_x, vram_clut_y, vram_pixel_x, vram_pixel_y;
    u8 u, v; s16 w, h; u16 clut, tpage; void *clut_data, *pixel_data; s16 clut_rect[4], pixel_rect[4];
} TimSprite;

typedef struct { u8 r, g, b, lit; s16 angle, radius; } Spark;
typedef struct {                        /* the effect state at actor +0x15A0 */
    Spark sparks[24];                   /* +0x00 */
    u8 r, g, b, code;                   /* +0xC0 the ball's colour */
    s16 unk_C4, unk_C6;                 /* +0xC4 0x3FF0 and 0x100; nothing here reads them */
    SVECTOR centre;                     /* +0xC8 */
    s16 length;                         /* +0xD0 in ticks */
    s16 scale;                          /* +0xD2 the ball's size, 0x1000 = 1.0 */
    s8 phase;                           /* +0xD4 */
} CounterRing;

typedef struct { u8 unk_00[0x2E]; s16 move_x; u8 unk_30[0x10]; s32 pos[3]; u8 unk_4C[0x64]; } EffectNode;       /* 0xB0 */
typedef struct {
    u8 unk_00[4], id, side, unk_06[0x22];
    EffectNode *nodes;                  /* +0x28 */
    u8 unk_2C[0x7DE], anchor_node;      /* +0x80A the head */
    u8 unk_80B[0xD95];
    CounterRing ring;                   /* +0x15A0 */
    u8 unk_1676[0xAE];
    s16 effect;                         /* +0x1724 running effect, 0 = none */
    s16 elapsed;                        /* +0x1726 ticks since the start; before it: the length asked for */
} EffectActor;

extern s16       g_SinTable[];          /* 8004F800  sine, 4096 per turn; +0x400 is the cosine */
extern s32       g_FrameStep;           /* 8006EE8C */
extern u32       g_MatchTimer;          /* 8006EE78 */
extern u32       g_FrameCounter;        /* 8006EE80 */
extern EffectActor *g_DancerObjects[2][2];      /* 80060E30  {dancer, companion} per side */
extern s16       g_CounterRingLift[2];  /* 8004F6D4  added to the centre's y, per side */
extern TimSprite g_EffectSheets[4];     /* 80055FCC */
extern u32      *g_OrderingTable;       /* 8006EE88 */
extern POLY_FT4 *g_PrimNext;            /* 80052E10 */
extern MATRIX    g_CameraView;          /* 8005E4D0 */
extern u8       *g_StageObject;         /* 8008A2C8 */

void    Effect_DancerPoint(SVECTOR *point, SVECTOR *out, s32 side);     /* 8002EFFC */
s32     rand(void);                     /* 8004B5DC */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */
void    SetRotMatrix(MATRIX *m);        /* 80045F4C */
void    SetTransMatrix(MATRIX *m);      /* 80045FDC */
void    PointList_Project(SVECTOR *points, DVECTOR *xy, s32 *z, s32 count);     /* 8001F278 */
void    SetPolyFT4(POLY_FT4 *p);        /* 8004AE6C */
void    SetSemiTrans(void *p, s32 on);  /* 8004AD9C */
s32     Effect_DrawRingSprite(CounterRing *ring, s32 row);      /* 800199B8 */
s32     Effect_RingPhaseConstant(EffectActor *actor);           /* 80019308 */
s32     Effect_RingPhaseScaled(EffectActor *actor);             /* 8001939C */
s32     CounterRing_Grow(EffectActor *actor);   /* 80018FCC */
s32     CounterRing_Close(EffectActor *actor);  /* 80019470 */
s32     Sparks_Draw(CounterRing *ring, Spark *sparks, s8 count, s32 row);       /* 80019690 */

#define addPrim(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))

#define ANCHOR(a)   (a)->nodes[(a)->anchor_node]
#define ANCHOR_X(a) (ANCHOR(a).pos[0] + ANCHOR(a).move_x * 2)

/* the head's position; for the pairs (characters 10 and 14) x is halfway between both heads */
#define RING_CENTRE(a, v)                                                                                       \
    v.vx = ANCHOR(a).pos[0];                                                                                    \
    v.vy = ANCHOR(a).pos[1];                                                                                    \
    v.vz = ANCHOR(a).pos[2];                                                                                    \
    if ((a)->id == 10 || (a)->id == 14)                                                                         \
        v.vx = (ANCHOR_X(g_DancerObjects[(a)->side][0]) + ANCHOR_X(g_DancerObjects[(a)->side][1])) >> 1;        \
    Effect_DancerPoint(&v, &v, (a)->side)

/* ------------------------------------------------------------------------ */
/* 80018BE0  Effect_StartCounterRing                     Confirmed           */
s32 Effect_StartCounterRing(EffectActor *actor)
{
    SVECTOR v;
    CounterRing *ring = &actor->ring;
    Spark *s = ring->sparks;
    s32 i;

    for (i = 0; i < 24; i++, s++) {
        s->angle = i * 0x2AA;
        s->r = s->g = s->b = 0;
        s->lit = 0;
        s->radius = 0x100;
    }
    ring->r = ring->g = ring->b = 0;
    ring->code = 0;
    ring->unk_C4 = 0x3FF0;
    ring->unk_C6 = 0x100;
    ring->scale = 0;
    RING_CENTRE(actor, v);
    ring->centre.vx = v.vx;
    ring->centre.vy = v.vy + g_CounterRingLift[actor->side];
    ring->centre.vz = v.vz;
    ring->phase = 0;
    ring->length = actor->elapsed;
    actor->elapsed = 0;
    return 1;
}

/* ------------------------------------------------------------------------ */
/* 80018DD8  Effect_UpdateCounterRing                    Confirmed           */
/* The centre follows the head sideways, never up or down.                   */
s32 Effect_UpdateCounterRing(EffectActor *actor)
{
    SVECTOR v;
    CounterRing *ring = &actor->ring;

    actor->elapsed += g_FrameStep;
    RING_CENTRE(actor, v);
    ring->centre.vx = v.vx;
    ring->centre.vz = v.vz;
    switch (ring->phase) {
    case 0:
        CounterRing_Grow(actor);
        break;
    case 1:
        Effect_RingPhaseConstant(actor);
        break;
    case 2:
        Effect_RingPhaseScaled(actor);
        break;
    case 3:
        CounterRing_Close(actor);
        break;
    }
    return 1;
}

#define HALF(ring)  ((ring)->length >> 1)
/* how far a spark turns in a frame: a quarter of a sine of its radius */
#define SPARK_TURN(ring, radius)                                                                                \
    (g_SinTable[((0x800 / HALF(ring)) * HALF(ring) - (radius) / ((0x100 / HALF(ring) + 1) * 4)) & 0xFFF] >> 2)

/* ------------------------------------------------------------------------ */
/* 80018FCC  CounterRing_Grow                            Confirmed           */
s32 CounterRing_Grow(EffectActor *actor)
{
    CounterRing *ring = &actor->ring;
    Spark *s = ring->sparks;
    s32 i, n;

    if ((g_FrameCounter & 7) == 0) {
        for (i = 0, n = 0; i < 24 && n < 6; i++, s++) {
            if (s->lit == 0) {
                s->lit = 1;
                n++;
            }
        }
    }
    s = actor->ring.sparks;
    ring->scale += (0x1900 / HALF(ring)) * g_FrameStep;
    for (i = 0; i < 24 && s->lit != 0; i++, s++) {
        s->r += 0x200 / HALF(ring);
        s->g += 0x200 / HALF(ring);
        s->b += 0x200 / HALF(ring);
        s->radius -= (0x100 / HALF(ring) + 1) * 4;
        s->angle += SPARK_TURN(ring, s->radius);
        if (s->radius <= 0) {
            s->r = s->g = s->b = 0;
            s->radius = 0;
            s->angle += 0x88 + (rand() & 0xF);
        }
    }
    if (HALF(ring) < actor->elapsed)
        ring->phase++;
    if (i > 2) {
        Sparks_Draw(ring, actor->ring.sparks, i, 10);
        Effect_DrawRingSprite(ring, ((g_MatchTimer & 4) >> 2) + 9);
    }
    return 1;
}

/* ------------------------------------------------------------------------ */
/* 80019470  CounterRing_Close                           Confirmed           */
/* `scale` counts here the sparks that are back at the full radius; nothing
 * reads it any more.                                                        */
s32 CounterRing_Close(EffectActor *actor)
{
    CounterRing *ring = &actor->ring;
    Spark *s = ring->sparks;
    s32 i;

    ring->scale = 0;
    for (i = 0; i < 24 && s->lit != 0; i++, s++) {
        s->r = (0x200 / HALF(ring)) * 4;
        s->g = (0x200 / HALF(ring)) * 4;
        s->b = (0x200 / HALF(ring)) * 4;
        s->radius += (0x100 / HALF(ring) + 1) * 16;
        s->angle += SPARK_TURN(ring, s->radius);
        if (s->radius >= 0x100)
            ring->scale++;
    }
    if ((ring->length >> 1) + ((ring->length >> 2) + (ring->length >> 3) + (ring->length >> 1)) < actor->elapsed)
        actor->effect = 0;
    if (i > 2)
        Sparks_Draw(ring, actor->ring.sparks, i, 14);
    return 1;
}

/* ------------------------------------------------------------------------ */
/* 80019690  Sparks_Draw                                 Confirmed           */
/* `count` sparks as 8 x 8 half-transparent quads around the ring's centre,
 * with the camera and the stage object's matrix. `row` picks the colours.   */
s32 Sparks_Draw(CounterRing *ring, Spark *sparks, s8 count, s32 row)
{
    SVECTOR points[24], *point;
    DVECTOR xy[24], *at;
    s32 depth[24], *z;
    MATRIX m;
    Spark *s;
    POLY_FT4 *p;
    s32 i;

    s = sparks;
    point = points;
    for (i = 0; i < count; i++) {
        point->vx = ring->centre.vx + ((g_SinTable[s->angle & 0xFFF] * s->radius) >> 12);
        point->vy = ring->centre.vy + ((g_SinTable[(s->angle & 0xFFF) + 0x400] * s->radius) >> 12);
        point->vz = ring->centre.vz;
        s++;
        point++;
    }
    CompMatrix(&g_CameraView, (MATRIX *)(g_StageObject + 0x34), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    PointList_Project(points, xy, depth, count);
    s = sparks;
    at = xy;
    z = depth;
    for (i = 0; i < count; i++, s++, at++, z++) {
        if ((u32)((*z >> 2) - 0x60) < 0x1000) {
            p = g_PrimNext++;
            SetPolyFT4(p);
            SetSemiTrans(p, 1);
            p->r0 = s->r;
            p->g0 = s->g;
            p->b0 = s->b;
            p->u0 = 0x58;
            p->v0 = 0x60;
            p->u1 = 0x88;
            p->v1 = 0x60;
            p->u2 = 0x58;
            p->v2 = 0x90;
            p->u3 = 0x88;
            p->v3 = 0x90;
            p->clut = g_EffectSheets[3].clut + (row << 6);
            p->tpage = g_EffectSheets[0].tpage | 0x20;
            p->x0 = at->vx - 4;
            p->y0 = at->vy - 4;
            p->x1 = at->vx + 4;
            p->y1 = at->vy - 4;
            p->x2 = at->vx - 4;
            p->y2 = at->vy + 4;
            p->x3 = at->vx + 4;
            p->y3 = at->vy + 4;
            addPrim(g_OrderingTable + (*z >> 2) - 0x60, p);
        }
    }
    return 1;
}
