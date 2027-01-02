/*
 * kelly_glows.c -- the lights of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): eight round glows and eight
 * lit signs that swell and fade. Retail reconstruction.
 *
 *   801DC638  KellyGlows_Init
 *   801DC7C4  KellyGlows_Draw
 *   801DC940  KellySigns_Init
 *   801DCB90  KellySigns_Draw
 *
 * brightness = base + base * cos(phase) / 4096. The glows add `speed` for each vblank, the signs 0x40 for each picture.
 */
#include "kelly_stage.h"

extern SVECTOR g_KellyGlowColours[8];       /* 801E6B54 */
extern s16 g_KellyGlowPoints[8];            /* 801E6B94 the locator of each */
extern SVECTOR g_KellySignColours[8];       /* 801E6BA4 */
extern s16 g_KellySignPoints[8][2];         /* 801E6BE4 two locators each */

s32 KellyGlows_Init(void)                                               /* 801DC638 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    KellyGlow *g = g_KellyGlows;
    s32 i;

    for (i = 0; i < 8; i++, g++) {
        g->rgb[0] = g->base[0] = g_KellyGlowColours[i].vx;
        g->rgb[1] = g->base[1] = g_KellyGlowColours[i].vy;
        g->rgb[2] = g->base[2] = g_KellyGlowColours[i].vz;
        g->pos.vx = mesh->v[g_KellyGlowPoints[i]].vx >> 2;
        g->pos.vy = mesh->v[g_KellyGlowPoints[i]].vy >> 2;
        g->pos.vz = mesh->v[g_KellyGlowPoints[i]].vz >> 2;
        if (g_KellyGlowPoints[i] == 0x22 || g_KellyGlowPoints[i] == 0x23) {
            g->pos.vx = mesh->v[g_KellyGlowPoints[i]].vx >> 1;
            g->pos.vy = mesh->v[g_KellyGlowPoints[i]].vy >> 1;
            g->pos.vz = mesh->v[g_KellyGlowPoints[i]].vz >> 1;
        }
        g->size = 0x20;
        g->phase = 0;
        g->speed = 0x20;
        if (g_KellyGlowPoints[i] == 0x2C || g_KellyGlowPoints[i] == 0x2D) {
            g->size = 0x80;
            g->phase = (i - 0x2C) * 0x800;
            g->speed = 0x40;
        }
    }
    return 1;
}

s32 KellyGlows_Draw(void)                                               /* 801DC7C4 */
{
    KellyGlow *g;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, g = g_KellyGlows; i < 8; i++, g++) {
        KellySprite_Draw(g->rgb[0], g->rgb[1], g->rgb[2], &g->pos, 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40,
                         g_KellySheets[0].tpage, g->size, g->size, 2, -400, g_OrderingTable);
        g->phase = (g->phase + g->speed * g_FrameStep) & 0xFFF;
        g->rgb[0] = g->base[0] + (g->base[0] * COS(g->phase) >> 12);
        g->rgb[1] = g->base[1] + (g->base[1] * COS(g->phase) >> 12);
        g->rgb[2] = g->base[2] + (g->base[2] * COS(g->phase) >> 12);
    }
    return 1;
}

s32 KellySigns_Init(void)                                               /* 801DC940 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    KellySign *s = g_KellySigns;
    s32 i, x, z;

    for (i = 0; i < 8; i++, s++) {
        SVECTOR *end = &s->end;

        s->rgb[0] = s->base[0] = g_KellySignColours[i].vx;
        s->rgb[1] = s->base[1] = g_KellySignColours[i].vy;
        s->rgb[2] = s->base[2] = g_KellySignColours[i].vz;
        s->pos.vx = mesh->v[g_KellySignPoints[i][0]].vx >> 1;
        s->pos.vy = mesh->v[g_KellySignPoints[i][0]].vy >> 1;
        s->pos.vz = mesh->v[g_KellySignPoints[i][0]].vz >> 1;
        end->vx = mesh->v[g_KellySignPoints[i][1]].vx >> 1;
        end->vy = mesh->v[g_KellySignPoints[i][1]].vy >> 1;
        end->vz = mesh->v[g_KellySignPoints[i][1]].vz >> 1;
        s->pos.vx = (s->pos.vx + end->vx) >> 1;
        s->pos.vy = (s->pos.vy + end->vy) >> 1;
        s->pos.vz = (s->pos.vz + end->vz) >> 1;
        s->phase = 0x800;
        x = (mesh->v[g_KellySignPoints[i][1]].vx >> 1) - s->pos.vx;
        z = (mesh->v[g_KellySignPoints[i][1]].vz >> 1) - s->pos.vz;
        s->w = SquareRoot0(x * x + z * z);
        s->h = abs((mesh->v[g_KellySignPoints[i][1]].vy >> 1) - s->pos.vy);
        s->w -= s->w >> 3;
        s->h -= s->h >> 2;
        s->h -= s->h >> 3;
    }
    return 1;
}

s32 KellySigns_Draw(void)                                               /* 801DCB90 */
{
    KellySign *s;
    s32 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, s = g_KellySigns; i < 8; i++, s++) {
        KellySprite_Draw(s->rgb[0], s->rgb[1], s->rgb[2], &s->pos, 0xD8, 0x20, g_KellySheets[0].clut, 0x28, 0x30,
                         g_KellySheets[0].tpage, s->w, s->h, 2, -300, g_OrderingTable);
        s->phase += 0x40;
        s->rgb[0] = s->base[0] + (s->base[0] * COS(s->phase) >> 12);
        s->rgb[1] = s->base[1] + (s->base[1] * COS(s->phase) >> 12);
        s->rgb[2] = s->base[2] + (s->base[2] * COS(s->phase) >> 12);
    }
    return 1;
}
