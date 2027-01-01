/*
 * comet_parade.c -- the 11 figures that walk past in BAG2 Comet's stage (BUST2.BIN entry 233 item 0). Retail
 * reconstruction.
 *
 *   801DCAA0  CometParade_Init
 *   801DCBAC  CometParade_Start        send the next idle figure off
 *   801DCC9C  CometParade_Step         walk, bob, draw
 *   801DCF14  CometParade_DrawPaused   one figure, without moving it
 *
 * The way is given by vertices 0 to 3 of model node 18 (model units, four to a world unit). Every 32nd frame one idle
 * figure starts at vertex 0. It walks 12 units a frame on the integer line stepper (Bresenham) and is idle again after
 * vertex 3.
 */
#include "comet_stage.h"

extern s16 g_CometParadeTick;               /* 801E444A */

void CometParade_Init(void)                                             /* 801DCAA0 */
{
    CometFigure *f = g_CometParade;
    StageMesh *m = NODE(18)->mesh;
    s16 i;

    for (i = 0; i < 11; i++) {
        f->pos.vx = m->v[0].vx >> 2;
        f->pos.vy = m->v[0].vy >> 2;
        f->pos.vz = m->v[0].vz >> 2;
        f->point = 0;
        f->kind = rand() % 6;
        f->baseY = f->pos.vy;
        f->phase = i * 4;
        f->walking = 0;
        f++;
    }
}

void CometParade_Start(void)                                            /* 801DCBAC */
{
    CometFigure *f = g_CometParade;
    StageMesh *m = NODE(18)->mesh;
    s16 i;

    for (i = 0; i < 11; i++) {
        if (f->walking == 0) {
            f->pos.vx = m->v[0].vx >> 2;
            f->pos.vy = m->v[0].vy >> 2;
            f->pos.vz = m->v[0].vz >> 2;
            f->point = 0;
            f->kind = rand() % 6;
            f->walking = 1;
            break;
        }
        f++;
    }
}

void CometParade_Step(void)                                             /* 801DCC9C */
{
    CometFigure *f = g_CometParade;
    StageMesh *m;
    SVECTOR goal;
    s16 i;

    if (g_CometParadeTick == 0) CometParade_Start();
    g_CometParadeTick = (g_CometParadeTick + 1) & 0x1F;
    m = NODE(18)->mesh;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 11; i++) {
        if (f->walking == 1) {
            goal.vx = m->v[f->point].vx >> 2;
            goal.vy = m->v[f->point].vy >> 2;
            goal.vz = m->v[f->point].vz >> 2;
            if (Comet_Stepper(f->pos.vx, f->pos.vz, goal.vx, goal.vz, &f->pos.vx, 12) == 1) {
                f->point++;
                if (f->point == 4) f->walking = 0;
            }
            f->pos.vy = f->baseY + (COS(g_CometSway.vy) * 3 >> 8) + 0x18;
            if (f->kind != 6)
                CometBillboard_BaseH(0x80, 0x80, 0x80, &f->pos, g_CometSheets[4].u + g_CometFigureRects[f->kind].u,
                                     g_CometSheets[4].v + g_CometFigureRects[f->kind].v, g_CometSheets[4].clut,
                                     g_CometSheets[4].u + g_CometFigureRects[f->kind].w,
                                     g_CometSheets[4].v + g_CometFigureRects[f->kind].h, g_CometSheets[4].tpage,
                                     0x37, 0, g_OrderingTable - 50);
        }
        f++;
    }
}

void CometParade_DrawPaused(CometFigure *f)                             /* 801DCF14 */
{
    Sprite3D_DrawFT4Base(0x80, 0x80, 0x80, &f->pos, g_CometSheets[4].u + g_CometFigureRects[f->kind].u,
                         g_CometSheets[4].v + g_CometFigureRects[f->kind].v, g_CometSheets[4].clut,
                         (s16)(g_CometSheets[4].u + g_CometFigureRects[f->kind].w),
                         (s16)(g_CometSheets[4].v + g_CometFigureRects[f->kind].h), g_CometSheets[4].tpage, 0x37, 0,
                         g_OrderingTable - 50);
}
