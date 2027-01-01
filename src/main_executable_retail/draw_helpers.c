/*
 * draw_helpers.c -- three resident 2D drawing helpers: Font_DrawNumber 8001FC48, PolyFT4_DrawScaledCentered_Exe
 * 8002D68C and Tile_AddRect 8002E96C (Main Executable).
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/draw_helpers.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * In the proof Font_DrawText (8001F970, font_text.c, proven on its own) is a stub whose model logs the text it is
 * given; SetPolyFT4 and SetSemiTrans (PsyQ LIBGPU, memory only, same bytes in every image) run for real.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern u32 *g_PrimNext;                 /* 80052E10: packet allocator */

int  Font_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette, int semi, s16 font, const char *text);  /* 8001F970 */
void SetPolyFT4(void *p);                     /* 8004AE6C */
void SetSemiTrans(void *p, int on);           /* 8004AD9C */

/* Arguments: both routines narrow their u8 / s16 / u16 arguments themselves (andi, sll / sra, lbu / lh / lhu of the
 * stack slots), so the C takes int and casts; the prototypes are (u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette,
 * int semi, s16 font, int value) and (u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut, s16 w, s16 h,
 * u16 tpage, int scale, int semi, u32 *ot).
 *
 * 8001FC48 Font_DrawNumber(r, g, b, x, y, palette, semi, font, value), Likely: the decimal digits of value (a '-'
 * before a negative one) drawn with Font_DrawText; returns its width as s16. Quirks kept: at most 10 digits (an 11th
 * would return 0 without drawing; no int has one), and -0x80000000 stays negative, so its single "digit" is
 * (u8)(-8) + '0' = '(' after the '-'. */
int Font_DrawNumber(int r_, int g_, int b_, int x_, int y_, int palette_, int semi, int font_, int value)
{
    u8 r = (u8)r_, g = (u8)g_, b = (u8)b_;
    s16 x = (s16)x_, y = (s16)y_;
    u16 palette = (u16)palette_;
    s16 font = (s16)font_;
    char text[12];
    int negative = 0, i;
    s16 width = 0;

    if (value < 0) {
        negative = 1;
        value = value < 0 ? -value : value;
    }
    text[11] = 0;
    for (i = 10; i > 0; i--) {
        u8 d = value % 10;

        text[i] = d + '0';
        value /= 10;
        if (value <= 0) {
            if (negative)
                text[--i] = '-';
            width = Font_DrawText(r, g, b, x, y, palette, semi, font, &text[i]);
            break;
        }
    }
    return width;
}

typedef struct { unsigned addr : 24, len : 8; } P_TAG;
#define ADD_PRIM(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))
typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;                             /* 0x28 */

/* 8002D68C PolyFT4_DrawScaledCentered_Exe, Confirmed: a textured quad of w x h texels at scale / 4096 centred on
 * (cx, cy) (each half rounded toward zero: (n + sign) >> 1), tinted r g b; semi != 0 makes it semi-transparent with
 * blend mode semi - 1 in the tpage; linked at the head of *ot. 40-byte POLY_FT4 from g_PrimNext. The command word's
 * and the OT entry's high bytes are kept. */
void PolyFT4_DrawScaledCentered_Exe(int r_, int g_, int b_, int cx_, int cy_, int u_, int v_, int clut_, int w_,
                                    int h_, int tpage_, int scale, int semi, u32 *ot)
{
    u8 r = (u8)r_, g = (u8)g_, b = (u8)b_;
    s16 cx = (s16)cx_, cy = (s16)cy_;
    u8 u = (u8)u_, v = (u8)v_;
    u16 clut = (u16)clut_;
    s16 w = (s16)w_, h = (s16)h_;
    u16 tpage = (u16)tpage_;
    POLY_FT4 *p;
    int width, height, x0, y0, x1, y1;

    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u32 *)(p + 1);
    width = scale * w >> 12;
    x0 = cx - width / 2;
    x1 = x0 + width;
    width = scale * h >> 12;
    y0 = cy - width / 2;
    y1 = y0 + width;
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + w;
    p->v2 = p->v3 = v + h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->x2 = x0;
    p->y1 = y0;
    p->y2 = y1;
    p->x3 = x1;
    p->y3 = y1;
    ADD_PRIM(ot, p);
}

/* 8002E96C Tile_AddRect(rect, colour, ot), Likely: a TILE (x, y, w, h from rect; r g b from colour[0..2]) linked at
 * the head of *ot; colour[3] != 0xFF also makes it semi-transparent and links a DR_TPAGE packet before it (in front:
 * drawn first) selecting blend mode colour[3] (0xE1000600 | mode << 5, not masked: 0..0xFE). */
void Tile_AddRect(const s16 *rect, const u8 *colour, u32 *ot)
{
    u8 *p = (u8 *)g_PrimNext;

    *(u32 *)p = 0x03000000;
    p[7] = 0x60;
    *(s16 *)(p + 8) = rect[0];
    *(s16 *)(p + 10) = rect[1];
    *(s16 *)(p + 12) = rect[2];
    *(s16 *)(p + 14) = rect[3];
    p[4] = colour[0];
    p[5] = colour[1];
    p[6] = colour[2];
    ADD_PRIM(ot, p);
    g_PrimNext = (u32 *)((u8 *)g_PrimNext + 0x10);
    if (colour[3] != 0xFF) {
        u32 mode = 0xE1000600;
        

        p[7] |= 2;
        
        g_PrimNext[0] = 0x01000000;
        mode |= colour[3] << 5;
        g_PrimNext[1] = mode;
        ADD_PRIM(ot, g_PrimNext);
        g_PrimNext += 2;
    }
}

/* 8002EA88 PolyG4_AddRect(rect, c0, c1, c2, c3, ot), Likely: Tile_AddRect with a colour for each corner; the GPU blends between
 * them. Corners: 0 top left, 1 top right, 2 bottom left, 3 bottom right. c0[3] is the blend mode, 0xFF for solid.
 * Its callers are in Pander's stage (BUST2.BIN entries 238 to 240). */
typedef struct { u32 tag; u8 r0, g0, b0, code; s16 x0, y0; u8 r1, g1, b1, pad1; s16 x1, y1;
                 u8 r2, g2, b2, pad2; s16 x2, y2; u8 r3, g3, b3, pad3; s16 x3, y3; } POLY_G4;       /* 0x24 */
void PolyG4_AddRect(const s16 *rect, const u8 *c0, const u8 *c1, const u8 *c2, const u8 *c3, u32 *ot)
{
    POLY_G4 *p = (POLY_G4 *)g_PrimNext;

    p->tag = 0x08000000;
    p->code = 0x38;
    p->x0 = rect[0];
    p->y0 = rect[1];
    p->x1 = rect[0] + rect[2];
    p->y1 = rect[1];
    p->x2 = rect[0];
    p->y2 = rect[1] + rect[3];
    p->x3 = rect[0] + rect[2];
    p->y3 = rect[1] + rect[3];
    p->r0 = c0[0];
    p->g0 = c0[1];
    p->b0 = c0[2];
    p->r1 = c1[0];
    p->g1 = c1[1];
    p->b1 = c1[2];
    p->r2 = c2[0];
    p->g2 = c2[1];
    p->b2 = c2[2];
    p->r3 = c3[0];
    p->g3 = c3[1];
    p->b3 = c3[2];
    ADD_PRIM(ot, p);
    g_PrimNext = (u32 *)((u8 *)g_PrimNext + 0x24);
    if (c0[3] != 0xFF) {
        u32 mode = 0xE1000600;

        p->code |= 2;
        g_PrimNext[0] = 0x01000000;
        mode |= c0[3] << 5;
        g_PrimNext[1] = mode;
        ADD_PRIM(ot, g_PrimNext);
        g_PrimNext += 2;
    }
}

/* 8002D868 PolyFT4_DrawSpriteRotated(r, g, b, x, y, sprite, scale, angle, semi, ot), Likely: a sprite from a sheet, turned by `angle`
 * (4096 = a full turn) around its middle (x, y). With the half sizes w and h each corner is turned by
 *     x' = (cos * w - sin * h) * 8 / 5        y' = sin * w + cos * h
 * The factor 8 / 5 is there because the picture's 512 columns fill the same screen as 320 would: without it a turning
 * square would look narrow. Nothing on the disc calls it. */
typedef struct { u8 unk_00[14], u, v; u16 w, h, clut, tpage; } HudSprite;       /* 0x18 */
extern s16 g_SinTable[];                /* 8004F800: sine * 4096; the cosine starts at [0x400] */
void PolyFT4_DrawSpriteRotated(int r_, int g_, int b_, int x_, int y_, const HudSprite *sprite, int scale, int angle_,
                               int semi, u32 *ot)
{
    u8 r = (u8)r_, g = (u8)g_, b = (u8)b_;
    s16 x = (s16)x_, y = (s16)y_;
    u16 angle = (u16)angle_;
    int w = sprite->w / 2, h = sprite->h / 2;
    int cosine, sine, x0, y0, x1, y1;
    POLY_FT4 *p;

    angle &= 0xFFF;
    cosine = g_SinTable[angle + 0x400];
    sine = g_SinTable[angle];
    x0 = (cosine * w - sine * h) * scale >> 10;
    x0 = x0 * 8 / 5 >> 10;
    y0 = (sine * w + cosine * h) * scale >> 20;
    w = -w;
    x1 = (cosine * w - sine * h) * scale >> 10;
    x1 = x1 * 8 / 5 >> 10;
    y1 = (sine * w + cosine * h) * scale >> 20;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u32 *)(p + 1);
    SetPolyFT4(p);
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->x0 = x - x0;
    p->y0 = y - y0;
    p->u0 = p->u2 = sprite->u;
    p->v0 = p->v1 = sprite->v;
    p->clut = sprite->clut;
    p->x1 = x - x1;
    p->y1 = y - y1;
    p->u1 = p->u3 = sprite->u + sprite->w - 1;
    p->x2 = x + x1;
    p->y2 = y + y1;
    p->v2 = p->v3 = sprite->v + sprite->h - 1;
    p->x3 = x + x0;
    p->y3 = y + y0;
    if (semi) {
        SetSemiTrans(p, 1);
        p->tpage = sprite->tpage | (semi - 1) << 5;
    } else {
        p->tpage = sprite->tpage;
    }
    ADD_PRIM(ot, p);
}
