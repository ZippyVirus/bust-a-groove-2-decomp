/*
 * sprite3d.c -- the six billboard routines (main executable): Sprite3D_DrawFT4 8002DDE4, Sprite3D_DrawFT4Cam
 * 8002DB48, Sprite3D_DrawFT4Mirror 8002E064, Sprite3D_DrawFT4Base 8002E2E4, Sprite3D_DrawFT4Rotated 8002E580,
 * Sprite3D_DrawFT4Standing 8002EC64.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/sprite3d.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * A camera-facing textured quad (POLY_FT4 from g_PrimNext) at a 3D point, depth-sorted into the main OT at
 * otz - 0x60. Skipped when otz is outside 0x60..0x105F or RotTransPers' FLAG is negative (any GTE error).
 *   d          = otz * 3 << 15 / g_GeomScreenH
 *   half width = ((w * scale) << 5) / 5 << 8 / d       (/ 5 is the multiply by 0x66666667 and the sign fix)
 *   half height= ((h * scale) << 10) / d                (so the width is 1.6 x the height: the pixel aspect)
 * Cam/Base/Rotated first load g_CameraView into the GTE (rotation and translation); FT4 and Mirror use whatever the
 * caller loaded. Mirror swaps u0/u1; Base anchors the quad at its bottom edge (top = sy - 2 hh, bottom = sy);
 * Rotated turns the half extents by g_SinTable[angle & 0xFFF] / [+ 0x400].
 * Retail quirks kept: u + w - 1 / v + h - 1 are byte stores; sx/sy are read back as u16 and the corners stored as 16
 * bits; the OT slot is ot[otz] - 0x180 bytes (ot - 0x60 entries); the packet is allocated before semi-transparency.
 */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

extern MATRIX g_CameraView;                         /* 8005E4D0 */
extern s32 g_CameraRoll;                               /* 8005E560 4096 = a full turn */
extern s32 g_GeomScreenH;                           /* 8006EE84 */
extern u8 *g_PrimNext;                              /* 80052E10 */
extern s16 g_SinTable[];                            /* 8004F800: sin, then cos at +0x400 */
void SetRotMatrix(const MATRIX *m);                 /* 80045F4C */
void SetTransMatrix(const MATRIX *m);               /* 80045FDC */
s32 RotTransPers(const SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);   /* 800460AC */
void SetPolyFT4(void *p);                           /* 8004AE6C */
void SetSemiTrans(void *p, s32 abe);                /* 8004AD9C */

typedef struct { unsigned addr : 24, len : 8; } P_TAG;
#define addPrim(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))
typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;                             /* 0x28 */

/* The parameters at the widths the routine uses. */
#define SPRITE3D_ARGS \
    u8 r = (u8)r_, g = (u8)g_, b = (u8)b_, u = (u8)u_, v = (u8)v_; \
    u16 clut = (u16)clut_; \
    s16 w = (s16)w_, h = (s16)h_; \
    u16 tpage = (u16)tpage_

/* The four axis-aligned routines repeat this code. ul / ur: the texture's left and right column in that routine;
 * ytop, ybot: the y offsets of the upper and lower corners. */
#define SPRITE3D_QUAD(ua, ub, uc, ud, ytop, ybot) \
    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag); \
    if ((u32)(otz - 0x60) >= 0x1000) \
        return; \
    if (flag < 0) \
        return; \
    d = (otz * 3 << 15) / g_GeomScreenH; \
    hw = (w * scale * 32 / 5 << 8) / d; \
    hh = (h * scale << 10) / d; \
    p = (POLY_FT4 *)g_PrimNext; \
    g_PrimNext = (u8 *)(p + 1); \
    SetPolyFT4(p); \
    if (semi) { \
        SetSemiTrans(p, 1); \
        tpage |= (semi - 1) << 5; \
    } \
    p->r0 = r; \
    p->g0 = g; \
    p->b0 = b; \
    p->ua = p->ub = u; \
    p->v0 = p->v1 = v; \
    p->clut = clut; \
    p->uc = p->ud = u + w - 1; \
    p->tpage = tpage; \
    p->v2 = p->v3 = v + h - 1; \
    p->x0 = p->x2 = sxy.vx - hw; \
    p->x1 = p->x3 = sxy.vx + hw; \
    p->y0 = p->y1 = ytop; \
    p->y2 = p->y3 = ybot; \
    addPrim(ot + otz - 0x60, p)

/* 8002DDE4 */
void Sprite3D_DrawFT4(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                      u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    SVECTOR sxy;
    s32 depth, flag, otz, d, hw, hh;
    POLY_FT4 *p;

    SPRITE3D_QUAD(u0, u2, u1, u3, sxy.vy - hh, sxy.vy + hh);
}

/* 8002DB48 */
void Sprite3D_DrawFT4Cam(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                         u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    SVECTOR sxy;
    s32 depth, flag, otz, d, hw, hh;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    SPRITE3D_QUAD(u0, u2, u1, u3, sxy.vy - hh, sxy.vy + hh);
}

/* 8002E064 */
void Sprite3D_DrawFT4Mirror(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                            u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    SVECTOR sxy;
    s32 depth, flag, otz, d, hw, hh;
    POLY_FT4 *p;

    SPRITE3D_QUAD(u1, u3, u0, u2, sxy.vy - hh, sxy.vy + hh);
}

/* 8002E2E4 */
void Sprite3D_DrawFT4Base(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                          u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    SVECTOR sxy;
    s32 depth, flag, otz, d, hw, hh;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    SPRITE3D_QUAD(u0, u2, u1, u3, sxy.vy - hh * 2, sxy.vy);
}

/* 8002E580: the half extents turned by the angle (an extra argument before semi). Corners: xy0 = s - a,
 * xy1 = s - c, xy2 = s + c, xy3 = s + a, with a = R(w, h), c = R(-w, h) (R = rotate by angle, then scaled like the
 * others: x through / 5 << 8 / d, y << 10 / d). */
void Sprite3D_DrawFT4Rotated(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                             u32 tpage_, s32 scale, u32 angle_, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    u16 angle = (u16)angle_;
    SVECTOR sxy;
    s32 depth, flag, otz, d, cs, sn, ax, ay, cx, cy;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000)
        return;
    if (flag < 0)
        return;
    d = (otz * 3 << 15) / g_GeomScreenH;
    cs = g_SinTable[(angle & 0xFFF) + 0x400];
    sn = g_SinTable[angle & 0xFFF];
    ax = (cs * w - sn * h) * scale >> 12;
    ay = (sn * w + cs * h) * scale >> 12;
    cx = (cs * -w - sn * h) * scale >> 12;
    cy = (sn * -w + cs * h) * scale >> 12;
    ax = (ax * 32 / 5 << 8) / d;
    ay = (ay << 10) / d;
    cx = (cx * 32 / 5 << 8) / d;
    cy = (cy << 10) / d;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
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
    p->clut = clut;
    p->u1 = p->u3 = u + w - 1;
    p->tpage = tpage;
    p->v2 = p->v3 = v + h - 1;
    p->x0 = sxy.vx - ax;
    p->y0 = sxy.vy - ay;
    p->x1 = sxy.vx - cx;
    p->y1 = sxy.vy - cy;
    p->x2 = sxy.vx + cx;
    p->y2 = sxy.vy + cy;
    p->x3 = sxy.vx + ax;
    p->y3 = sxy.vy + ay;
    addPrim(ot + otz - 0x60, p);
}

/* 8002EC64: a picture that stands on its point and leans with the camera's roll, so that it stays upright on the stage. (sx, sy) is
 * the middle of its lower edge; b = half that edge, t = the way from the lower to the upper edge, both turned by g_CameraRoll:
 *   b = (cos * w, sin * w), t = (-sin * 2h, cos * 2h), x then / 5 * 32 / otz and y * 4 / otz.
 * It does not look at g_GeomScreenH: the size is right for one zoom only. */
void Sprite3D_DrawFT4Standing(u32 r_, u32 g_, u32 b_, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                              u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    SPRITE3D_ARGS;
    SVECTOR sxy;
    s32 depth, flag, otz, cs, sn, tx, ty, bx, by;
    POLY_FT4 *p;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000)
        return;
    if (flag < 0)
        return;
    cs = g_SinTable[(g_CameraRoll & 0xFFF) + 0x400];
    sn = g_SinTable[g_CameraRoll & 0xFFF];
    tx = (cs * w - (sn << 1) * h) * scale >> 12;
    ty = (sn * w + (cs << 1) * h) * scale >> 12;
    bx = cs * w * scale >> 12;
    by = sn * w * scale >> 12;
    tx = tx * 32 / 5 / otz;
    ty = ty * 4 / otz;
    bx = bx * 32 / 5 / otz;
    by = by * 4 / otz;
    tx -= bx;
    ty -= by;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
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
    p->clut = clut;
    p->u1 = p->u3 = u + w - 1;
    p->tpage = tpage;
    p->v2 = p->v3 = v + h - 1;
    p->x3 = sxy.vx + bx;
    p->y3 = sxy.vy + by;
    p->x2 = sxy.vx - bx;
    p->y2 = sxy.vy - by;
    p->x1 = p->x3 - tx;
    p->y1 = p->y3 - ty;
    p->x0 = p->x2 - tx;
    p->y0 = p->y2 - ty;
    addPrim(ot + otz - 0x60, p);
}
