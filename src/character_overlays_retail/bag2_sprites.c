/*
 * bag2_sprites.c -- two world-space sprite routines that BAG2 USA's character overlays carry as identical copies, one
 * source included by each overlay.c that has them (after it defines CHR(name), its routine-name prefix).
 *
 * RETAIL RECONSTRUCTION (2026-12-06). Compared word by word with every operand masked but registers and shifts, the
 * copies are the same instructions; only their addresses differ:
 *   Billboard  Pander +0x2BB0, Heat +0x2B8C, Comet +0x3624, Sushi Boy +0x3A7C (149 words)
 *   Sprite     Shorty +0x1DC8, Comet +0x3284, Sushi Boy +0x36DC (232 words)
 * Each overlay defines only the ones it has: BAG2_SPRITE_BILLBOARD and / or BAG2_SPRITE_TURNED before the include.
 */

#ifdef BAG2_SPRITE_BILLBOARD
/* A w x h texel sprite standing on the world point pos (bottom centre), as wide as w x scale x 32 / 5 / z and as high
 * as 2 x (h x scale x 4 / z) on screen, linked at its depth into ot (entry otz - 0x60); semi > 0 sets the
 * semi-transparency mode semi - 1. Off the ordering table or with a projection error nothing is drawn. */
void CHR(Billboard)(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale,
                    s32 semi, u32 *ot)
{
    POLY_FT4 *p;
    s16 sxy[2];
    s32 depth, flag, otz, hx, hy;

    otz = RotTransPers(pos, (s32 *)sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    hx = w * scale * 32 / 5 / otz;
    hy = h * scale * 4 / otz;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage = tpage | (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u2 = p->u0 = u;
    p->v1 = p->v0 = v;
    p->u3 = p->u1 = u + w - 1;
    p->v3 = p->v2 = v + h - 1;
    p->tpage = tpage;
    p->clut = clut;
    p->x2 = p->x0 = sxy[0] - hx;
    p->x3 = p->x1 = sxy[0] + hx;
    p->y1 = p->y0 = sxy[1] - 2 * hy;
    p->y3 = p->y2 = sxy[1];
    ADD_PRIM(ot + otz - 0x60, p);
}
#endif

#ifdef BAG2_SPRITE_TURNED
/* A w x h texel sprite centred on the world point pos, turned by `angle` (4096 = a turn) and sized by scale and depth
 * (x stretched by 32 / 5 against y's 4), linked at its depth into ot (entry otz - 0x60). */
void CHR(Sprite)(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale,
                 u16 angle, s32 semi, u32 *ot)
{
    POLY_FT4 *p;
    s16 sxy[2];
    s32 depth, flag, otz, c, s, x1, y1, x2, y2;

    otz = RotTransPers(pos, (s32 *)sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    c = g_SinTable[(angle & 0xFFF) + 0x400];
    s = g_SinTable[angle & 0xFFF];
    x1 = (((c * w - s * h) * scale >> 12) << 5) / 5 / otz;
    y1 = (((s * w + c * h) * scale >> 12) << 2) / otz;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage = tpage | (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->u2 = p->u0 = u;
    p->v1 = p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + w - 1;
    p->tpage = tpage;
    p->clut = clut;
    p->v3 = p->v2 = v + h - 1;
    p->x0 = sxy[0] - x1;
    p->y0 = sxy[1] - y1;
    x2 = (((c * -w - s * h) * scale >> 12) << 5) / 5 / otz;
    p->x1 = sxy[0] - x2;
    y2 = (((s * -w + c * h) * scale >> 12) << 2) / otz;
    p->y1 = sxy[1] - y2;
    p->x2 = sxy[0] + x2;
    p->y2 = sxy[1] + y2;
    p->x3 = sxy[0] + x1;
    p->y3 = sxy[1] + y1;
    ADD_PRIM(ot + otz - 0x60, p);
}
#endif
