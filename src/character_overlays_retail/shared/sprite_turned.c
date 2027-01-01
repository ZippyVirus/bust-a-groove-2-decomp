/*
 * shared/sprite_turned.c -- a picture in the stage, turned by an angle. Shorty has it, and so have Comet and Sushi Boy, word
 * for word.
 *
 * Draws a w x h texel picture with its centre at the world point `at`. `angle`: 4096 = a turn. `scale` and the depth give
 * its size; x is stretched by 32/5 against 4 for y, because the screen is 512 wide and 240 high. semi: 0 = opaque, else the
 * blend mode + 1. Nothing is drawn when the point is off the ordering table. The matrix must be set.
 */
void OWN(SpriteTurned)(u8 r, u8 g, u8 b, SVECTOR *at, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, u16 angle,
                       s32 semi, u32 *ot)
{
    DVECTOR screen;
    s32 p, flag, depth, c, s, x0, y0, x1, y1;
    POLY_FT4 *poly;

    depth = RotTransPers(at, &screen, &p, &flag);
    if (depth - 0x60 >= 0x1000u || flag < 0)
        return;
    c = g_SinTable[(angle & 0xFFF) + 0x400];
    s = g_SinTable[angle & 0xFFF];
    x0 = (c * w - s * h) * scale >> 12;
    y0 = (s * w + c * h) * scale >> 12;
    x1 = (c * -w - s * h) * scale >> 12;
    y1 = (s * -w + c * h) * scale >> 12;
    x0 = (x0 << 5) / 5 / depth;
    y0 = (y0 << 2) / depth;
    x1 = (x1 << 5) / 5 / depth;
    y1 = (y1 << 2) / depth;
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
    poly->v2 = poly->v3 = v + h - 1;
    poly->tpage = tpage;
    poly->x0 = screen.vx - x0;
    poly->y0 = screen.vy - y0;
    poly->x1 = screen.vx - x1;
    poly->y1 = screen.vy - y1;
    poly->x2 = screen.vx + x1;
    poly->y2 = screen.vy + y1;
    poly->x3 = screen.vx + x0;
    poly->y3 = screen.vy + y0;
    addPrim(ot + depth - 0x60, poly);
}
