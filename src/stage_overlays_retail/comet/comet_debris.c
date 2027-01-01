/*
 * comet_debris.c -- ten pieces that fly off the crashed rocket of BAG2 Comet's stage (BUST2.BIN entry 233 item 0). Retail
 * reconstruction.
 *
 *   801DD890  CometDebris_Init
 *   801DD9E8  CometDebris_Step     start at the rocket, fly, land
 *   801DDC10  CometDebris_Draw     while paused: only the first piece
 */
#include "comet_stage.h"

void CometDebris_Init(void)                                             /* 801DD890 */
{
    CometDebris *d = g_CometDebris;
    s16 i;

    for (i = 0; i < 10; i++) {
        d->vel.vx = rand() % 100 + 50;
        d->vel.vy = -(rand() % 120) + 5;
        d->vel.vz = rand() % 30 + 1;
        d->size = rand() % 64 + 0x80;
        d->landed = 0;
        d->state = 0;
        d->turn = rand() % 0x1000;
        d++;
    }
}

void CometDebris_Step(void)                                             /* 801DD9E8 */
{
    CometDebris *d = g_CometDebris;
    VECTOR hole = { 0xF00, 0, 0 }, p;
    StageNode *n;
    s16 i;

    for (i = 0; i < 10; i++) {
        switch (d->state) {
        case 0:
            n = NODE(7);
            ApplyMatrixLV(&n->world, &hole, &p);
            p.vx += n->world.t[0];
            p.vy += n->world.t[1];
            p.vz += n->world.t[2];
            d->pos.vx = p.vx;
            d->pos.vy = p.vy;
            d->pos.vz = p.vz;
            d->state = 1;
            break;
        case 1:
            d->pos.vx -= d->vel.vx;
            d->pos.vy -= d->vel.vy;
            d->pos.vz += d->vel.vz;
            d->vel.vx--;
            d->vel.vy += g_FrameStep * 3;
            if (d->vel.vx <= 0) d->vel.vx = 0;
            if (d->pos.vy <= 0) {
                d->vel.vx = 0;
                d->vel.vy = 0;
                d->vel.vz = 0;
                d->landed = 1;
            }
            break;
        }
        if (d->landed == 0)
            CometBillboard_Turned(0x80, 0x80, 0x80, &d->pos, g_CometSheets[4].u, g_CometSheets[4].v + 0xF0,
                                  g_CometSheets[4].clut + 0x200, g_CometSheets[4].u + 0x10, g_CometSheets[4].v + 0xF,
                                  g_CometSheets[4].tpage, d->size, d->turn, 0, g_OrderingTable);
        d++;
    }
}

void CometDebris_Draw(void)                                             /* 801DDC10 */
{
    CometDebris *d = g_CometDebris;
    s16 i;

    for (i = 0; i < 10; i++) {      /* QUIRK: d never moves on, so this draws the first piece ten times */
        if (d->landed == 0)
            CometBillboard_Turned(0x80, 0x80, 0x80, &d->pos, g_CometSheets[4].u, g_CometSheets[4].v + 0xF0,
                                  g_CometSheets[4].clut + 0x200, g_CometSheets[4].u + 0x10, g_CometSheets[4].v + 0xF,
                                  g_CometSheets[4].tpage, d->size, d->turn, 0, g_OrderingTable);
    }
}
