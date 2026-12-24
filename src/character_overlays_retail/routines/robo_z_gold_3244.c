/* RoboZGold_DrawSparks: Robo-Z Gold's overlay, ovl+0x3244 (P1 801CF754, P2 801D6DA8), USA BAG2. DECOMPILED
 * 2026-11-27 from the retail bytes, every instruction (105 words). P1, P2 and costume 1 / 2 copies are the same
 * code relocated (only the spark table's address and two jumps differ). Name Likely: a per-frame draw of the
 * overlay's 32 spark records (base + 0x7350, 0x18 bytes each, up to the end of the copy's window): each active one
 * advances its 4-frame animation, loses 4 * g_FrameStep of life (inactive at 0) and is drawn as a billboard
 * (Sprite3D_DrawFT4 8002DDE4) with its life as the grey level, a 16 x 16 frame (or 32 x 32 when +0x17 is set) from
 * the character's texture slot CharTexSlots[side][11] (u/v base +0x6E/+0x6F, CLUT +0x14 + 0x2C0, tpage +0x76),
 * semi-trans mode 2, into the ordering table 30 entries before g_OrderingTable. Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x14];
    u16 clut;                          /* +0x14 */
    u8 opaque16[0x58];
    u8 u0, v0;                         /* +0x6E / +0x6F */
    u8 opaque70[6];
    u16 tpage;                         /* +0x76 */
} TexSlot;

typedef struct {                       /* a spark (0x18 bytes); Likely */
    s32 x, y, z;                       /* +0 / +4 / +8 (the low halves are drawn) */
    s32 pad;
    s16 life;                          /* +0x10 also the grey level (low byte) */
    s16 frame;                         /* +0x12 0..3 */
    s16 flag;                          /* +0x14 passed through (Sprite3D_DrawFT4 skips the draw when < 0) */
    u8 active;                         /* +0x16 1 = live */
    u8 big;                            /* +0x17 32 x 32 frames */
} Spark;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern s32 g_FrameStep;                /* 8006EE8C vsync delta of this frame */
extern u32 *g_OrderingTable;           /* 8006EE88 this buffer's ordering table */
void Sprite3D_DrawFT4(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h, /* 8002DDE4 */
                      int tpage, int flag, int semi, u32 *ot);     /* billboard sprite */
extern Spark g_RoboSparks[32];         /* ovl+0x7350 (P1 801D3860, P2 801DAEB4) */

#define ROBOZ_GOLD 11                  /* his character id: row 11 of the texture slots */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 105 words, 20 bytes shorter. */
void RoboZGold_DrawSparks(u8 *chr)
{
    TexSlot *t = CharTexSlots[chr[5]][ROBOZ_GOLD];
    Spark *p = g_RoboSparks;
    int i, u, v, size;
    SVECTOR pos;

    for (i = 31; i >= 0; i--, p++) {
        if (p->active != 1)
            continue;
        if (++p->frame >= 4)
            p->frame = 0;
        p->life -= g_FrameStep * 4;
        if (p->life <= 0) {
            p->life = 0;
            p->active = 0;
        }
        if (p->big) {
            v = 0x18;
            size = 0x20;
            u = p->frame << 5;
        } else {
            v = 8;
            size = 0x10;
            u = p->frame << 4;
        }
        pos.vx = p->x;
        pos.vy = p->y;
        pos.vz = p->z;
        Sprite3D_DrawFT4((u8)p->life, (u8)p->life, (u8)p->life, &pos, (u8)(u + t->u0), (u8)(v + t->v0),
                         (u16)(t->clut + 0x2C0), size, size, t->tpage, p->flag, 2, g_OrderingTable - 30);
    }
}
