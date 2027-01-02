/*
 * bio_flames.c -- ten flames that stand at points 20 to 29 of node 4. Retail reconstruction.
 */
#include "bio_stage.h"

/* 801DC7F4 */
void BioFlames_Init(void)
{
    BioFlame *f = g_BioFlames;
    s16 i;

    for (i = 0; i < 10; i++) {
        f->frame = rand() % 9;
        f->tick = rand() % 2;
        f->r = 120;
        f->g = 120;
        f->b = 120;
        f->phase = rand() % 4096;
        f++;
    }
}

/* 801DC8CC */
void BioFlames_Draw(void)
{
    StageMesh *m = NODE(4)->mesh;
    BioFlame *f;
    SVECTOR pos;
    s16 i;

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    f = g_BioFlames;
    for (i = 0; i < 10; i++) {
        pos.vx = m->v[i + 20].vx >> 2;
        pos.vy = (m->v[i + 20].vy >> 2) + 80;
        pos.vz = m->v[i + 20].vz >> 2;
        f->b = f->g = f->r = (SIN(f->phase) * 5 >> 9) + 130;
        f->phase += 0x200;
        f->phase &= 0xFFF;
        f->tick = (f->tick + 1) & 1;
        if (f->tick == 0) {
            f->frame++;
            if (f->frame > 3)
                f->frame = 0;
        }
        if (i < 5)
            BioSprite_DrawFlip(f->r, f->r, f->b, &pos, g_BioSheets[2].u + g_BioFlameRects[f->frame].u,
                g_BioSheets[2].v + g_BioFlameRects[f->frame].v, g_BioSheets[2].clut + 0x80, g_BioFlameRects[f->frame].w,
                g_BioFlameRects[f->frame].h, g_BioSheets[2].tpage, 150, 2, g_OrderingTable, 0);
        else
            BioSprite_DrawFlip(f->r, f->r, f->b, &pos, g_BioSheets[2].u + g_BioFlameRects[f->frame].u,
                g_BioSheets[2].v + g_BioFlameRects[f->frame].v, g_BioSheets[2].clut + 0x80, g_BioFlameRects[f->frame].w,
                g_BioFlameRects[f->frame].h, g_BioSheets[2].tpage, 150, 2, g_OrderingTable, 1);
        f++;
    }
}
