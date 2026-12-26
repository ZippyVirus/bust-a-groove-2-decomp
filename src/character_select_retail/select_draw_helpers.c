/* Retail USA Character Select (BUST2.BIN entry 5): drawing and motion helpers. */
#include "bag2_select_externals.h"

extern s8 PortraitWaveOffsets[32];            /* 80096C9C */

#define APPLY_SEMI(prim, tpage, semi)                     \
    do {                                                  \
        if ((semi) != 0) {                                \
            SetSemiTrans((prim), 1);                      \
            (tpage) |= (u16)(((semi) - 1) * 0x20);        \
        }                                                 \
    } while (0)

/* Queue the draw-mode packet that selects a primitive's blend mode, at the current packet pointer. */
#define ADD_BLEND_MODE(ot, semi)                          \
    {                                                     \
        u32 mode = 0xE1000600;                            \
        g_PrimNext[0] = 0x01000000;                       \
        mode |= ((semi) - 1) * 0x20;                      \
        g_PrimNext[1] = mode;                             \
        OT_LINK(ot, g_PrimNext);                          \
        g_PrimNext += 2;                                  \
    }

static void link_blend_mode(u32 *ot, int semi)
{
    u32 *p = g_PrimNext;
    p[0] = 0x01000000;
    p[1] = ((semi - 1) * 0x20) | 0xE1000600;
    OT_LINK(ot, p);
    g_PrimNext = p + 2;
}

__attribute__((noinline)) static void ot_link_pair(u32 *ot, void *prim, void *mode)
{
    OT_LINK(ot, prim);
    OT_LINK(ot, mode);
}

int PolyFT4_DrawRect(u8 r, u8 g, u8 b, int x0, int y0, int x1, int y1,
                     u8 u, u8 v, u16 clut, s16 tw, s16 th, u16 tpage, int semi, u32 *ot)
{
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += 10;
    SetPolyFT4(p);
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->u0 = u;      p->v0 = v;
    p->u1 = u + tw; p->v1 = v;
    p->u2 = u;      p->v2 = v + th;
    p->u3 = u + tw; p->v3 = v + th;
    p->clut = clut;
    if (semi != 0) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) * 0x20;
    }
    p->tpage = tpage;
    p->x0 = x0; p->y0 = y0;  p->x1 = x1; p->y1 = y0;
    p->x2 = x0; p->y2 = y1;  p->x3 = x1; p->y3 = y1;
    OT_LINK(ot, p);
    return 1;
}

int Tile_Draw(u8 r, u8 g, u8 b, int x, int y, int w, int h, int semi, u32 *ot)
{
    TILE *t;
    u32 *p = g_PrimNext;

    t = (TILE *)p;
    p += 4;
    g_PrimNext = p;
    SetTile(t);
    t->r0 = r; t->g0 = g; t->b0 = b;
    t->x0 = x; t->y0 = y; t->w = w; t->h = h;
    OT_LINK(ot, t);
    if (semi != 0) {
        t->code |= 2;
        ADD_BLEND_MODE(ot, semi);
    }
    return 1;
}

int LineG2_Draw(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1,
                s16 x0, s16 y0, s16 x1, s16 y1, int semi, u32 *ot)
{
    LINE_G2 *l;
    u32 *p = g_PrimNext;

    l = (LINE_G2 *)p;
    p += 5;
    g_PrimNext = p;
    SetLineG2(l);
    l->r0 = r0; l->g0 = g0; l->b0 = b0;
    l->r1 = r1; l->g1 = g1; l->b1 = b1;
    l->x0 = x0; l->y0 = y0; l->x1 = x1; l->y1 = y1;
    OT_LINK(ot, l);
    if (semi != 0) {
        l->code |= 2;
        ADD_BLEND_MODE(ot, semi);
    }
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 130 words, 44 bytes longer. */
void PolyFT4_DrawScaledCentered(u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut,
                                s16 w, s16 h, u16 tpage, int scale, int semi, u32 *ot)
{
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
    int sw = (scale * w) >> 12, sh = (scale * h) >> 12;
    s16 x0 = cx - sw / 2, y0 = cy - sh / 2;
    s16 x1 = x0 + sw, y1 = y0 + sh;

    g_PrimNext += 10;
    SetPolyFT4(p);
    APPLY_SEMI(p, tpage, semi);
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->u0 = u; p->v0 = v;       p->u1 = u + w; p->v1 = v;
    p->u2 = u; p->v2 = v + h;   p->u3 = u + w; p->v3 = v + h;
    p->tpage = tpage; p->clut = clut;

    p->x0 = x1; p->y0 = y0;  p->x1 = x0; p->y1 = y0;
    p->x2 = x1; p->y2 = y1;  p->x3 = x0; p->y3 = y1;
    OT_LINK(ot, p);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 204 words, 48 bytes longer. */
void PolyFT4_DrawRotScaled(u8 r, u8 g, u8 b, s16 cx, s16 cy, u8 u, u8 v, u16 clut,
                           s16 w, s16 h, u16 tpage, int scale, u16 angle, int semi, u32 *ot)
{
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
    int c = g_SinTable[(angle & 0xFFF) + 0x400];
    int s = g_SinTable[angle & 0xFFF];
    s16 ax = (s16)(((((c * w - s * h) * scale) >> 15) << 3) / 5 >> 10);
    s16 ay = (s16)(((s * w + c * h) * scale) >> 25);
    s16 bx = (s16)(((((c * -w - s * h) * scale) >> 15) << 3) / 5 >> 10);
    s16 by = (s16)(((s * -w + c * h) * scale) >> 25);

    g_PrimNext += 10;
    SetPolyFT4(p);
    APPLY_SEMI(p, tpage, semi);
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->u0 = u; p->v0 = v;
    p->u1 = u + (u8)((w * 0x1999) >> 12) - 1; p->v1 = v;
    p->u2 = u; p->v2 = v + (u8)h - 1;
    p->u3 = p->u1; p->v3 = p->v2;
    p->tpage = tpage; p->clut = clut;
    p->x0 = cx - ax; p->y0 = cy - ay;
    p->x1 = cx - bx; p->y1 = cy - by;
    p->x2 = cx + bx; p->y2 = cy + by;
    p->x3 = cx + ax; p->y3 = cy + ay;
    OT_LINK(ot, p);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 136 words, 24 bytes shorter. */
int Sprite_DrawWaveStrips(u8 r, u8 g, u8 b, s16 x, int y, u8 u, int v, u16 clut, u16 w,
                          int h, u16 tpage, int semi, int strips, int amplitude, u32 *ot)
{
    int strip_h = h / strips;
    u32 wave = (u32)g_SelectFrameCounter;

    y += strip_h / 2;
    while (strips-- > 0) {
        u32 *pk = g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)pk;
        SPRT *s = (SPRT *)(pk + 2);
        u16 tp = tpage;
        g_PrimNext = pk + 7;
        SetSprt(s);
        if (semi != 0) {
            SetSemiTrans(s, 1);
            tp = tpage | (u16)((semi - 1) * 0x20);
        }
        s->r0 = r; s->g0 = g; s->b0 = b;
        s->x0 = x + PortraitWaveOffsets[wave] * (s16)(amplitude >> 1);
        s->y0 = (s16)y;
        s->u0 = u; s->v0 = (u8)v;
        s->clut = clut;
        s->w = w; s->h = (s16)strip_h;
        wave = (wave + 1) & 31;
        SetDrawTPage(mode, 1, 1, tp);
        ot_link_pair(ot, s, mode);
        y += strip_h;
        v += strip_h;
    }
    return 1;
}

int Motion_AccelToward(s16 *pos, s16 *vel, s16 *target, s16 ax, s16 ay)
{
    vel[0] += ax - ax * (((target[0] - pos[0]) >> 14) & 2);
    vel[1] += ay - ay * (((target[1] - pos[1]) >> 14) & 2);
    return 1;
}

int Motion_EaseToward(s16 *pos, s16 *target)
{
    int dx = (target[0] - pos[0]) >> 2;
    int dy;
    pos[0] += (s16)dx;
    dy = (target[1] - pos[1]) >> 2;
    pos[1] += (s16)dy;
    return dx + dy;
}

int Motion_DecayVelocity(s16 *vel)
{
    if (vel[0] != 0) vel[0] = vel[0] - (1 - ((vel[0] >> 14) & 2));
    if (vel[1] != 0) vel[1] = vel[1] - (1 - ((vel[1] >> 14) & 2));
    return 1;
}
