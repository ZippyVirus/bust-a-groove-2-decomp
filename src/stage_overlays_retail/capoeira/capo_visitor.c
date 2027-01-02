/* capo_visitor.c -- the visitor of Capoeira's fever, and the tunnel it comes through.
 *
 * It grows while it flies nearer inside the tunnel, then turns in front of a wall of moving pictures and swings from side
 * to side. The tunnel is a bent tube of 16 rings with eight points each; the second half mirrors the first. */
#include "capo_stage.h"
#include "../../main_executable_retail/scale_rows.h"

#define SFX_HUM 0x5A02

/* 801E01B0, 836 bytes: 254 pictures nearer and turning, then it swings from side to side */
s32 CapoVisitor_Arrive(void)
{
    g_CapoVisitorTime++;
    *NODE(11)->local = g_IdentityMatrix;
    if (g_CapoVisitorTime < 0xFF) {
        NODE(11)->local->m[0][0] = NODE(11)->local->m[1][1] = NODE(11)->local->m[2][2] =
            ((0xFF - g_CapoVisitorTime) << 2) + 0x1000;
        RotMatrixY(g_CapoVisitorTime << 4, NODE(11)->local);
        RotMatrixX(g_CapoVisitorTime, NODE(11)->local);
        g_StageObject->object[4].t[1] = 2000 - g_CapoSway.vy;
        CapoBackdrop_Draw((u16)g_CapoVisitorTime * 2 & 0x1FF, g_CapoVisitorTime + (g_CapoSway.vy >> 6));
        CapoBackdrop_Draw(((u16)g_CapoVisitorTime * 2 & 0x1FF) - 512, g_CapoVisitorTime + (g_CapoSway.vy >> 6));
        CapoBackdrop_Draw((u16)g_CapoVisitorTime * 2 & 0x1FF, g_CapoVisitorTime + (g_CapoSway.vy >> 6) - 240);
        CapoBackdrop_Draw(((u16)g_CapoVisitorTime * 2 & 0x1FF) - 512, g_CapoVisitorTime + (g_CapoSway.vy >> 6) - 240);
        if ((g_CapoVisitorTime & 7) == 7)
            CapoVisitor_Twinkle();
        CapoVisitor_Blink();
    } else {
        NODE(11)->local->m[0][0] = NODE(11)->local->m[1][1] = NODE(11)->local->m[2][2] = 0x1000;
        RotMatrixY((g_CapoVisitorTime - 0xFF) * 4 + 0xFF0, NODE(11)->local);
        RotMatrixX(0xFF, NODE(11)->local);
        g_StageObject->object[4].t[0] = SIN((g_CapoVisitorTime - 0xFF) * 8) - g_CapoSway.vx;
        g_StageObject->object[4].t[1] = 2000 - g_CapoSway.vy;
        g_StageObject->object[4].t[2] = -9000 - g_CapoSway.vz;
        CapoBackdrop_Draw(SIN((g_CapoVisitorTime - 0xFF) * 16) >> 7, (g_CapoSway.vy >> 6) + 255);
        CapoBackdrop_Draw(SIN((g_CapoVisitorTime - 0xFF) * 16) >> 7, (g_CapoSway.vy >> 6) + 15);
        if ((g_CapoVisitorTime & 7) == 7)
            CapoVisitor_Twinkle();
        CapoVisitor_Blink();
    }
    return 1;
}

/* 801E04F4, 100 bytes: a face every 16 pictures */
s32 CapoVisitor_Blink(void)
{
    g_CapoBlinkTime++;
    CapoVisitor_SetFace(g_CapoFaces[g_CapoBlinkTime >> 4] >> 1, g_CapoFaces[g_CapoBlinkTime >> 4] & 1);
    g_CapoBlinkTime &= 0xFF;
    return 1;
}

/* 801E0558, 444 bytes: 256 pictures in the tunnel, from nothing to 1.25 times its size */
s32 CapoVisitor_Approach(void)
{
    g_CapoVisitorTime++;
    CapoTunnel_Draw();
    *NODE(11)->local = g_IdentityMatrix;
    NODE(11)->local->m[0][0] = NODE(11)->local->m[1][1] = NODE(11)->local->m[2][2] = g_CapoVisitorTime * 20;
    RotMatrixY(g_CapoVisitorTime << 4, NODE(11)->local);
    g_StageObject->object[4].t[1] = g_CapoVisitorTime * 7 - g_CapoSway.vy;
    if ((g_CapoVisitorTime & 7) == 7)
        CapoVisitor_Twinkle();
    if (g_CapoVisitorTime >= 0x100) {
        g_CapoVisitorTime = 0;
        g_CapoFlags &= ~CAPO_VIEWS;
        g_CapoFlags |= CAPO_ARRIVED;
        if (g_SfxSlots[g_CapoHum][0] != 0xFFFF && g_SfxSlots[g_CapoHum][3] == SFX_HUM)
            Sfx_StopVoice(g_CapoHum);
    }
    if ((g_CapoVisitorTime & 7) == 0)
        CapoVisitor_Twinkle();
    CapoVisitor_SetFace(1, 1);
    return 1;
}

/* 801E0714, 520 bytes: 4 x 4 pictures of 128 x 60 dots from (x, y) on */
s32 CapoBackdrop_Draw(s16 x, s16 y)
{
    s32 sx = x, sy = y, i, j;

    for (i = 0; i < 4 && sy < 240; i++, sy += 60) {
        for (j = 0; j < 4 && sx < 512; j++, sx += 128) {
            POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

            SetPolyFT4(p);
            setRGB0(p, 128, 128, 128);
            setUVWH(p, (j & 3) * 64, (i & 3) * 64, 63, 63);
            p->clut = g_CapoSheets[5].clut + ((i & 3) * 4 + (j & 3)) * 64;
            p->tpage = g_CapoSheets[5].tpage;
            setXYWH(p, sx, sy, 128, 60);
            addPrim(g_OrderingTable + 0xFF6, p);
        }
        sx = x;
    }
    return 1;
}

/* ---- the tunnel ----------------------------------------------------------------------------------------------- */
/* 801E091C, 544 bytes: eight rings, seven tubes of eight pieces; it turns with the stage and is 1.6 times as wide */
s32 CapoTunnel_Draw(void)
{
    DVECTOR xy[128];
    s32 z[128];
    MATRIX m;
    VECTOR scale;
    DVECTOR *p;
    s32 i, j;
    u8 shade;

    m = g_IdentityMatrix;
    RotMatrixZ((g_CapoAngle << 2) & 0xFFF, &m);
    scale.vx = 0x199A;
    scale.vy = 0x1000;
    scale.vz = -0x1000;
    SCALE_ROWS(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    PointList_Project(g_CapoBuffer->tunnel[0], (s32 *)xy, z, 64);
    p = xy;
    shade = (SIN(g_CapoTick << 6) >> 6) - 128;
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 7; j++, p++)
            CapoTunnel_DrawPiece(p + 8, p + 9, p, p + 1, shade);
        CapoTunnel_DrawPiece(p + 8, p + 1, p, p - 7, shade);
        p++;
    }
    return 1;
}

/* 801E0B3C, 636 bytes: one piece as two pictures side by side */
s32 CapoTunnel_DrawPiece(DVECTOR *a, DVECTOR *b, DVECTOR *c, DVECTOR *d, u8 shade)
{
    s16 u = 0;
    s32 i;
    s16 x0, y0, x2, y2;
    s32 dx0, dy0, dx2, dy2;

    dx0 = (b->vx - a->vx) >> 1;
    dy0 = (b->vy - a->vy) >> 1;
    dx2 = (d->vx - c->vx) >> 1;
    dy2 = (d->vy - c->vy) >> 1;
    x0 = a->vx;
    y0 = a->vy;
    x2 = c->vx;
    y2 = c->vy;
    for (i = 0; i < 2; i++) {
        POLY_FT4 *p = NEXT_PRIM(POLY_FT4);

        SetPolyFT4(p);
        setRGB0(p, shade, shade, shade);
        setUVWH(p, u, 192, 75, 63);
        p->clut = g_CapoSheets[3].clut + 0x140;
        p->tpage = g_CapoSheets[3].tpage;
        setXY4(p, x0, y0, x0 + dx0, y0 + dy0, x2, y2, x2 + dx2, y2 + dy2);
        addPrim(g_OrderingTable + 0xFF6 + i, p);
        x0 += dx0;
        y0 += dy0;
        x2 += dx2;
        y2 += dy2;
        u += 75;
    }
    return 1;
}

/* 801E0DB8, 488 bytes: the rings' points; each ring is one point turned seven times by 45 degrees */
s32 CapoTunnel_Init(CapoBuffer *buffer)
{
    MATRIX m;
    s32 flag;
    SVECTOR *v = buffer->tunnel[0];
    s32 bend, rise, i, j;

    m = g_IdentityMatrix;
    RotMatrixZ(0x200, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 8; i++) {
        v->vx = 0;
        bend = COS(0x800 + i * 0x80) + 0x1000;
        rise = i * 1125;
        v->vy = (bend * rise >> 12) + 1000;
        v->vz = i * 2500 - 20000;
        v++;
        for (j = 0; j < 7; j++, v++)
            RotTransSV(v - 1, v, &flag);
    }
    for (i = 1; i < 9; i++) {
        for (j = 0; j < 8; j++) {
            SVECTOR *w = &buffer->tunnel[0][(16 - i) * 8 + j];

            setVector(w, buffer->tunnel[i - 1][j].vx, buffer->tunnel[i - 1][j].vy, -buffer->tunnel[i - 1][j].vz);
        }
    }
    return 1;
}
