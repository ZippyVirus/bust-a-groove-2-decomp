/* Strike_PaletteRowA: Strike's overlay, ovl+0x1D40 (P1 801CE250, P2 801D58A4), USA BAG2. DECOMPILED 2026-11-27 from
 * the retail bytes, every instruction (44 words). P1, P2 and costume 1 / 2 copies are the same code relocated.
 * Called by Strike_Event (ovl+0x1EA0, codes 0x456 / 0x457: sel 1 / 0). What it does (Confirmed from the bytes;
 * meaning Likely): unless Strike_HandSel[0] already holds `sel`, copies one 16 x 1 VRAM row (a CLUT row) from the
 * texture slot's CLUT position + (0, Strike_PalRowA[sel]) to the CLUT position + (0, 8), then stores sel. The
 * texture slot is CharTexSlots[side][1] (800548CC, [2][19] pointers; Strike is id 1). Stated as CHAR_ROWS. */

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

extern u8 Strike_PalRowA[4];           /* ovl+0x3E10 row offset per selection (loaded data) */
extern u8 Strike_HandSel[2];           /* ovl+0x3E18 selection shown, 0xFF = none (BSS) */

#define STRIKE 1

void Strike_PaletteRowA(u8 *chr, int sel)
{
    TexSlot *t;
    RECT r;

    if (Strike_HandSel[0] == sel)
        return;
    t = CharTexSlots[chr[5]][STRIKE];
    r.x = t->clut_x;
    r.y = t->clut_y + Strike_PalRowA[sel];
    r.w = 0x10;
    r.h = 1;
    MoveImage(&r, t->clut_x, t->clut_y + 8);
    Strike_HandSel[0] = sel;
}
