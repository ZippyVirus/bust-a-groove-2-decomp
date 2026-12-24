/* Strike_PaletteRowB: Strike's overlay, ovl+0x1DF0 (P1 801CE300, P2 801D5954), USA BAG2. DECOMPILED 2026-11-27 from
 * the retail bytes, every instruction (44 words). P1, P2 and costume 1 / 2 copies are the same code relocated.
 * Called by Strike_Event (ovl+0x1EA0, codes 0x458 / 0x459: sel 1 / 0). The twin of Strike_PaletteRowA (ovl+0x1D40):
 * second selection byte, second row table (retail {0x0C, 0x0A}), and the destination row is the CLUT position + 9
 * instead of + 8 (Confirmed from the bytes; meaning Likely). The texture slot is CharTexSlots[side][1] (800548CC,
 * [2][19] pointers; Strike is id 1). Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef short s16;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x20];
    s16 clut_x, clut_y;                /* +0x20 / +0x22 VRAM position of the CLUT rows */
} TexSlot;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */

extern u8 Strike_PalRowB[4];           /* ovl+0x3E14 row offset per selection (loaded data, 2 bytes in the file) */
extern u8 Strike_HandSel[2];           /* ovl+0x3E18 selection shown, 0xFF = none (BSS) */

#define STRIKE 1

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 45 words, 4 bytes longer. */
void Strike_PaletteRowB(u8 *chr, int sel)
{
    TexSlot *t;
    RECT r;

    if (Strike_HandSel[1] == sel)
        return;
    t = CharTexSlots[chr[5]][STRIKE];
    r.x = t->clut_x;
    r.y = t->clut_y + Strike_PalRowB[sel];
    r.w = 0x10;
    r.h = 1;
    MoveImage(&r, t->clut_x, t->clut_y + 9);
    Strike_HandSel[1] = sel;
}
