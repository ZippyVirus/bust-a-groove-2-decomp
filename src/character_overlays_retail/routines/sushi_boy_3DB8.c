/* SushiBoy_SetRow: Sushi Boy's overlay, ovl+0x3DB8 (P1 801D02C8, P2 801D791C; costume 1 and 2 copies alike), 172
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (43 words; the P2 copy is the
 * same code relocated). Called from ovl+0x4490 (801D09A0). What it does (Confirmed from the bytes; names
 * Speculative): unless the row byte ovl+0x5472 already holds `which` (compared as a byte against the full
 * argument), copies a 16 x 1 VRAM line of the side's texture slot (CharTexSlots[side][13], +0x20/+0x22) from row
 * +0x22 + ovl+0x5398[which] onto row +0x22 itself, and records `which`. */

typedef unsigned char u8;
typedef short s16;

#define CHAR_ROWS 19
#define CHAR_SUSHI 13

typedef struct { s16 x, y, w, h; } RECT;
typedef struct TexSlot {
    u8 opaque0[0x20];
    s16 line_x, line_y;                /* +0x20 / +0x22 */
} TexSlot;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x05 */
} Actor;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u8 g_SushiRowStep[];            /* ovl+0x5398 row offset per value */
extern u8 g_SushiRow;                  /* ovl+0x5472 value shown */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 31 of 43 words, same size. */
void SushiBoy_SetRow(Actor *a, int which)
{
    TexSlot *t;
    RECT r;

    if (g_SushiRow == which)
        return;
    t = CharTexSlots[a->side][CHAR_SUSHI];
    r.x = t->line_x;
    r.w = 0x10;
    r.h = 1;
    r.y = t->line_y + g_SushiRowStep[which];
    MoveImage(&r, t->line_x, t->line_y);
    g_SushiRow = which;
}
