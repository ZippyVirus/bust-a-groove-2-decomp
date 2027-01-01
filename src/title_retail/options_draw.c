/* Retail USA Title and Options: the drawing helpers of the options screen and the volume sliders' input.
 *
 * A packet is taken from g_PrimNext and linked at the head of an ordering table entry, so what is linked first lies on
 * top. Every caller therefore draws the front first and the background last. */
#include "bag2_options.h"

/* 800979C8: a source_w x source_h picture drawn w x h. `centered` keeps the middle of its bottom edge in place. */
void Options_DrawScaled(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 source_w, s16 source_h, s16 w, s16 h,
                        u16 tpage, int semi, int centered, u32 *ot)
{
    POLY_FT4 *p;

    if (centered) {
        x = x + (source_w >> 1) - (w >> 1);
        y = y + source_h - h;
    }
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4) / 4;
    SetPolyFT4(p);
    if (semi != 0) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) * 0x20;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + source_w;
    p->v2 = p->v3 = v + source_h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    OT_LINK(ot, p);
}

/* 80097BBC: a flat rectangle in the front (on_top) or back ordering table. */
void Options_DrawSolidRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 on_top)
{
    POLY_F4 *p = (POLY_F4 *)g_PrimNext;
    u32 *ot;

    g_PrimNext = (u32 *)(p + 1);
    SetPolyF4(p);
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + w;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + h;
    SetSemiTrans(p, 0);
    if (on_top == 0) {
        OT_LINK(g_OrderingTable, p);
    } else {
        OT_LINK(g_OrderingTableTop, p);
    }
}

/* 80097CEC: a blended rectangle and its draw-mode packet; blend_mode - 1 is the GPU's mode. The second link names the
 * packet as p + 1: written as `mode`, the address is not taken from p and 25 rows differ. */
void Options_DrawBlendRect(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 blend_mode, u8 on_top)
{
    POLY_F4 *p = (POLY_F4 *)g_PrimNext;
    u32 *next = (u32 *)p;

    next += 6;
    g_PrimNext = next + 2;
    SetPolyF4(p);

    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->x0 = p->x2 = x;
    p->x1 = p->x3 = x + w;
    p->y0 = p->y1 = y;
    p->y2 = p->y3 = y + h;
    SetSemiTrans(p, 1);
    SetDrawTPage(next, 1, 1, (blend_mode - 1) * 0x20);
    if (on_top == 0) {
        OT_LINK(g_OrderingTable, p);
        OT_LINK(g_OrderingTable, (p + 1));
    } else {
        OT_LINK(g_OrderingTableTop, p);
        OT_LINK(g_OrderingTableTop, (p + 1));
    }
}

/* 800963D0: the rounded panel behind a menu, and its shadow 6 right and 3 down. */
void Options_DrawPanel(void)
{
    Options_DrawPanelLayer(0, 0, 0);
    Options_DrawPanelLayer(6, 3, 1);
}

/* 80096408: four 16 x 16 corners and five rectangles between them. */
#define CORNER g_OptionsSprites[7]
void Options_DrawPanelLayer(int x, int y, int shadow)
{
    int r, g, b, palette;

    if (shadow == 0) {
        r = 27;
        g = 27;
        b = 27;
        palette = 0;
    } else {
        r = 18;
        g = 18;
        b = 18;
        palette = 2;
    }
    SPRITE_ADD(CORNER, 0x80, 0x80, 0x80, x + 42, y + 49, CORNER.u, CORNER.v, CORNER.clut + palette * 64, 16, 16);
    SPRITE_ADD(CORNER, 0x80, 0x80, 0x80, x + 42, y + 184, CORNER.u, CORNER.v + 16, CORNER.clut + palette * 64, 16, 16);
    SPRITE_ADD(CORNER, 0x80, 0x80, 0x80, x + 413, y + 49, CORNER.u + 16, CORNER.v, CORNER.clut + palette * 64, 16, 16);
    SPRITE_ADD(CORNER, 0x80, 0x80, 0x80, x + 413, y + 184, CORNER.u + 16, CORNER.v + 16, CORNER.clut + palette * 64, 16, 16);
    Options_DrawSolidRect(r << 3, g << 3, b << 3, x + 58, y + 65, 355, 119, 0);
    Options_DrawSolidRect(r << 3, g << 3, b << 3, x + 58, y + 49, 355, 16, 0);
    Options_DrawSolidRect(r << 3, g << 3, b << 3, x + 58, y + 184, 355, 16, 0);
    Options_DrawSolidRect(r << 3, g << 3, b << 3, x + 42, y + 65, 16, 119, 0);
    Options_DrawSolidRect(r << 3, g << 3, b << 3, x + 413, y + 65, 16, 119, 0);
}

/* 80095C6C: the page's title. The memory card page has a picture of its own. */
#define HEADING_ADD(image, menu)                                                                                     \
    SPRITE_ADD(image, 0x80, 0x80, 0x80, g_OptionsHeadingPos[menu].x, g_OptionsHeadingPos[menu].y,                    \
               (image).u + g_OptionsHeadingTexture[menu].x, (image).v + g_OptionsHeadingTexture[menu].y, (image).clut, \
               g_OptionsHeadingSize[menu].x, g_OptionsHeadingSize[menu].y)
void Options_DrawHeading(int menu)
{
    if (menu != 2) {
        HEADING_ADD(g_OptionsSprites[0], menu);
    } else {
        HEADING_ADD(g_OptionsSprites[11], 2);
    }
}

/* 800972B4: the bar and one 4-pixel segment, 5 apart, for each step of `value`. */
#define BAR g_OptionsSprites[4]
void Options_DrawSlider(int x, int y, u8 value, u8 palette)
{
    int i;

    SPRITE_ADD(BAR, 0x80, 0x80, 0x80, x, y, BAR.u, BAR.v, BAR.clut + palette * 64, 177, 16);
    for (i = 0; i < value; i++) {
        SPRITE_ADD(BAR, 0x80, 0x80, 0x80, x + 12 + i * 5, y + 3, BAR.u + 180, BAR.v, BAR.clut + palette * 64, 4, 10);
    }
}

/* 80097054: Left and Right move a volume, held ones on every 4th frame after 20. Music goes 0..127 in steps of 4,
 * effects 0..0x1000 in steps of 0x80. */
#define SLIDER_DOWN                         \
    if (which == 0) {                       \
        g_BgmVolume -= 4;                   \
        if (g_BgmVolume > 250)              \
            g_BgmVolume = 0;                \
    } else {                                \
        g_SeVolume -= 0x80;                 \
        if ((s16)g_SeVolume <= 0)           \
            g_SeVolume = 0;                 \
    }
#define SLIDER_UP                           \
    if (which == 0) {                       \
        g_BgmVolume += 4;                   \
        if ((s8)g_BgmVolume < 0)            \
            g_BgmVolume = 127;              \
    } else {                                \
        g_SeVolume += 0x80;                 \
        if ((s16)g_SeVolume > 0x1000)       \
            g_SeVolume = 0x1000;            \
    }
#define SUM(field, bit) ((g_PadWords[0].field & (bit)) + (g_PadWords[1].field & (bit)))
void Options_SliderInput(int which)
{
    int down = SUM(pressed, 0x8000);
    int down_held = SUM(held, 0x8000);
    int up = SUM(pressed, 0x2000);
    int up_held = SUM(held, 0x2000);

    if (down) {
        SLIDER_DOWN
        g_SoundRepeat[4] = 0;
    } else if (down_held) {
        if (++g_SoundRepeat[4] > 20 && !(g_OptionsFrame & 3)) {
            SLIDER_DOWN
        }
    } else {
        g_SoundRepeat[4] = 0;
    }
    if (up) {
        SLIDER_UP
        g_SoundRepeat[5] = 0;
    } else if (up_held) {
        if (++g_SoundRepeat[5] > 20 && !(g_OptionsFrame & 3)) {
            SLIDER_UP
        }
    } else {
        g_SoundRepeat[5] = 0;
    }
}
