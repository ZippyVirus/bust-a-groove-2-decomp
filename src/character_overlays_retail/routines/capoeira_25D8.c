/* Capoeira_PaletteEvent: Capoeira's overlay, ovl+0x25D8 (P1 801CEAE8, P2 801D613C), USA BAG2. DECOMPILED 2026-11-27
 * from the retail bytes, every instruction (76 words). P1, P2 and costume 1 / 2 copies are the same code relocated.
 * Code 2000: the palette cycle on (g_CapoCycleOn = 1) with the colour 0x1F / 0x1E / 0x13; Capoeira_PaletteCycle
 * (capoeira_2708.c) then alternates it every 4 frames. Code 2001: the cycle off, the colour 0x1F / 0x1E / 0x13, and
 * the 16-entry CLUT (entry 0 transparent black, entries 1..15 that colour) uploaded with LoadImage to the CLUT
 * position of the character's texture slot CharTexSlots[side][10] (+0x20 / +0x22). Other codes: nothing. Stated as
 * CHAR_ROWS. */

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x20];
    u16 clut_x, clut_y;                /* +0x20 / +0x22 VRAM position of the CLUT */
} TexSlot;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
int LoadImage(RECT *r, u16 *p);        /* 80048234 PsyQ libgpu */

extern u8 g_CapoCycleOn;               /* ovl+0x3E79 (P1 801D0389, P2 801D79DD) */
extern u16 g_CapoClut[16];             /* ovl+0x3E84 (P1 801D0394, P2 801D79E8) */
extern s8 g_CapoColour[3];             /* ovl+0x3EA4 (P1 801D03B4, P2 801D7A08) r, g, b (5 bits each) */

#define CAPOEIRA 10                    /* his character id: row 10 of the texture slots */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 76 words, 40 bytes shorter. */
void Capoeira_PaletteEvent(u8 *chr, int arg)
{
    s16 code = arg;                    /* retail: sll 16 / sra 16 of a1 */
    TexSlot *t;
    RECT r;
    int i;

    if (code == 2000) {
        g_CapoCycleOn = 1;
        g_CapoColour[0] = 0x1F;
        g_CapoColour[1] = 0x1E;
        g_CapoColour[2] = 0x13;
        return;
    }
    if (code != 2001)
        return;
    g_CapoCycleOn = 0;
    g_CapoColour[0] = 0x1F;
    g_CapoColour[1] = 0x1E;
    g_CapoColour[2] = 0x13;
    for (i = 1; i < 16; i++)
        g_CapoClut[i] = 0x1F | 0x1E << 5 | 0x13 << 10;   /* the constants the colour bytes were set to */
    g_CapoClut[0] = 0;
    t = CharTexSlots[chr[5]][CAPOEIRA];
    r.x = t->clut_x;
    r.w = 16;
    r.h = 1;
    r.y = t->clut_y;
    LoadImage(&r, g_CapoClut);
}
