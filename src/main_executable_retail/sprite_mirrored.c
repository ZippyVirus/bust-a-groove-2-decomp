/*
 * sprite_mirrored.c -- a horizontally flipped textured sprite (Main Executable 80033188).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/sprite_mirrored.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Called three times by Scene_LoadStep (80033A58, 80033ADC, 80033C44). One POLY_FT4 covering w x h pixels
 * at (x, y), inclusive corners (x + w - 1, y + h - 1), whose texture runs right to left: the left edge
 * samples u + w - 1, the right edge u. That flips the image left-right without a second copy in VRAM.
 * Compare Prim_DrawTexturedQuad (yesno_box.c), which stretches without flipping and uses exclusive
 * corners (x + w).
 * semi != 0: semi-transparent with blend mode semi - 1, as in Prim_DrawTexturedQuad.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef unsigned short u16;
typedef unsigned int   u32;

typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

extern u8 *g_PrimNext;                  /* 80052E10 */

void SetPolyFT4(void *p);               /* 8004AE6C */
void SetSemiTrans(void *p, int on);     /* 8004AD9C */

/* ------------------------------------------------------------------------ */
/* 80033188  Sprite_DrawMirrored                         Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 107 words, 16 bytes longer. */
void Sprite_DrawMirrored(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                         int semi, u32 *ot)
{
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
    u8 u_right = u, u_left = u + w - 1;

    g_PrimNext = (u8 *)(p + 1);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->x0 = x;         p->y0 = y;         p->u0 = u_left;  p->v0 = v;
    p->x1 = x + w - 1; p->y1 = y;         p->u1 = u_right; p->v1 = v;
    p->x2 = x;         p->y2 = y + h - 1; p->u2 = u_left;  p->v2 = v + h - 1;
    p->x3 = x + w - 1; p->y3 = y + h - 1; p->u3 = u_right; p->v3 = v + h - 1;
    p->clut = clut;
    p->tpage = tpage;
    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);     /* AddPrim(ot, p) */
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}
