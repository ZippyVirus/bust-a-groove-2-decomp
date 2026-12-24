/* shorty_billboard_body.h -- the bodies of Shorty's two live billboard routines, ShortyBillboard_Base (801E0094)
 * and ShortyBillboard_Rolled (801E3AFC). Two files include it: shorty_stage_panels.c retail: BILLBOARD_X(n) reads
 * its factor from the WIDESCREEN setting (x 6.4 or x 4.8) Everything else, including the order of every store, is
 * the retail routine. The size formula and a worked example are in shorty_stage_panels.c's top comment. The
 * including file defines BILLBOARD_X(n): the screen-space x offset for a pre-scaled size n (n * 6.4 in retail). */
#ifndef SHORTY_BILLBOARD_BODY_H
#define SHORTY_BILLBOARD_BODY_H

/* 801E0094: a billboard standing on its point (see shorty_stage_panels.c for the size formula), OT entry otz - 0x60 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 149 words, 8 bytes shorter. */
void ShortyBillboard_Base(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, s32 semi, u32 *ot)
{
    s32 sxy, depth, flag, otz;
    POLY_FT4 *p;

    otz = RotTransPers(pos, &sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->u2 = u;
    p->u0 = u;
    p->v1 = v;
    p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + (u8)w - 1;
    p->tpage = tpage;
    p->v3 = p->v2 = v + (u8)h - 1;
    p->clut = clut;
    {
        s16 hw = (s16)(BILLBOARD_X(w * scale) / otz);
        s16 sx = (s16)sxy, sy = (s16)(sxy >> 16);
        s16 top;

        p->x2 = p->x0 = sx - hw;
        p->x3 = p->x1 = sx + hw;
        top = sy + (s16)((h * scale * 4) / otz) * -2;
        p->y1 = p->y0 = top;
        p->y3 = p->y2 = sy;
    }
    ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

/* 801E3AFC: a billboard spanned between two points (top and base), its width turned by the camera roll */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 258 words, 20 bytes longer. */
void ShortyBillboard_Rolled(u32 r, u32 g, u32 b, SVECTOR *top, SVECTOR *base, u8 u, u8 v, u16 clut, s16 w, s16 h,
                            u16 tpage, s32 scale, s32 semi, u32 *ot, u8 flip)
{
    s32 sxy0, sxy1, depth, flag, otz;
    s32 cr, sr, ax, ay, bx, by;
    POLY_FT4 *p;
    u8 cu, cv;

    otz = RotTransPers3(top, base, base, &sxy0, &sxy1, &sxy1, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    cr = g_SinTable[(g_CameraRoll & 0xFFF) + 0x400];
    sr = g_SinTable[g_CameraRoll & 0xFFF];
    ax = BILLBOARD_X((cr * w - sr * h) * scale >> 12) / otz;
    ay = (((sr * w + cr * h) * scale >> 12) << 2) / otz;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->u2 = u;
    p->u0 = u;
    p->v1 = v;
    p->v0 = v;
    p->b0 = b;
    cu = u + (u8)w - 1;
    cv = v + (u8)h - 1;
    p->u3 = p->u1 = cu;
    p->tpage = tpage;
    p->v3 = p->v2 = cv;
    p->clut = clut;
    if (flip == 1) {
        p->u2 = p->u0 = cu;
        p->u3 = p->u1 = u;
        p->clut = clut;
    }
    p->x0 = (s16)sxy0 - (s16)ax;
    p->y0 = (s16)(sxy0 >> 16) - (s16)ay;
    bx = BILLBOARD_X((cr * -w - sr * h) * scale >> 12) / otz;
    p->x1 = (s16)sxy0 - (s16)bx;
    by = (((sr * -w + cr * h) * scale >> 12) << 2) / otz;
    p->y1 = (s16)(sxy0 >> 16) - (s16)by;
    p->x2 = (s16)sxy1 + (s16)bx;
    p->y2 = (s16)(sxy1 >> 16) + (s16)by;
    p->x3 = (s16)sxy1 + (s16)ax;
    p->y3 = (s16)(sxy1 >> 16) + (s16)ay;
    ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

#endif
