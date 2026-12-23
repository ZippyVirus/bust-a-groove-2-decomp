/*
 * sprite3d.c -- the five billboard routines (main executable): Sprite3D_DrawFT4 8002DDE4, Sprite3D_DrawFT4Cam
 * 8002DB48, Sprite3D_DrawFT4Mirror 8002E064, Sprite3D_DrawFT4Base 8002E2E4, Sprite3D_DrawFT4Rotated 8002E580.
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
extern s32 g_GeomScreenH;                           /* 8006EE84 */
extern u8 *g_PrimNext;                              /* 80052E10 */
extern s16 g_SinTable[];                            /* 8004F800: sin, then cos at +0x400 */
void SetRotMatrix(const MATRIX *m);                 /* 80045F4C */
void SetTransMatrix(const MATRIX *m);               /* 80045FDC */
s32 RotTransPers(const SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);   /* 800460AC */
void SetPolyFT4(void *p);                           /* 8004AE6C */
void SetSemiTrans(void *p, s32 abe);                /* 8004AD9C */

/* x / 5 the way the five routines divide: high word of x * magic, >> 1, minus the sign */
static inline s32 Billboard_Div5(s32 x)
{
    s32 magic = 0x66666667;
    return ((s32)(((long long)x * magic) >> 32) >> 1) - (x >> 31);
}

enum { PLAIN, CAM, MIRROR, BASE };

/* The four axis-aligned routines share this body; `kind` is a constant in each entry. */
static inline __attribute__((always_inline))
void Sprite3D_Quad(int kind, u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                   u32 tpage_, s32 scale, s32 semi, u32 *ot)
{
    u32 cr = r & 0xFF, cg = g & 0xFF, cb = b & 0xFF, u = u_ & 0xFF, v = v_ & 0xFF, clut = clut_ & 0xFFFF;
    u32 tpage = tpage_ & 0xFFFF;
    s32 w = (s16)w_, h = (s16)h_;
    s32 sxy, depth, flag, otz, d, hw, hh;
    u8 *p;
    u32 *slot;

    if (kind == CAM || kind == BASE) {
        SetRotMatrix(&g_CameraView);
        SetTransMatrix(&g_CameraView);
    }
    otz = RotTransPers(pos, &sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000)
        return;
    if (flag < 0)
        return;
    d = (otz * 3 << 15) / g_GeomScreenH;
    hw = (Billboard_Div5(w * scale << 5) << 8) / d;
    hh = (h * scale << 10) / d;
    p = g_PrimNext;
    g_PrimNext = p + 0x28;
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage = (tpage | (semi - 1) << 5) & 0xFFFF;
    }
    p[4] = cr;
    p[5] = cg;
    if (kind == MIRROR) {
        p[0x24] = u;
        p[0x14] = u;
    } else {
        p[0x1C] = u;
        p[0x0C] = u;
    }
    p[0x15] = v;
    p[0x0D] = v;
    p[6] = cb;
    if (kind == MIRROR) {
        p[0x1C] = u + w - 1;
        p[0x0C] = u + w - 1;
    } else {
        p[0x24] = u + w - 1;
        p[0x14] = u + w - 1;
    }
    *(u16 *)(p + 0x16) = tpage;
    p[0x25] = v + h - 1;
    p[0x1D] = v + h - 1;
    *(u16 *)(p + 0x0E) = clut;
    {
        u32 sx = (u16)sxy, sy = (u16)(sxy >> 16);

        *(u16 *)(p + 0x18) = sx - hw;
        *(u16 *)(p + 0x08) = sx - hw;
        *(u16 *)(p + 0x20) = sx + hw;
        *(u16 *)(p + 0x10) = sx + hw;
        if (kind == BASE) {
            *(u16 *)(p + 0x12) = sy - (hh << 1);
            *(u16 *)(p + 0x0A) = sy - (hh << 1);
            *(u16 *)(p + 0x22) = sy;
            *(u16 *)(p + 0x1A) = sy;
        } else {
            *(u16 *)(p + 0x12) = sy - hh;
            *(u16 *)(p + 0x0A) = sy - hh;
            *(u16 *)(p + 0x22) = sy + hh;
            *(u16 *)(p + 0x1A) = sy + hh;
        }
    }
    slot = (u32 *)((u8 *)ot + otz * 4 - 0x180);
    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*slot & 0xFFFFFF);
    *slot = (*slot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

/* 8002DDE4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 54 of 160 words, same size. */
void Sprite3D_DrawFT4(u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u, u32 v, u32 clut, s32 w, s32 h, u32 tpage,
                      s32 scale, s32 semi, u32 *ot)
{
    Sprite3D_Quad(PLAIN, r, g, b, pos, u, v, clut, w, h, tpage, scale, semi, ot);
}

/* 8002DB48 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 66 of 167 words, same size. */
void Sprite3D_DrawFT4Cam(u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u, u32 v, u32 clut, s32 w, s32 h, u32 tpage,
                         s32 scale, s32 semi, u32 *ot)
{
    Sprite3D_Quad(CAM, r, g, b, pos, u, v, clut, w, h, tpage, scale, semi, ot);
}

/* 8002E064 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 54 of 160 words, same size. */
void Sprite3D_DrawFT4Mirror(u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u, u32 v, u32 clut, s32 w, s32 h,
                            u32 tpage, s32 scale, s32 semi, u32 *ot)
{
    Sprite3D_Quad(MIRROR, r, g, b, pos, u, v, clut, w, h, tpage, scale, semi, ot);
}

/* 8002E2E4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 63 of 167 words, same size. */
void Sprite3D_DrawFT4Base(u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u, u32 v, u32 clut, s32 w, s32 h, u32 tpage,
                          s32 scale, s32 semi, u32 *ot)
{
    Sprite3D_Quad(BASE, r, g, b, pos, u, v, clut, w, h, tpage, scale, semi, ot);
}

/* 8002E580: the half extents turned by the angle (an extra argument before semi). Corners: xy0 = s - a,
 * xy1 = s - c, xy2 = s + c, xy3 = s + a, with a = R(w, h), c = R(-w, h) (R = rotate by angle, then scaled like the
 * others: x through / 5 << 8 / d, y << 10 / d). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 251 words, 40 bytes shorter. */
void Sprite3D_DrawFT4Rotated(u32 r, u32 g, u32 b, const SVECTOR *pos, u32 u_, u32 v_, u32 clut_, s32 w_, s32 h_,
                             u32 tpage_, s32 scale, u32 angle, s32 semi, u32 *ot)
{
    u32 cr = r & 0xFF, cg = g & 0xFF, cb = b & 0xFF, u = u_ & 0xFF, v = v_ & 0xFF, clut = clut_ & 0xFFFF;
    u32 tpage = tpage_ & 0xFFFF;
    s32 w = (s16)w_, h = (s16)h_;
    s32 sxy, depth, flag, otz, d, ax, ay, cx, cy, cs, sn, sh_, cw;
    u32 i;
    u8 *p;
    u32 *slot;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    otz = RotTransPers(pos, &sxy, &depth, &flag);
    if ((u32)(otz - 0x60) >= 0x1000)
        return;
    if (flag < 0)
        return;
    d = (otz * 3 << 15) / g_GeomScreenH;
    i = angle & 0xFFF;
    cs = g_SinTable[i + 0x400];
    sn = g_SinTable[i];
    sh_ = sn * h;
    ax = (Billboard_Div5((cs * w - sh_) * scale >> 12 << 5) << 8) / d;
    cw = cs * h;
    ay = (((sn * w + cw) * scale >> 12) << 10) / d;
    cx = (Billboard_Div5((cs * -w - sh_) * scale >> 12 << 5) << 8) / d;
    cy = (((sn * -w + cw) * scale >> 12) << 10) / d;
    p = g_PrimNext;
    g_PrimNext = p + 0x28;
    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage = (tpage | (semi - 1) << 5) & 0xFFFF;
    }
    p[4] = cr;
    p[5] = cg;
    p[0x1C] = u;
    p[0x0C] = u;
    p[0x15] = v;
    p[0x0D] = v;
    p[6] = cb;
    p[0x24] = u + w - 1;
    p[0x14] = u + w - 1;
    *(u16 *)(p + 0x16) = tpage;
    *(u16 *)(p + 0x0E) = clut;
    p[0x25] = v + h - 1;
    p[0x1D] = v + h - 1;
    {
        u32 sx = (u16)sxy, sy = (u16)(sxy >> 16);

        *(u16 *)(p + 0x08) = sx - ax;
        *(u16 *)(p + 0x0A) = sy - ay;
        *(u16 *)(p + 0x10) = sx - cx;
        *(u16 *)(p + 0x12) = sy - cy;
        *(u16 *)(p + 0x18) = sx + cx;
        *(u16 *)(p + 0x1A) = sy + cy;
        *(u16 *)(p + 0x20) = sx + ax;
        *(u16 *)(p + 0x22) = sy + ay;
    }
    slot = (u32 *)((u8 *)ot + otz * 4 - 0x180);
    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*slot & 0xFFFFFF);
    *slot = (*slot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}
