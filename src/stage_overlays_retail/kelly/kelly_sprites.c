/*
 * kelly_sprites.c -- the quads the effects of BAG2 Kelly's stage are drawn with (BUST2.BIN entry 236 item 0, 801DB1B8).
 * Each takes `bias`, a number of ordering-table entries that moves the quad nearer (below 0) or farther. Retail
 * reconstruction.
 *
 *   801DE7A8  KellySprite_Draw    a billboard centred on its point, own scales for width and height
 *   801E5620  KellyWall_Draw      an upright quad between two points
 *   801E588C  KellyPanel_Draw     an upright quad that faces along z
 *   801E5AF8  KellySprite_DrawH   a billboard sized against the live projection distance
 */
#include "kelly_stage.h"

extern s32 g_GeomScreenH;                   /* 8006EE84 distance from the eye to the picture */

void KellySprite_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                      s32 xscale, s32 yscale, s32 semi, s32 bias, u32 *ot)          /* 801DE7A8 */
{
    SVECTOR sxy;
    s32 depth, flag;
    s32 otz, hw, hh;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        hw = (w * xscale * 32) / 5 / otz;
        hh = (h * yscale * 4) / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 =     p->u2 = u;
        p->v0 =     p->v1 = v;
        p->clut = clut;
        p->u1 =     p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 =     p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh;
        p->y2 = p->y3 = sxy.vy + hh;
        addPrim(ot + otz + bias - 0x60, p);
    }
}

#define QUAD_OUT                                                                                     \
    p->r0 = r;                                                                                       \
    p->g0 = g;                                                                                       \
    p->b0 = b;                                                                                       \
    setUVWH(p, u, v, uw, vh);                                                                        \
    p->clut = clut;                                                                                  \
    p->tpage = tpage;                                                                                \
    p->x0 = xy[0].vx;                                                                                \
    p->y0 = xy[0].vy;                                                                                \
    p->x1 = xy[1].vx;                                                                                \
    p->y1 = xy[1].vy;                                                                                \
    p->x2 = xy[2].vx;                                                                                \
    p->y2 = xy[2].vy;                                                                                \
    p->x3 = xy[3].vx;                                                                                \
    p->y3 = xy[3].vy;

s32 KellyWall_Draw(u8 r, u8 g, u8 b, SVECTOR *from, SVECTOR *to, u8 u, u8 v, u16 clut, s16 uw, s16 vh, u16 tpage,
                   s32 semi, s32 bias, u32 *ot)                         /* 801E5620 */
{
    SVECTOR c[4];
    DVECTOR xy[4];
    s32 depth, flag, otz;
    POLY_FT4 *p;

    setVector(&c[0], from->vx, from->vy, from->vz);
    setVector(&c[1], to->vx, from->vy, to->vz);
    setVector(&c[2], from->vx, to->vy, from->vz);
    setVector(&c[3], to->vx, to->vy, to->vz);
    otz = RotTransPers4(&c[0], &c[1], &c[2], &c[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3],
                        &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        QUAD_OUT
        addPrim(ot + otz + bias - 0x60, p);
    }
    return 1;
}

s32 KellyPanel_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 uw, s16 vh, u16 tpage,
                    s32 w, s32 h, s32 semi, s32 bias, u32 *ot)          /* 801E588C */
{
    SVECTOR c[4];
    DVECTOR xy[4];
    s32 depth, flag, otz;
    POLY_FT4 *p;

    setVector(&c[0], pos->vx, pos->vy, pos->vz);
    setVector(&c[1], pos->vx + w, pos->vy, pos->vz);
    setVector(&c[2], pos->vx, pos->vy - h, pos->vz);
    setVector(&c[3], pos->vx + w, pos->vy - h, pos->vz);
    otz = RotTransPers4(&c[0], &c[1], &c[2], &c[3], (s32 *)&xy[0], (s32 *)&xy[1], (s32 *)&xy[2], (s32 *)&xy[3],
                        &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        QUAD_OUT
        addPrim(ot + otz + bias - 0x60, p);
    }
    return 1;
}

void KellySprite_DrawH(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                       s32 scale, s32 semi, s32 bias, u32 *ot)          /* 801E5AF8 */
{
    SVECTOR sxy;
    s32 depth, flag;
    s32 otz, d, hw, hh;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if ((u32)(otz - 0x60 + bias) < 0x1000 && flag >= 0) {
        d = (otz * 0x18000) / g_GeomScreenH;
        hw = (((w * scale * 32) / 5) << 8) / d;
        hh = (h * scale * 0x400) / d;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 =     p->u2 = u;
        p->v0 =     p->v1 = v;
        p->clut = clut;
        p->u1 =     p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 =     p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - hw;
        p->x1 = p->x3 = sxy.vx + hw;
        p->y0 = p->y1 = sxy.vy - hh;
        p->y2 = p->y3 = sxy.vy + hh;
        addPrim(ot + otz + bias - 0x60, p);
    }
}
