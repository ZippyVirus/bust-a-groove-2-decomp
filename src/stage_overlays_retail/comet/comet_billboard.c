/* comet_billboard.c -- BAG2 Comet's stage overlay (stage kind 2, BUST2.BIN entry 233 item 0): its four billboard
 * routines as retail builds them. The size formula: half width = n * 6.4 / otz with n = w * scale (pre-scaled
 * texels), height = h * scale * 8 / otz. The compiler turned "(n << 5) / 5" into a multiply by 0x66666667 (lui/ori
 * pairs at 801DFDC0/D4, 801E082C/30, 801E29A4/A8, 801E2E2C/34). Worked example: w = 32, scale 0x94 = 148, otz
 * 1,024: n = 4,736; 4,736 * 6.4 = 30,310; / 1,024 = 29 px half width. Callers (retail): Base from 801DFCE8
 * (801DFBC8), Turned from 801DDBD4 (801DD9E8) and 801DDCBC (801DDC10), TurnedCam from 801DF274 (801DF084), BaseH
 * from 801DCEC8 (801DCC9C). */
#include "../shorty/shorty_stage.h"

extern s32 g_GeomScreenH;       /* 8006EE84 the GTE projection distance H (0x180) */

/* 801DFD2C: a billboard standing on its point, separate horizontal and vertical scales; OT entry otz - 0x60 */
void CometBillboard_Base(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 xscale, s32 yscale, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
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
        p->y0 = p->y1 = sxy.vy - hh * 2;
        p->y2 = p->y3 = sxy.vy;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E0744: a billboard centred on its point and turned by `angle` in the screen plane */
void CometBillboard_Turned(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, u16 angle, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, c, s, ax, ay, bx, by;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        c = COS(angle);
        s = SIN(angle);
        ax = (c * w - s * h) * scale >> 12;
        ay = (s * w + c * h) * scale >> 12;
        bx = (c * -w - s * h) * scale >> 12;
        by = (s * -w + c * h) * scale >> 12;
        ax = ax * 32 / 5 / otz;
        ay = ay * 4 / otz;
        bx = bx * 32 / 5 / otz;
        by = by * 4 / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 =         p->u2 = u;
        p->v0 =         p->v1 = v;
        p->clut = clut;
        p->u1 =         p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 =         p->v3 = v + h - 1;
        p->x0 = sxy.vx - ax;
        p->y0 = sxy.vy - ay;
        p->x1 = sxy.vx - bx;
        p->y1 = sxy.vy - by;
        p->x2 = sxy.vx + bx;
        p->y2 = sxy.vy + by;
        p->x3 = sxy.vx + ax;
        p->y3 = sxy.vy + ay;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E28A0: the same, with the camera loaded into the GTE first (world-space point) and the texture mirrored in u */
void CometBillboard_TurnedCam(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, u16 angle, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, c, s, ax, ay, bx, by;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
        c = COS(angle);
        s = SIN(angle);
        ax = (c * w - s * h) * scale >> 12;
        ay = (s * w + c * h) * scale >> 12;
        bx = (c * -w - s * h) * scale >> 12;
        by = (s * -w + c * h) * scale >> 12;
        ax = ax * 32 / 5 / otz;
        ay = ay * 4 / otz;
        bx = bx * 32 / 5 / otz;
        by = by * 4 / otz;
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        if (semi != 0) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->u0 =         p->u2 = u + w - 1;
        p->v0 =         p->v1 = v;
        p->clut = clut;
        p->u1 =         p->u3 = u;
        p->tpage = tpage;
        p->v2 =         p->v3 = v + h - 1;
        p->x0 = sxy.vx - ax;
        p->y0 = sxy.vy - ay;
        p->x1 = sxy.vx - bx;
        p->y1 = sxy.vy - by;
        p->x2 = sxy.vx + bx;
        p->y2 = sxy.vy + by;
        p->x3 = sxy.vx + ax;
        p->y3 = sxy.vy + ay;
        addPrim(&ot[otz - 0x60], p);
    }
}

/* 801E2D68: a billboard standing on its point, sized against the live projection distance H: the depth is first
 * rescaled to d = otz * 0x18000 / H (= otz * 256 at the standard H 0x180), then half width = n * 6.4 * 256 / d */
void CometBillboard_BaseH(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                          s32 scale, s32 semi, u32 *ot)
{
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s32 otz, d, hw, hh;
    POLY_FT4 *p;

    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if (otz - 0x60 >= 0 && otz - 0x60 < 0x1000 && flag >= 0) {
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
        p->y0 = p->y1 = sxy.vy - hh * 2;
        p->y2 = p->y3 = sxy.vy;
        addPrim(&ot[otz - 0x60], p);
    }
}
