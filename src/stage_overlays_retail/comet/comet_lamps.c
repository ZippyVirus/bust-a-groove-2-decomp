/*
 * comet_lamps.c -- the 21 lamps of BAG2 Comet's stage, flat pictures that stand on their points (BUST2.BIN entry 233 item
 * 0). Retail reconstruction.
 *
 *   801DF9FC  CometLamps_Init
 *   801DFBC8  CometLamps_Draw
 *
 * Their places are vertices 6 to 26 of model node 18. The last three stand in front: five ordering-table entries nearer.
 */
#include "comet_stage.h"

void CometLamps_Init(void)                                              /* 801DF9FC */
{
    CometLamp *l = g_CometLamps;
    StageMesh *m = NODE(18)->mesh;
    s16 i;

    for (i = 0; i < 18; i++) {
        l->pos.vx = m->v[i + 6].vx >> 2;
        l->pos.vy = m->v[i + 6].vy >> 2;
        l->pos.vz = m->v[i + 6].vz >> 2;
        l->r = 100;
        l->g = 100;
        l->b = 100;
        l->xscale = g_CometLampWidths[i];
        l->yscale = g_CometLampHeights[i] - 25;
        l->palette = 9;
        l->kind = g_CometLampKinds[i];
        l->bias = 0;
        l++;
    }
    for (i = 18; i < 21; i++) {
        l->pos.vx = m->v[i + 6].vx >> 2;
        l->pos.vy = m->v[i + 6].vy >> 2;
        l->pos.vz = m->v[i + 6].vz >> 2;
        l->r = 0x7F;
        l->g = 0x7F;
        l->b = 0x7F;
        l->xscale = g_CometLampHeights[i];
        l->yscale = g_CometLampHeights[i];
        l->palette = 6;
        if (i == 20) l->palette = 0;
        l->kind = g_CometLampKinds[i];
        l->bias = -5;
        l++;
    }
}

void CometLamps_Draw(void)                                              /* 801DFBC8 */
{
    CometLamp *l;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    l = g_CometLamps;
    for (i = 0; i < 21; i++) {
        CometBillboard_Base(l->r, l->g, l->b, &l->pos, g_CometSheets[4].u + g_CometLampRects[l->kind].u,
                            g_CometSheets[4].v + g_CometLampRects[l->kind].v, g_CometSheets[4].clut + l->palette * 0x40,
                            g_CometSheets[4].u + g_CometLampRects[l->kind].w,
                            g_CometSheets[4].v + g_CometLampRects[l->kind].h, g_CometSheets[4].tpage, l->xscale, l->yscale,
                            0, g_OrderingTable + l->bias);
        l++;
    }
}
