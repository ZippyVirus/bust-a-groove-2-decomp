/* comet_billboard_body.h -- the bodies of the four billboard routines in BAG2 Comet's stage overlay (stage kind 2;
 * BUST2.BIN entry 233 item 0, DBI_ body 0x928B bytes at 801DB1B8, sha256 11faffe2..508e). A billboard is a flat
 * textured quad that always faces the camera. Each routine projects one point with the GTE and builds a POLY_FT4
 * around it on screen, sized "size / depth": horizontally size * 6.4 / otz, vertically size * 8 / otz, where 6.4 =
 * 4 x 1.6 and 1.6 is the camera's horizontal scale (a pixel of the 512 x 240 mode is 1.6 times taller than wide).
 * They are copies of the executable's Sprite3D_* routines (8002DB48..) that the overlay carries. Two files include
 * this header: comet_billboard.c retail: BILLBOARD_X(n) reads its factor from the WIDESCREEN setting (x 6.4 or x
 * 4.8) Everything else is the retail routine. The including file defines BILLBOARD_X(n) and includes shorty_stage.h
 * (the shared PsyQ types and executable declarations of the stage-overlay decomp). */
#ifndef COMET_BILLBOARD_BODY_H
#define COMET_BILLBOARD_BODY_H

extern s32 g_GeomScreenH;       /* 8006EE84 the GTE projection distance H (0x180) */

/* ot_link (shorty_stage.h), forced inline: with four callers -Os would make it a function of its own, and each
 * routine must fit its own retail range */
static inline __attribute__((always_inline)) void comet_ot_link(u32 *slot, void *p)
{
    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*slot & 0x00FFFFFF);
    *slot = (*slot & 0xFF000000) | ((u32)p & 0x00FFFFFF);
}

/* 801DFD2C: a billboard standing on its point, separate horizontal and vertical scales; OT entry otz - 0x60 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 152 words, 20 bytes shorter. */
void CometBillboard_Base(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                         s32 xscale, s32 yscale, s32 semi, u32 *ot)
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
    p->u2 = p->u0 = u;
    p->v1 = p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + (u8)w - 1;
    p->tpage = tpage;
    p->v3 = p->v2 = v + (u8)h - 1;
    p->clut = clut;
    {
        s16 hw = (s16)(BILLBOARD_X(w * xscale) / otz);
        s16 sx = (s16)sxy, sy = (s16)(sxy >> 16);
        s16 top;

        p->x2 = p->x0 = sx - hw;
        p->x3 = p->x1 = sx + hw;
        top = sy + (s16)((h * yscale * 4) / otz) * -2;
        p->y1 = p->y0 = top;
        p->y3 = p->y2 = sy;
    }
    comet_ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

/* The four corners of a quad centred on (sx, sy), w x h turned by `angle` (4096 = a full turn): corner A = (w, h)
 * rotated, corner B = (-w, h) rotated; the quad is centre - A, centre - B, centre + B, centre + A. Shared by the two
 * turned routines; x through BILLBOARD_X, y x 4 (the vertical 8 / 2: the quad spans -h..h). */
static inline __attribute__((always_inline)) void comet_turned_corners(POLY_FT4 *p, s32 sxy, s32 otz, s16 w, s16 h,
                                                                       s32 scale, u16 angle)
{
    s32 c = g_SinTable[(angle & 0xFFF) + 0x400];
    s32 s = g_SinTable[angle & 0xFFF];
    s16 sx = (s16)sxy, sy = (s16)(sxy >> 16);
    s32 ax = BILLBOARD_X((c * w - s * h) * scale >> 12) / otz;
    s32 ay = (((s * w + c * h) * scale >> 12) << 2) / otz;
    s16 bx = (s16)(BILLBOARD_X((c * -w - s * h) * scale >> 12) / otz);
    s16 by = (s16)((((s * -w + c * h) * scale >> 12) << 2) / otz);

    p->x0 = sx - (s16)ax;
    p->y0 = sy - (s16)ay;
    p->x1 = sx - bx;
    p->y1 = sy - by;
    p->x2 = sx + bx;
    p->y2 = sy + by;
    p->x3 = sx + (s16)ax;
    p->y3 = sy + (s16)ay;
}

/* 801E0744: a billboard centred on its point and turned by `angle` in the screen plane */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 232 words, 92 bytes shorter. */
void CometBillboard_Turned(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                           s32 scale, u16 angle, s32 semi, u32 *ot)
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
    p->u2 = p->u0 = u;
    p->v1 = p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + (u8)w - 1;
    p->tpage = tpage;
    p->clut = clut;
    p->v3 = p->v2 = v + (u8)h - 1;
    comet_turned_corners(p, sxy, otz, w, h, scale, angle);
    comet_ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

/* 801E28A0: the same, with the camera loaded into the GTE first (world-space point) and the texture mirrored in u */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 239 words, 84 bytes shorter. */
void CometBillboard_TurnedCam(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                              s32 scale, u16 angle, s32 semi, u32 *ot)
{
    s32 sxy, depth, flag, otz;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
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
    p->v1 = p->v0 = v;
    p->b0 = b;
    p->u2 = p->u0 = u + (u8)w - 1;
    p->u3 = p->u1 = u;
    p->tpage = tpage;
    p->clut = clut;
    p->v3 = p->v2 = v + (u8)h - 1;
    comet_turned_corners(p, sxy, otz, w, h, scale, angle);
    comet_ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

/* 801E2D68: a billboard standing on its point, sized against the live projection distance H: the depth is first
 * rescaled to d = otz * 0x18000 / H (= otz * 256 at the standard H 0x180), then half width = n * 6.4 * 256 / d */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 164 words, 16 bytes longer. */
void CometBillboard_BaseH(u32 r, u32 g, u32 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, s32 semi, u32 *ot)
{
    s32 sxy, depth, flag, otz, d;
    POLY_FT4 *p;

    otz = RotTransPers(pos, &sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    d = (otz * 0x18000) / g_GeomScreenH;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->u2 = p->u0 = u;
    p->v1 = p->v0 = v;
    p->b0 = b;
    p->u3 = p->u1 = u + (u8)w - 1;
    p->tpage = tpage;
    p->v3 = p->v2 = v + (u8)h - 1;
    p->clut = clut;
    {
        s16 hw = (s16)((BILLBOARD_X(w * scale) << 8) / d);
        s16 sx = (s16)sxy, sy = (s16)(sxy >> 16);
        s16 top;

        p->x2 = p->x0 = sx - hw;
        p->x3 = p->x1 = sx + hw;
        top = sy + (s16)((h * scale * 0x400) / d) * -2;
        p->y1 = p->y0 = top;
        p->y3 = p->y2 = sy;
    }
    comet_ot_link((u32 *)((u8 *)ot + otz * 4 - 0x180), p);
}

#endif
