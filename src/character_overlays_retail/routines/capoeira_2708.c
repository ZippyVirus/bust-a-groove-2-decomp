/* Capoeira_PaletteCycle: Capoeira's overlay, ovl+0x2708 (P1 801CEC18, P2 801D626C), USA BAG2. DECOMPILED 2026-11-27
 * from the retail bytes, every instruction (77 words). P1, P2 and costume 1 / 2 copies are the same code relocated.
 * While the cycle is on (Capoeira_PaletteEvent code 2000, capoeira_25D8.c): the colour is 0x10 / 0x0F / 0x04 when
 * bits 2..3 of g_MatchTimer are 0, else 0x1F / 0x1E / 0x13 (a 4-frame blink); when its red byte changed, CLUT
 * entries 1..15 get the colour (entry 0 transparent black) and the CLUT is uploaded with LoadImage to the CLUT
 * position of CharTexSlots[side][10] (+0x20 / +0x22). The colour bytes are read back as signed bytes (sra), so the
 * halfword is r | g << 5 | b << 10 of sign-extended values (both colours are positive). Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x20];
    u16 clut_x, clut_y;                /* +0x20 / +0x22 VRAM position of the CLUT */
} TexSlot;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u32 g_MatchTimer;               /* 8006EE78 frame counter */
int LoadImage(RECT *r, u16 *p);        /* 80048234 PsyQ libgpu */

extern u8 g_CapoCycleOn;               /* ovl+0x3E79 (P1 801D0389, P2 801D79DD) */
extern u16 g_CapoClut[16];             /* ovl+0x3E84 (P1 801D0394, P2 801D79E8) */
extern s8 g_CapoColour[3];             /* ovl+0x3EA4 (P1 801D03B4, P2 801D7A08) r, g, b (5 bits each) */

#define CAPOEIRA 10

/* NONMATCHING (CC1PSX 2.95.2 -O2): 21 of 77 words, 16 bytes shorter. */
void Capoeira_PaletteCycle(u8 *chr)
{
    TexSlot *t;
    RECT r;
    s8 old;
    u16 c;
    int i;

    if (g_CapoCycleOn == 0)
        return;
    old = g_CapoColour[0];
    if ((g_MatchTimer >> 2 & 3) == 0) {
        g_CapoColour[0] = 0x10;
        g_CapoColour[1] = 0x0F;
        g_CapoColour[2] = 0x04;
    } else {
        g_CapoColour[0] = 0x1F;
        g_CapoColour[1] = 0x1E;
        g_CapoColour[2] = 0x13;
    }
    if (g_CapoColour[0] == old)
        return;
    c = g_CapoColour[0] | g_CapoColour[1] << 5 | g_CapoColour[2] << 10;
    for (i = 1; i < 16; i++)
        g_CapoClut[i] = c;
    g_CapoClut[0] = 0;
    t = CharTexSlots[chr[5]][CAPOEIRA];
    r.x = t->clut_x;
    r.w = 16;
    r.h = 1;
    r.y = t->clut_y;
    LoadImage(&r, g_CapoClut);
}
