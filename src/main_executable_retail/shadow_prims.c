/*
 * shadow_prims.c -- the dancers' floor shadow: its circle and its packet chain
 * (Main Executable 80022600..80022754).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/shadow_prims.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * The shadow is a flat disc on the floor: 16 points on a circle plus its centre (g_ShadowCircle),
 * drawn as 8 quads, each {centre, rim i, rim i+1, rim i+2}, so 8 quads cover the 16 slices.
 * Actor_DrawShadow (8002BBB8) transforms those 17 points with the actor's matrix each frame and
 * writes the screen corners into the quads built here.
 *
 * Shadow_BuildPrims runs when an actor's model package loads (Actor_LoadCompanion,
 * Actor_LoadModelPackage: twice each, one chain per GPU frame buffer, tails stored at actor +0x20 and
 * +0x24). It builds a DR_TPAGE followed by 8 POLY_F4 and links them into one chain, so the whole
 * shadow is spliced into the ordering table with one link at draw time.
 *
 * Colour: every quad is (48, 48, 48), semi-transparent, and the texture-page packet selects blend
 * mode 2 (tpage 0x40: bits 5-6 = 2), which SUBTRACTS the colour from what is already drawn: the
 * floor under the shadow gets 48/255 (about 19%) darker per channel, whatever its colour.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef unsigned int   u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { u32 tag; u32 code; } DR_TPAGE;
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0, x1, y1, x2, y2, x3, y3; } POLY_F4;

extern SVECTOR g_ShadowCircle[17];      /* 8005FCA8  [0] centre, [1..16] rim, radius 2.0 (8192) */
extern s16     g_SinTable[];            /* 8004F800  sin(angle), 4096 = 1.0, 4096 entries a turn */

void SetDrawTPage(void *p, int dfe, int dtd, int tpage);   /* 8004AF6C */
void SetPolyF4(void *p);                                   /* 8004AE4C */
void SetSemiTrans(void *p, int on);                        /* 8004AD9C */
void AddPrim(void *ot, void *p);                           /* 8004AD5C */

#define SHADOW_POINTS     16
#define SHADOW_QUADS      8
#define SHADOW_GREY       0x30
#define TPAGE_SUBTRACT    0x40          /* abr = 2: background - foreground */

/* ------------------------------------------------------------------------ */
/* 80022600  Shadow_InitCircle                           Confirmed           */
/* Point i of 16 is at angle i * 256 (of 4096, i.e. 22.5 degrees):
 * (2 cos, 0, 2 sin), cos read as sin a quarter turn (0x400) further on.
 * Example: i = 4, angle 0x400 (90 deg): (2 * sin[0x800], 0, 2 * sin[0x400]) = (0, 0, 8192).            */
void Shadow_InitCircle(void)
{
    int i;

    g_ShadowCircle[0].vx = 0;
    g_ShadowCircle[0].vy = 0;
    g_ShadowCircle[0].vz = 0;
    for (i = 0; i < SHADOW_POINTS; i++) {
        int angle = (i << 8) & 0xFFF;
        g_ShadowCircle[1 + i].vy = 0;
        g_ShadowCircle[1 + i].vx = g_SinTable[angle + 0x400] * 2;
        g_ShadowCircle[1 + i].vz = g_SinTable[angle] * 2;
    }
}

/* ------------------------------------------------------------------------ */
/* 80022674  Shadow_BuildPrims                           Confirmed           */
/* At buf: DR_TPAGE (8 bytes) then 8 POLY_F4 (0x18 each). The chain runs
 * tpage -> quad 0 -> ... -> quad 7; quad 7's link still holds the tpage's
 * old link until the caller splices the chain into an ordering table.
 * *tail = quad 7. Returns buf + 0xC8, the next free byte.                    */
#define Q ((POLY_F4 *)buf)
u8 *Shadow_BuildPrims(u8 *buf, POLY_F4 **tail)
{
    DR_TPAGE *tp;
    int i;

    Shadow_InitCircle();                /* recomputed at every load; the table is shared */
    tp = (DR_TPAGE *)buf;
    buf += sizeof(DR_TPAGE);
    SetDrawTPage(tp, 1, 1, TPAGE_SUBTRACT);
    for (i = 0; i < SHADOW_QUADS; i++) {
        *(u32 *)&Q[i].r0 = SHADOW_GREY << 16 | SHADOW_GREY << 8 | SHADOW_GREY;
        SetPolyF4(&Q[i]);
        SetSemiTrans(&Q[i], 1);
    }
    *tail = &Q[SHADOW_QUADS - 1];
    AddPrim(tp, &Q[0]);
    for (i = 0; i < SHADOW_QUADS - 1; i++)
        AddPrim(&Q[i], &Q[i + 1]);
    return (u8 *)&Q[SHADOW_QUADS];
}

/* ------------------------------------------------------------------------ */
/* 8002BBB8  Actor_DrawShadow                            Confirmed           */
/* Each frame: scale the circle into an oval under the actor, project its 17
 * points, write them into this frame buffer's 8 quads and splice the chain
 * into the main ordering table 96 slots nearer than the centre's depth.
 * Work matrices and projected points live in the scratchpad (1 KB of fast
 * RAM at 1F800000, the CPU's data cache used as memory). */
typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;

extern MATRIX g_IdentityMatrix;          /* 80052000  diagonal 4096 (1.0), no translation */
extern int    g_DisplayBuffer;           /* 8006EE90  0 or 1: which packet set this frame uses */
extern u32   *g_OrderingTable;           /* 8006EE88  this frame's main OT */

void Copy32Bytes(void *dst, const void *src);                       /* 8001F0C8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);             /* 8004572C */
void SetRotMatrix(MATRIX *m);                                       /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                     /* 80045FDC */
void PointList_Project(const void *p, u32 *xy, int *z, u32 n);      /* 8001F278 */

typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct {
    u8 unk_000[0x18];
    u8 *shadow[2];                      /* +018 the chain's head, one per frame buffer */
    u32 *shadow_tail[2];                /* +020 its last quad */
    u8 unk_028[0x7E8];
    VECTOR pos;                         /* +810 */
} Actor;
typedef struct {
    u32 sxy[17];                        /* +000 the projected points, sy << 16 | sx */
    int sz[17];                         /* +044 their depths; [0] is the centre */
    MATRIX local;                       /* +088 oval scale and floor position */
    MATRIX world;                       /* +0A8 camera x actor x local */
} Scratch;
#define SCRATCH ((Scratch *)0x1F800000)
#define SHADOW_OT_BIAS 0x60
#define XY(p) (*(u32 *)&(p))            /* a corner's x and y in one word */

typedef struct { u32 addr : 24, len : 8; } P_TAG;       /* a packet's link word */

void Actor_DrawShadow(Actor *actor, VECTOR *scale, MATRIX *m)
{
    POLY_F4 *quad, *last;
    int otz, k;
    Scratch *s = SCRATCH;
    MATRIX *local = &SCRATCH->local;
    u32 *sxy;

    Copy32Bytes(local, &g_IdentityMatrix);
    local->m[0][0] = scale->vx;
    local->m[1][1] = scale->vy;
    local->m[2][2] = scale->vz * 3 / 4;        /* depth squashed: an oval, not a circle */
    local->t[0] = actor->pos.vx;
    local->t[1] = 0;                           /* on the floor */
    local->t[2] = actor->pos.vz;
    CompMatrix(m, local, &s->world);
    SetRotMatrix(&s->world);
    SetTransMatrix(&s->world);
    PointList_Project(g_ShadowCircle, s->sxy, s->sz, 17);

    otz = (s->sz[0] >> 2) - SHADOW_OT_BIAS;
    if ((u32)otz >= 0x1000)                    /* behind the camera or past the far end */
        return;
    quad = (POLY_F4 *)(actor->shadow[g_DisplayBuffer] + sizeof(DR_TPAGE));
    sxy = s->sxy;
    for (k = 0; k < SHADOW_QUADS - 1; k++) {   /* quad k: rim 2k+3, centre, rim 2k+2, rim 2k+1 */
        XY(quad[k].x0) = sxy[2 * k + 3];
        XY(quad[k].x1) = s->sxy[0];
        XY(quad[k].x2) = sxy[2 * k + 2];
        XY(quad[k].x3) = sxy[2 * k + 1];
    }
    last = &quad[SHADOW_QUADS - 1];            /* the last quad wraps: rim 1, centre, rim 16, rim 15 */
    XY(last->x0) = s->sxy[1];
    XY(last->x1) = s->sxy[0];
    XY(last->x2) = s->sxy[16];
    XY(last->x3) = s->sxy[15];

    /* the whole chain goes in front of the bucket's list: tail -> what was first, bucket -> head */
    ((P_TAG *)actor->shadow_tail[g_DisplayBuffer])->addr = ((P_TAG *)&g_OrderingTable[otz])->addr;
    ((P_TAG *)&g_OrderingTable[otz])->addr = (u32)actor->shadow[g_DisplayBuffer];
}
