/*
 * kelly_sparks.c -- what flies about in BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): sparks, which are also
 * the drops of water at the manholes, and the pieces of the car. Retail reconstruction.
 *
 *   801E51E4  KellySpark_Add         takes the first free place of 64
 *   801E527C  KellyPieces_Draw       moves and draws the pieces; returns how many still fly
 *   801E5480  KellySparks_Draw       moves and draws the sparks
 */
#include "kelly_stage.h"

extern ShortyRect g_KellyPieceRects[5];     /* 801E6E88 */
extern u8 g_KellyPieceCluts[8];             /* 801E6EB0 */
extern ShortyRect g_KellySparkRects[16];    /* 801E6EB8 */

s32 KellySpark_Add(SVECTOR *pos, s32 vx, s32 vy, s32 vz, s8 hot, s16 bias)         /* 801E51E4 */
{
    KellySpark *s = g_KellySparks;
    s32 i = 0;

    while (s->on && i < 64) {
        i++;
        s++;
    }
    if (i >= 64) return 0;
    s->pos = *pos;
    s->on = 1;
    s->age = 0;
    s->bias = bias;
    s->hot = hot;
    s->vel.vx = vx;
    s->vel.vy = vy;
    s->vel.vz = vz;
    return 1;
}

s32 KellyPieces_Draw(void)                                              /* 801E527C */
{
    KellyPiece *p;
    s32 count;
    s32 i, up;

    g_KellyPieces[0].angle = 0;
    g_KellyPieces[1].angle = 0;
    g_KellyPieces[0].picture ^= 1;
    g_KellyPieces[1].picture ^= 1;
    p = g_KellyPieces;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, count = 0; i < 8; i++, p++) {
        if (p->on) {
            Sprite3D_DrawFT4Rotated(128, 128, 128, &p->pos, g_KellyPieceRects[p->picture].u, g_KellyPieceRects[p->picture].v,
                                    g_KellySheets[0].clut + ((s8)g_KellyPieceCluts[p->picture] << 6),
                                    g_KellyPieceRects[p->picture].w, g_KellyPieceRects[p->picture].h,
                                    g_KellySheets[0].tpage, 0x80, p->angle, 0, g_OrderingTable);
            VEC_MOVE(p->vel, 0, -10, 0)
            if (p->pos.vy <= 0) {
                p->pos.vy = 1;
                p->angle += (rand() & 0x3FF) - 0x1FF;
                up = -(p->vel.vy >> 1);
                p->vel.vy = up;
                if (up <= 20) p->on = 0;
            }
            VEC_ADD(SVECTOR, p->pos, p->vel.vx, p->vel.vy, p->vel.vz)
            count += p->on;
        }
    }
    return count;
}

s32 KellySparks_Draw(void)                                              /* 801E5480 */
{
    KellySpark *s;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, s = g_KellySparks; i < 64; i++, s++) {
        if (s->on) {
            KellySprite_DrawH(s->hot * 0x40 + 0x80, 0x80 - s->hot * 0x10, 0x80 - s->hot * 0x40, &s->pos,
                              g_EffectSheets[0].u + g_KellySparkRects[s->age >> 1].u,
                              g_EffectSheets[0].v + g_KellySparkRects[s->age >> 1].v, g_EffectSheets[3].clut + 0x2C0,
                              g_KellySparkRects[s->age >> 1].w, g_KellySparkRects[s->age >> 1].h,
                              g_EffectSheets[0].tpage, 0x80, 2, s->bias, g_OrderingTable);
            s->age++;
            s->on = (s->age >> 1) - 16 < 0;
            s->pos.vx += s->vel.vx;
            s->pos.vy += s->vel.vy;
            s->pos.vz += s->vel.vz;
        }
    }
    return 1;
}
