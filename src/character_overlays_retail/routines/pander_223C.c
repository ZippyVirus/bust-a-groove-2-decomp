/* Pander_DrawGlow: Pander's overlay, ovl+0x223C (P1 801CE74C, P2 801D5DA0; costume 1 and 2 copies alike), 912
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (228 words; the P2 copy is the
 * same code relocated). No caller in retail USA: no jal, no pointer in the executable's overlay tables or the
 * overlay, no address pair (dead code; the other routines of this group, ovl+0x2670 and ovl+0x27B4, are called only
 * from here). What it does (Confirmed from the bytes; names Speculative): steps the glow frame (match timer >> 3 &
 * 3); for costume 2 (actor +6 == 1) places a glow at the tracked object A (ovl+0x4640: a node of it chosen by
 * Pander's actor +0x80A, offset ovl+0x36F0) and/or object B (ovl+0x4644: its node 0, offset ovl+0x36F8) when that
 * object's first word & 0xFFFFFF is 0x10101, scales it by the object's three scale words (3/16 for A, 5/16 for B,
 * or (sa * sc) >> 11 when sb != 0x1000), and draws it through ovl+0x2BB0 with the side's texture slot
 * (CharTexSlots[side][6]: u/v +0x6E/+0x6F plus the frame's offsets from ovl+0x36E0, +0x74, +0x76). QUIRK kept: it
 * starts with `slti v0, v1, 4` on the caller's v1 (an uninitialised local in the source): 2 <= v1 < 4 runs
 * ovl+0x2670 and ovl+0x27B4 first. Stated with an asm read of $v1 (the harness enters with v1 = 0x0BADF00D, so the
 * proof runs the skip path only; see the unit's notes). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

#define CHAR_ROWS 19
#define CHAR_PANDER 6

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;   /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct ModelNode {             /* 0xB0 bytes */
    u8 opaque0[0x2C];
    MATRIX world;                      /* +0x2C (translation +0x40) */
    u8 opaque4C[0x64];
} ModelNode;
typedef struct Actor {                 /* Pander's actor and the tracked objects (same layout) */
    u32 kind;                          /* +0x000 low 24 bits 0x10101 = a live dancer object (Likely) */
    u8 opaque4;
    u8 side;                           /* +0x005 */
    u8 costume;                        /* +0x006 */
    u8 opaque7[0x21];
    ModelNode *nodes;                  /* +0x028 */
    u8 opaque2C[0x80A - 0x2C];
    u8 glow_node;                      /* +0x80A */
    u8 opaque80B[0x14C4 - 0x80B];
    MATRIX matrix;                     /* +0x14C4 */
    u8 opaque14E4[4];
    int scale_a;                       /* +0x14E8 */
    u8 opaque14EC[0xC];
    int scale_b;                       /* +0x14F8 (0x1000 = normal) */
    u8 opaque14FC[0xC];
    int scale_c;                       /* +0x1508 */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x6E];
    u8 u, v;                           /* +0x6E, +0x6F */
    u8 opaque70[4];
    u16 h74;                           /* +0x74 */
    u16 h76;                           /* +0x76 */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u32 g_MatchTimer;               /* 8006EE78 */
extern u8 *g_OrderingTable;            /* 8006EE88 */
extern MATRIX g_CameraMatrix;          /* 8005E4D0 */
extern u8 g_PanderGlowCell[4][4];      /* ovl+0x36E0 per frame: u, v, -, h */
extern SVECTOR g_PanderGlowOffsetA;    /* ovl+0x36F0 */
extern SVECTOR g_PanderGlowOffsetB;    /* ovl+0x36F8 */
extern Actor *g_PanderObjA;            /* ovl+0x4640 */
extern Actor *g_PanderObjB;            /* ovl+0x4644 */
extern u8 g_PanderGlowFrame;           /* ovl+0x4648 */
extern s16 g_PanderGlowScale;          /* ovl+0x464A */

SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);   /* 80045D7C */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);        /* 8004572C */
void SetRotMatrix(MATRIX *m);          /* 80045F4C */
void SetTransMatrix(MATRIX *m);        /* 80045FDC */
void Pander_Ovl2670(Actor *a);         /* ovl+0x2670 */
void Pander_Ovl27B4(Actor *a);         /* ovl+0x27B4 */
void Pander_Ovl2BB0(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h, int tpage, /* ovl+0x2BB0 */
                    int scale, int mode, void *ot);

#define LIVE(o) (((o)->kind & 0xFFFFFF) == 0x10101)

/* the glow follows a node of dancer object o: pos = the offset in the node's frame, scale = the dancer's * mul / 16 */
#define TRACK(o, node, offset, mul) \
    n = &(o)->nodes[node]; \
    ApplyMatrixSV(&n->world, &(offset), &pos); \
    pos.vx += (u16)n->world.t[0]; \
    pos.vy += (u16)n->world.t[1]; \
    pos.vz += (u16)n->world.t[2]; \
    scale = (((o)->scale_a * (o)->scale_b >> 12) * (o)->scale_c) >> 12; \
    if ((o)->scale_b != 0x1000) \
        scale = ((o)->scale_a * (o)->scale_c) >> 11; \
    g_PanderGlowScale = (scale * (mul)) >> 4;

void Pander_DrawGlow(Actor *a)
{
    int phase;
    TexSlot *t;
    SVECTOR pos;
    MATRIX m;
    ModelNode *n;
    int scale;

#if __GNUC__ > 2
    __asm__ volatile ("move %0, $3" : "=r"(phase));   /* QUIRK: phase is never set; retail tests the caller's v1 */
#endif
    do { } while (0);                  /* no code; a statement like it (Likely an empty debug macro) fixes the schedule */
    switch (phase) {
    case 2:
    case 3:
        Pander_Ovl2670(a);
        Pander_Ovl27B4(a);
        break;
    }
    t = CharTexSlots[a->side][CHAR_PANDER];
    g_PanderGlowFrame = (g_MatchTimer >> 3) & 3;
    if (a->costume != 1)
        return;
    if (LIVE(g_PanderObjA)) {
        TRACK(g_PanderObjA, a->glow_node, g_PanderGlowOffsetA, 3)
    }
    if (LIVE(g_PanderObjB)) {
        TRACK(g_PanderObjB, 0, g_PanderGlowOffsetB, 5)
    }
    if (!LIVE(g_PanderObjA) && !LIVE(g_PanderObjB))
        return;
    CompMatrix(&g_CameraMatrix, &a->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    Pander_Ovl2BB0(0x80, 0x80, 0x80, &pos, (u8)(t->u + g_PanderGlowCell[g_PanderGlowFrame][0]),
                   (u8)(t->v + g_PanderGlowCell[g_PanderGlowFrame][1]), (u16)(t->h74 + 0x40), 0x38,
                   g_PanderGlowCell[g_PanderGlowFrame][3], t->h76, g_PanderGlowScale, 0, g_OrderingTable - 0x78);
}
