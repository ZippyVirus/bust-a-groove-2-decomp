/* SushiBoy_DrawTrail: Sushi Boy's overlay, ovl+0x144 (P1 801CC654, P2 801D3CA8; costume 1 and 2 copies alike), 792
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (198 words; the P2 copy is the
 * same code relocated). Called from ovl+0x12C (801CC63C). What it does (Confirmed from the bytes; names
 * Speculative): advances an angle (ovl+0x53A6) by 24 per frame step (wrapping at 0x800) for a pulsing brightness
 * (g_SinTable >> 5, low byte); places the head point (ovl+0x53A8) at node 0 (ApplyMatrixSV of the offset ovl+0x4638
 * by node 0's matrix plus its translation); loads the actor's screen matrix; draws a 32 x 32 sprite there
 * (Sprite3D_DrawFT4 8002DDE4) from the side's texture slot (CharTexSlots[side][13]: u/v +0xE + 0xA0 / +0xF + 0xC0,
 * clut +0x14 + 0x280, +0x16), sized (scale_a * scale_b >> 12) * scale_c >> 12, times 5/8 (as (v * 5 << 13) >> 16);
 * then moves the trail (ovl+0x53B0, six 32-byte records: element 0 takes the head point; each linked element (+0x1C
 * next) keeps its old point in +8 and takes its leader's (+0x18) previous point) and draws the six trail points the
 * same way. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

#define CHAR_ROWS 19
#define CHAR_SUSHI 13

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;   /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct ModelNode {             /* 0xB0 bytes */
    u8 opaque0[0x2C];
    MATRIX world;                      /* +0x2C (translation +0x40) */
    u8 opaque4C[0x64];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x005 */
    u8 opaque6[0x22];
    ModelNode *nodes;                  /* +0x028 */
    u8 opaque2C[0x14C4 - 0x2C];
    MATRIX matrix;                     /* +0x14C4 */
    u8 opaque14E4[4];
    int scale_a;                       /* +0x14E8 */
    u8 opaque14EC[0xC];
    int scale_b;                       /* +0x14F8 */
    u8 opaque14FC[0xC];
    int scale_c;                       /* +0x1508 */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0xE];
    u8 u, v;                           /* +0x0E, +0x0F */
    u8 opaque10[4];
    u16 clut;                          /* +0x14 */
    u16 tpage;                         /* +0x16 */
} TexSlot;
typedef struct Trail {                 /* ovl+0x53B0, 6 x 0x20 */
    SVECTOR cur;                       /* +0x00 drawn point */
    SVECTOR prev;                      /* +0x08 last frame's point */
    u8 opaque10[8];
    struct Trail *leader;              /* +0x18 the element it follows */
    struct Trail *next;                /* +0x1C */
} Trail;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern int g_FrameStep;                /* 8006EE8C */
extern void *g_OrderingTable;          /* 8006EE88 */
extern MATRIX g_CameraMatrix;          /* 8005E4D0 */
extern s16 g_SinTable[];               /* 8004F800 4096-step sine (Likely) */
extern SVECTOR g_SushiHeadOffset;      /* ovl+0x4638 */
extern u16 g_SushiAngle;               /* ovl+0x53A6 */
extern SVECTOR g_SushiHead;            /* ovl+0x53A8 */
extern Trail g_SushiTrail[6];          /* ovl+0x53B0 */

void ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);   /* 80045D7C */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);        /* 8004572C */
void SetRotMatrix(MATRIX *m);          /* 80045F4C */
void SetTransMatrix(MATRIX *m);        /* 80045FDC */
void Sprite3D_DrawFT4(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h, /* 8002DDE4 */
                      int tpage, int scale, int mode, void *ot);

/* NONMATCHING (CC1PSX 2.95.2 -O2): 58 of 198 words, same size. */
void SushiBoy_DrawTrail(Actor *a)
{
    ModelNode *n = a->nodes;
    TexSlot *t;
    u16 ang;
    int bright, scale, i;
    MATRIX m;
    Trail *p, *q;

    ang = g_SushiAngle + g_FrameStep * 24;
    g_SushiAngle = ang;
    t = CharTexSlots[a->side][CHAR_SUSHI];
    if ((s16)ang >= 0x800)
        g_SushiAngle = ang - 0x800;
    bright = (g_SinTable[g_SushiAngle & 0xFFF] >> 5) & 0xFF;
    ApplyMatrixSV(&n->world, &g_SushiHeadOffset, &g_SushiHead);
    g_SushiHead.vx += (u16)n->world.t[0];
    g_SushiHead.vy += (u16)n->world.t[1];
    g_SushiHead.vz += (u16)n->world.t[2];
    scale = (((a->scale_a * a->scale_b) >> 12) * a->scale_c) >> 12;
    scale = (scale * 5 << 13) >> 16;
    CompMatrix(&g_CameraMatrix, &a->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    Sprite3D_DrawFT4(bright, 0, 0, &g_SushiHead, (u8)(t->u + 0xA0), (u8)(t->v + 0xC0), (u16)(t->clut + 0x280), 0x20,
                     0x20, t->tpage, scale, 2, g_OrderingTable);
    g_SushiTrail[0].cur.vx = g_SushiTrail[0].prev.vx = g_SushiHead.vx;
    g_SushiTrail[0].cur.vy = g_SushiTrail[0].prev.vy = g_SushiHead.vy;
    g_SushiTrail[0].cur.vz = g_SushiTrail[0].prev.vz = g_SushiHead.vz;
    for (p = g_SushiTrail[0].next; p != 0; p = p->next) {
        p->prev.vx = p->cur.vx;
        p->prev.vy = p->cur.vy;
        p->prev.vz = p->cur.vz;
        q = p->leader;
        p->cur.vx = q->prev.vx;
        p->cur.vy = q->prev.vy;
        p->cur.vz = q->prev.vz;
    }
    for (i = 0; i < 6; i++)
        Sprite3D_DrawFT4(bright, 0, 0, &g_SushiTrail[i].cur, (u8)(t->u + 0xA0), (u8)(t->v + 0xC0),
                         (u16)(t->clut + 0x280), 0x20, 0x20, t->tpage, scale, 2, g_OrderingTable);
}
