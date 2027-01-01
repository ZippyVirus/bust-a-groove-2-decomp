/*
 * shared/sprite_standing.c -- a picture that stands on a point of the stage. Comet and Sushi Boy have it, word for word.
 *
 * Draws a w x h texel picture with the middle of its lower edge at the world point `at`. `scale` and the depth give its
 * size, `semi` the blending, as in sprite_turned.c. The matrix must be set.
 */
void OWN(SpriteStanding)(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi,
                         u32 *ot)
{
    DVECTOR screen;
    s32 p, flag, depth, x, y;
    POLY_FT4 *poly;

    depth = RotTransPers(at, &screen, &p, &flag);
    if (depth - 0x60 >= 0x1000u || flag < 0)
        return;
    x = (w * scale << 5) / 5 / depth;
    y = (h * scale << 2) / depth;
    poly = (*(POLY_FT4 **)&g_PrimNext)++;
    SetPolyFT4(poly);
    if (semi != 0) {
        SetSemiTrans(poly, 1);
        tpage |= (semi - 1) << 5;
    }
    setRGB0(poly, r, g, b);
    poly->u0 = poly->u2 = u;
    poly->v0 = poly->v1 = v;
    poly->clut = clut;
    poly->u1 = poly->u3 = u + w - 1;
    poly->tpage = tpage;
    poly->v2 = poly->v3 = v + h - 1;
    poly->x0 = poly->x2 = screen.vx - x;
    poly->x1 = poly->x3 = screen.vx + x;
    poly->y0 = poly->y1 = screen.vy - y * 2;
    poly->y2 = poly->y3 = screen.vy;
    addPrim(ot + depth - 0x60, poly);
}
