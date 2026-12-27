/* Pander_RingStep: Pander's overlay, ovl+0x2670 (P1 801CEB80, P2 801D61D4; costume 1 and 2 copies alike), 324
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (81 words; the P2 copy is the
 * same code relocated). Called only from ovl+0x223C (Pander_DrawGlow, itself without a caller in retail USA). What
 * it does (Confirmed from the bytes; names Speculative): while the ring record (ovl+0x45E4) is on (+0x4A == 1),
 * copies two VRAM strips of the side's texture slot (CharTexSlots[side][6], home +0x58/+0x5A): a 2 x 6 rect at
 * (+0x28, +0x80) to (+0x28, +0xE8) and a 2 x 0x68 rect at (+0x28, +0x86) to (+0x28, +0x80) (a one-step scroll of
 * the strip), sets the ring's brightness +0x48 = g_SinTable[angle +0x4E * 2 & 0xFFE] >> 5 and its centre (+0, +2,
 * +4) to the actor's +0x810, +0x1528, +0x818 halfwords. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

#define CHAR_ROWS 19
#define CHAR_PANDER 6

typedef struct { s16 x, y, w, h; } RECT;
typedef struct TexSlot {
    u8 opaque0[0x58];
    s16 src_x, src_y;                  /* +0x58 / +0x5A VRAM home of the strip */
} TexSlot;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x005 */
    u8 opaque6[0x80A];
    u16 x;                             /* +0x810 */
    u8 opaque812[6];
    u16 z;                             /* +0x818 */
    u8 opaque81A[0x1528 - 0x81A];
    u16 y;                             /* +0x1528 */
} Actor;
typedef struct PanderRing {            /* ovl+0x45E4 (ovl+0x27B4 draws it) */
    s16 x, y, z;                       /* +0x00 centre */
    u8 opaque6[2];
    struct { s16 x, unused, z, pad; } pt[8];   /* +0x08 ring points (x, z) */
    s16 bright;                        /* +0x48 */
    u8 on;                             /* +0x4A */
    u8 opaque4B[3];
    s16 angle;                         /* +0x4E */
} PanderRing;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern s16 g_SinTable[];               /* 8004F800 4096-step sine (Likely) */
extern PanderRing g_PanderRing;        /* ovl+0x45E4 */
extern s16 g_PanderAngle;              /* ovl+0x4632 */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */

void Pander_RingStep(Actor *a)
{
    TexSlot *t = CharTexSlots[a->side][CHAR_PANDER];
    PanderRing *s = &g_PanderRing;
    RECT r1, r2;

    if (s->on != 1)
        return;
    r1.x = t->src_x + 0x28;
    r1.y = t->src_y + 0x80;
    r1.w = 2;
    r1.h = 6;
    r2.x = t->src_x + 0x28;
    r2.y = t->src_y + 0x86;
    r2.w = 2;
    r2.h = 0x68;
    MoveImage(&r1, t->src_x + 0x28, t->src_y + 0xE8);
    MoveImage(&r2, t->src_x + 0x28, t->src_y + 0x80);
    s->bright = (g_SinTable[(g_PanderAngle * 2) & 0xFFE] * 0x80) >> 12;
    s->x = a->x;
    s->y = a->y;
    s->z = a->z;
}
