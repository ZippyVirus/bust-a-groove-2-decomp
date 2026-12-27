/* Hiro_SmokeAnimate: Hiro's overlay, ovl+0x920 (P1 801CCE30, P2 801D4484; costumes 1 and 2 alike), 1552 bytes, USA
 * BAG2. DECOMPILED 2026-11-27 from the retail bytes (capstone listing of all four copies; P1 and P2 are the same
 * code relocated). Called with Hiro's actor while the smoke state is 1. What it does (Confirmed from the bytes): a
 * 4-tick frame timer advances the smoke frame (not while paused); after frame 0x14 it starts again at 1 from the
 * origin node (the actor's node +0x80A, offset by a fixed SVECTOR through that node's matrix), twice, then switches
 * itself off. While on, it projects the smoke point and draws one semi-transparent textured quad (GT4) sized by the
 * actor's scale and the depth: frames 1..10 grow upward, 11..20 rise and fade; the texture cell moves 24 texels per
 * frame. Smoke meaning: Likely (FINDINGS.md). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;          /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 vx, vy; } DVECTOR;
typedef struct { int vx, vy, vz, pad; } VECTOR;

typedef struct {                    /* PsyQ libgpu POLY_GT4, 0x34 bytes */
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

typedef struct ModelNode {
    u8 opaque00[0x2C];
    MATRIX world;                   /* +0x2C world matrix (t = world position) */
    u8 opaque4C[0x64];
} ModelNode;

typedef struct Actor {
    u8 opaque000[5];
    u8 side;                        /* +0x005 0 = P1, 1 = P2 */
    u8 opaque006[0x22];
    ModelNode *nodes;               /* +0x028 node list */
    u8 opaque02C[0x7DE];
    u8 node_80A;                    /* +0x80A the hand node Hiro_Event selects (12 / 25): the smoke's origin */
    u8 opaque80B[0xCB9];
    MATRIX draw_matrix;             /* +0x14C4 composed with the camera to draw the actor */
    int scale_a[3];                 /* +0x14E4 (animation_request.c: shadow scale = a * b * c) */
    int pad14F0;
    int scale_b[3];                 /* +0x14F4 */
    int pad1500;
    int scale_c[3];                 /* +0x1504 */
    int pad1510;
    int rest_scale[4];              /* +0x1514 the loaded scale (Match_ReplayReset copies it to scale_a) */
} Actor;

typedef struct CharTexSlot {        /* 0x90-byte records the CharTexSlots table points at (executable data) */
    u8 opaque00[0x3E];
    u8 smoke_u, smoke_v;            /* +0x3E texture cell of smoke frame 1 */
    u8 opaque40[4];
    u16 smoke_clut;                 /* +0x44 */
    u16 smoke_tpage;                /* +0x46 */
    u8 opaque48[0x48];
} CharTexSlot;

typedef struct Smoke {              /* ovl+0x5128 */
    SVECTOR pos;                    /* +0x00 world position of the smoke point */
    s16 timer;                      /* +0x08 ticks into the frame (g_FrameStep added each call) */
    s16 pad0A;
    u8 count;                       /* +0x0C puffs started */
    u8 frame;                       /* +0x0D 1..0x14 */
    u8 state;                       /* +0x0E 1 = drawn */
} Smoke;

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern u8 g_Paused;                               /* 8005E7C4 */
extern u16 g_FrameStep;                           /* 8006EE8C (an int; its low half is read) */
extern MATRIX g_CameraView;                       /* 8005E4D0 */
extern u8 *g_PrimNext;                            /* 80052E10 */
extern u32 *g_OrderingTable;                      /* 8006EE88 this frame's ordering table */

extern SVECTOR Hiro_SmokeOffset;                  /* ovl+0x5088 data: the origin offset in the node's frame */
extern Smoke Hiro_Smoke;                          /* ovl+0x5128 */

SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);           /* 80045D7C PsyQ libgte */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);            /* 8004572C */
void SetRotMatrix(MATRIX *m);                                      /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                    /* 80045FDC */
int RotTransPers(SVECTOR *v, int *sxy, int *p, int *flag);         /* 800460AC */
void SetPolyGT4(POLY_GT4 *p);                                      /* 8004AEAC PsyQ libgpu */
void SetSemiTrans(void *p, int abe);                               /* 8004AD9C */

#define HIRO 8

/* PsyQ addPrim with its P_TAG bit fields */
typedef struct { unsigned addr:24, len:8; } P_TAG;
#define ADD_PRIM(ot, p) \
    ((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr; \
    ((P_TAG *)(ot))->addr = (u32)(p);

/* the two top corners of the packet in one grey */
#define TOP_GREY(p, c) \
    (p)->r0 = (c); \
    (p)->g0 = (c); \
    (p)->b0 = (c); \
    (p)->r1 = (c); \
    (p)->g1 = (c); \
    (p)->b1 = (c);

void Hiro_SmokeAnimate(Actor *actor)
{
    CharTexSlot *tex = CharTexSlots[actor->side][HIRO];
    DVECTOR sxy;
    MATRIX m;
    VECTOR scale, size;
    int p, flag, otz, half_w, h;
    int v;
    ModelNode *n;
    POLY_GT4 *prim;

    if (Hiro_Smoke.timer >= 4 && g_Paused == 0) {
        Hiro_Smoke.timer = 0;
        Hiro_Smoke.frame++;
    }
    if (Hiro_Smoke.frame == 0x15) {               /* a puff ended */
        Hiro_Smoke.frame = 1;
        Hiro_Smoke.timer = 0;
        if (++Hiro_Smoke.count < 2) {
            n = &actor->nodes[actor->node_80A];
            ApplyMatrixSV(&n->world, &Hiro_SmokeOffset, &Hiro_Smoke.pos);
            Hiro_Smoke.pos.vx += n->world.t[0];
            Hiro_Smoke.pos.vy += n->world.t[1];
            Hiro_Smoke.pos.vz += n->world.t[2];
        } else {
            Hiro_Smoke.state = 0;
        }
    }
    Hiro_Smoke.timer += g_FrameStep;
    if (Hiro_Smoke.state != 1)
        return;

    CompMatrix(&g_CameraView, &actor->draw_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    prim = (POLY_GT4 *)g_PrimNext;
    otz = RotTransPers(&Hiro_Smoke.pos, (int *)&sxy, &p, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    g_PrimNext += sizeof(POLY_GT4);
    *(u32 *)&prim->r2 = 0;
    *(u32 *)&prim->r3 = 0;

    if (actor->scale_b[1] == 0x1000) {
        scale.vx = (actor->scale_a[0] * actor->scale_b[0] >> 12) * actor->scale_c[0] >> 12;
        scale.vy = (actor->scale_a[1] * actor->scale_b[1] >> 12) * actor->scale_c[1] >> 12;
    } else {
        scale.vx = actor->scale_a[0] * actor->scale_c[0] >> 12;
        scale.vy = actor->scale_a[1] * actor->scale_c[1] >> 12;
    }
    size.vx = scale.vx >> 2;
    size.vy = scale.vy;
    half_w = (size.vx << 10) / 5 / otz;
    if (Hiro_Smoke.frame < 0xB) {
        int f = Hiro_Smoke.frame * 10;
        h = (size.vy * f << 2) / otz;
    } else {
        int f = (Hiro_Smoke.frame - 10) * 10;
        h = (size.vy * f << 2) / otz;
    }
    if (Hiro_Smoke.frame == 0xB)
        h = size.vy * 400 / otz;

    SetPolyGT4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = prim->x2 = sxy.vx - half_w;
    prim->x1 = prim->x3 = sxy.vx + half_w;
    if (Hiro_Smoke.frame < 0xB) {                 /* growing: bottom at the point */
        prim->y0 = prim->y1 = sxy.vy - h * 2;
        prim->y2 = prim->y3 = sxy.vy;
    } else {                                      /* rising */
        prim->y0 = prim->y1 = sxy.vy - actor->rest_scale[1] * 400 / otz * 2;
        prim->y2 = prim->y3 = sxy.vy - h;
    }
    if (Hiro_Smoke.frame == 0xB) {
        prim->y0 = prim->y1 = sxy.vy - actor->rest_scale[1] * 400 / otz * 2;
        prim->y2 = prim->y3 = sxy.vy;
    }
    if (Hiro_Smoke.frame < 0xB) {
        TOP_GREY(prim, 0xC0)
    } else {                                      /* fade: 0xC0 - 19 per frame after 10 */
        prim->b1 = prim->g1 = prim->r1 = prim->b0 = prim->g0 = prim->r0 = -0x40 - (Hiro_Smoke.frame - 10) * 19;
    }
    if (Hiro_Smoke.frame < 0xB) {
        int u = tex->smoke_u + (Hiro_Smoke.frame - 1) * 24;
        prim->u0 = prim->u2 = u;
        prim->u1 = prim->u3 = u + 0x17;
    } else {
        int u = tex->smoke_u + (Hiro_Smoke.frame - 0xB) * 24;
        prim->u0 = prim->u2 = u;
        prim->u1 = prim->u3 = u + 0x17;
    }
    v = tex->smoke_v;
    prim->v0 = prim->v1 = v;
    prim->v2 = prim->v3 = v + 0x7F;
    prim->clut = tex->smoke_clut;
    prim->tpage = tex->smoke_tpage | 0x20;
    ADD_PRIM(g_OrderingTable + otz - 0x80, prim)
}
