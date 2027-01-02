/* capo_prims.c -- the quads of Capoeira's stage: corners in screen points or in space, one colour or four.
 *
 * Every routine takes the next packet from the allocator, fills it and links it into the ordering table. `semi` 0 draws
 * solid, 1 to 4 pick one of the GPU's four ways to blend (bits 5-6 of the texture page). */
#include "capo_stage.h"

/* 801E0FA0, 432 bytes: a textured quad in screen points */
s32 CapoPrim_FT4(u8 r, u8 g, u8 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut,
    s16 w, s16 h, u16 tpage, s32 semi, u32 *ot)
{
    POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    setRGB0(p, r, g, b);
    setUVWH(p, u, v, w, h);
    p->clut = clut;
    p->tpage = tpage;
    setXY4(p, x0, y0, x1, y1, x2, y2, x3, y3);
    addPrim(ot, p);
    return 1;
}

/* 801E1150, 408 bytes: a quad with four colours in screen points */
s32 CapoPrim_G4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3,
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u32 *ot)
{
    POLY_G4 *p = NEXT_PRIM(POLY_G4);

    SetPolyG4(p);
    setRGB0(p, r0, g0, b0);
    setRGB1(p, r1, g1, b1);
    setRGB2(p, r2, g2, b2);
    setRGB3(p, r3, g3, b3);
    setXY4(p, x0, y0, x1, y1, x2, y2, x3, y3);
    addPrim(ot, p);
    return 1;
}

/* 801E12E8, 540 bytes: a textured quad with four colours in screen points */
s32 CapoPrim_GT4(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3,
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, u32 *ot)
{
    POLY_GT4 *p = NEXT_PRIM(POLY_GT4);

    SetPolyGT4(p);
    setRGB0(p, r0, g0, b0);
    setRGB1(p, r1, g1, b1);
    setRGB2(p, r2, g2, b2);
    setRGB3(p, r3, g3, b3);
    setUVWH(p, u, v, w, h);
    p->clut = clut;
    p->tpage = tpage;
    setXY4(p, x0, y0, x1, y1, x2, y2, x3, y3);
    addPrim(ot, p);
    return 1;
}

/* 801E1504, 544 bytes: a textured quad in space. `bias` moves it back in the ordering table. */
s32 CapoQuad_FT4(u8 r, u8 g, u8 b, SVECTOR *p0, SVECTOR *p1, SVECTOR *p2, SVECTOR *p3, u8 u, u8 v, u16 clut,
    s16 w, s16 h, u16 tpage, s32 semi, s32 bias, u32 *ot)
{
    DVECTOR sxy[4];
    s32 depth, flag;
    s32 otz = RotTransPers4(p0, p1, p2, p3, (s32 *)&sxy[0], (s32 *)&sxy[1], (s32 *)&sxy[2], (s32 *)&sxy[3], &depth, &flag);

    if (otz >= 0x60 && otz < 0x1060 && flag >= 0) {
        POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

        SetPolyFT4(p);
        if (semi) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        setRGB0(p, r, g, b);
        setUVWH(p, u, v, w, h);
        p->clut = clut;
        p->tpage = tpage;
        setXY4(p, sxy[0].vx, sxy[0].vy, sxy[1].vx, sxy[1].vy, sxy[2].vx, sxy[2].vy, sxy[3].vx, sxy[3].vy);
        addPrim(ot + (otz - 0x60) + bias, p);
    }
    return 1;
}

/* 801E1724, 584 bytes: a picture that always faces the camera; `scale` is its size at depth 1 */
void CapoSprite_Draw(u8 r, u8 g, u8 b, SVECTOR *pos, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 scale, s32 semi,
    u32 *ot)
{
    DVECTOR sxy;
    s32 depth, flag;
    s32 otz = RotTransPers(pos, (s32 *)&sxy, &depth, &flag);

    if (otz > 0x60 && flag >= 0) {
        s32 sw = w * scale * 32 / 5 / otz;
        s32 sh = h * scale * 4 / otz;
        POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

        SetPolyFT4(p);
        if (semi) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        setRGB0(p, r, g, b);
        p->u0 = p->u2 = u;
        p->v0 = p->v1 = v;
        p->clut = clut;
        p->u1 = p->u3 = u + w - 1;
        p->tpage = tpage;
        p->v2 = p->v3 = v + h - 1;
        p->x0 = p->x2 = sxy.vx - sw;
        p->x1 = p->x3 = sxy.vx + sw;
        p->y0 = p->y1 = sxy.vy - sh;
        p->y2 = p->y3 = sxy.vy + sh;
        addPrim(ot, p);
    }
}

/* 801E196C, 684 bytes: a textured quad in space with a colour for each corner */
s32 CapoQuad_GT4(CVECTOR *c0, CVECTOR *c1, CVECTOR *c2, CVECTOR *c3, SVECTOR *p0, SVECTOR *p1, SVECTOR *p2, SVECTOR *p3,
    u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, s32 semi, s32 bias, u32 *ot)
{
    DVECTOR sxy[4];
    s32 depth, flag;
    s32 otz = RotTransPers4(p0, p1, p2, p3, (s32 *)&sxy[0], (s32 *)&sxy[1], (s32 *)&sxy[2], (s32 *)&sxy[3], &depth, &flag);

    if (otz >= 0x60 && otz < 0x1060 && flag >= 0) {
        POLY_GT4 *p = NEXT_PRIM(POLY_GT4);

        SetPolyGT4(p);
        if (semi) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        setRGB0(p, c0->r, c0->g, c0->b);
        setRGB1(p, c1->r, c1->g, c1->b);
        setRGB2(p, c2->r, c2->g, c2->b);
        setRGB3(p, c3->r, c3->g, c3->b);
        setUVWH(p, u, v, w, h);
        p->clut = clut;
        p->tpage = tpage;
        setXY4(p, sxy[0].vx, sxy[0].vy, sxy[1].vx, sxy[1].vy, sxy[2].vx, sxy[2].vy, sxy[3].vx, sxy[3].vy);
        addPrim(ot + (otz - 0x60) + bias, p);
    }
    return 1;
}
