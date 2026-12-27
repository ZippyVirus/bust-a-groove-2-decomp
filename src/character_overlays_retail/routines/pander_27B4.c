/* Pander_DrawRing: Pander's overlay, ovl+0x27B4 (P1 801CECC4, P2 801D6318; costume 1 and 2 copies alike), 1020
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (255 words; the P2 copy is the
 * same code relocated). Called only from ovl+0x223C (Pander_DrawGlow, itself without a caller in retail USA). What
 * it does (Confirmed from the bytes; names Speculative): while the ring record (ovl+0x45E4, see pander_2670.c) is
 * on, builds eight upright quads around its eight points (point i to point i + 1 mod 8, from the centre's height +
 * 0x400 down to it), loads the actor's screen matrix (camera x actor matrix) and draws each quad that projects
 * (RotTransPers4: otz in 0x60..0x105F, flag >= 0) as a semi-transparent POLY_GT4 from g_PrimNext: top vertices
 * black, bottom ones at the ring's brightness, u/v from the side's texture slot (CharTexSlots[side][6]: +0x3E +
 * 0xA0 / - 0x59, +0x3F + 0x80 / - 0x19, clut +0x44 + 0x100, tpage +0x46 | 0x40), linked into ordering-table entry
 * otz - 0x60. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

#define CHAR_ROWS 19
#define CHAR_PANDER 6

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;   /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct {                       /* PsyQ libgpu POLY_GT4, 0x34 bytes */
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
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x005 */
    u8 opaque6[0x14C4 - 6];
    MATRIX matrix;                     /* +0x14C4 */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x3E];
    u8 u, v;                           /* +0x3E, +0x3F */
    u8 opaque40[4];
    u16 clut;                          /* +0x44 */
    u16 tpage;                         /* +0x46 */
} TexSlot;
typedef struct PanderRing {            /* ovl+0x45E4 */
    s16 x, y, z;                       /* +0x00 centre */
    u8 opaque6[2];
    struct { s16 x, unused, z, pad; } pt[8];   /* +0x08 ring points (x, z) */
    s16 bright;                        /* +0x48 (its low byte colours the bottom vertices) */
    u8 on;                             /* +0x4A */
} PanderRing;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern MATRIX g_CameraMatrix;          /* 8005E4D0 */
extern POLY_GT4 *g_PrimNext;           /* 80052E10 */
extern u32 *g_OrderingTable;           /* 8006EE88 */
extern PanderRing g_PanderRing;        /* ovl+0x45E4 */

void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);        /* 8004572C */
void SetRotMatrix(MATRIX *m);          /* 80045F4C */
void SetTransMatrix(MATRIX *m);        /* 80045FDC */
int RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, void *sxy0, void *sxy1, void *sxy2, /* 8004619C */
                  void *sxy3, int *p, int *flag);
void SetPolyGT4(POLY_GT4 *p);          /* 8004AEAC PsyQ libgpu */
void SetSemiTrans(void *p, int abe);   /* 8004AD9C */

/* PsyQ addPrim with its P_TAG bit fields */
typedef struct { unsigned addr:24, len:8; } P_TAG;
#define ADD_PRIM(ot, p) \
    ((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr; \
    ((P_TAG *)(ot))->addr = (u32)(p);

void Pander_DrawRing(Actor *a)
{
    PanderRing *s = &g_PanderRing;
    SVECTOR q[8][4];
    MATRIX m;
    int p, flag, otz, i;
    s16 top;
    TexSlot *t;
    POLY_GT4 *g;

    if (s->on != 1)
        return;
    t = CharTexSlots[a->side][CHAR_PANDER];
    CompMatrix(&g_CameraMatrix, &a->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    top = s->y + 0x400;
    for (i = 0; i < 7; i++) {
        q[i][0].vx = s->pt[i].x + s->x;
        q[i][0].vy = top;
        q[i][0].vz = s->pt[i].z + s->z;
        q[i][1].vx = s->pt[i + 1].x + s->x;
        q[i][1].vy = top;
        q[i][1].vz = s->pt[i + 1].z + s->z;
        q[i][2].vx = s->pt[i].x + s->x;
        q[i][2].vy = s->y;
        q[i][2].vz = s->pt[i].z + s->z;
        q[i][3].vx = s->pt[i + 1].x + s->x;
        q[i][3].vy = s->y;
        q[i][3].vz = s->pt[i + 1].z + s->z;
    }
    q[7][0].vx = s->pt[7].x + s->x;
    q[7][0].vy = top;
    q[7][0].vz = s->pt[7].z + s->z;
    q[7][1].vx = s->pt[0].x + s->x;
    q[7][1].vy = top;
    q[7][1].vz = s->pt[0].z + s->z;
    q[7][2].vx = s->pt[7].x + s->x;
    q[7][2].vy = s->y;
    q[7][2].vz = s->pt[7].z + s->z;
    q[7][3].vx = s->pt[0].x + s->x;
    q[7][3].vy = s->y;
    q[7][3].vz = s->pt[0].z + s->z;
    for (i = 0; i < 8; i++) {
        g = g_PrimNext;
        otz = RotTransPers4(&q[i][0], &q[i][1], &q[i][2], &q[i][3], &g->x0, &g->x1, &g->x2, &g->x3, &p, &flag);
        if ((unsigned)(otz - 0x60) < 0x1000 && flag >= 0) {
            g_PrimNext++;
            *(u32 *)&g->r0 = 0;
            *(u32 *)&g->r1 = 0;
            SetPolyGT4(g);
            SetSemiTrans(g, 1);
            g->r2 = g->g2 = g->b2 = g_PanderRing.bright;
            g->r3 = g->g3 = g->b3 = g_PanderRing.bright;
            g->u0 = g->u2 = t->u + 0xA0;
            g->u1 = g->u3 = t->u - 0x59;
            g->v0 = g->v1 = t->v + 0x80;
            g->v2 = g->v3 = t->v - 0x19;
            g->tpage = t->tpage | 0x40;
            g->clut = t->clut + 0x100;
            ADD_PRIM(g_OrderingTable + otz - 0x60, g)
        }
    }
}
