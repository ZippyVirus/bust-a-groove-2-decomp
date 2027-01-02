/*
 * bio_screen.c -- moving textures and the full-screen fade of BAG2 Bi-O's stage. Retail reconstruction.
 */
#include "bio_stage.h"

extern s8 g_BioCycleA;                      /* 801E2F14 0 and 1 in turn */
extern s8 g_BioCycleB;                      /* 801E2F15 */
extern s8 g_BioCycleTick;                   /* 801E2F16 0..2 */
extern s16 g_BioCycleStep[4];               /* 801E2BB4 place in the list of palettes, 0..7 */
extern u16 g_BioCycleWait[4];               /* 801E2BBC */

/* 801DDCB4 */
void BioTex_Scroll(TimSprite *sheet, s32 x, s32 y, s32 w, s32 h, s32 n0, s32 n1, s32 n2, s32 n3)
{
    RECT r[8];

    w >>= 4;
    x >>= 2;
    r[0].x = sheet->pixel_rect.x + x;
    r[0].y = sheet->pixel_rect.y + y;
    r[0].w = w;
    r[0].h = n0;
    r[1].x = sheet->pixel_rect.x + x;
    r[1].y = sheet->pixel_rect.y + y + n0;
    r[1].w = w;
    r[1].h = h;
    r[2].x = sheet->pixel_rect.x + x + w;
    r[2].y = sheet->pixel_rect.y + y;
    r[2].w = w;
    r[2].h = n1;
    r[3].x = sheet->pixel_rect.x + x + w;
    r[3].y = sheet->pixel_rect.y + y + n1;
    r[3].w = w;
    r[3].h = h;
    r[4].x = sheet->pixel_rect.x + x + w + w;
    r[4].y = sheet->pixel_rect.y + y;
    r[4].w = w;
    r[4].h = n2;
    r[5].x = sheet->pixel_rect.x + x + w + w;
    r[5].y = sheet->pixel_rect.y + y + n2;
    r[5].w = w;
    r[5].h = h;
    r[6].x = sheet->pixel_rect.x + x + w + w + w;
    r[6].y = sheet->pixel_rect.y + y;
    r[6].w = w;
    r[6].h = n3;
    r[7].x = sheet->pixel_rect.x + x + w + w + w;
    r[7].y = sheet->pixel_rect.y + y + n3;
    r[7].w = w;
    r[7].h = h;
    MoveImage(&r[0], sheet->pixel_rect.x + x, sheet->pixel_rect.y + y + h);
    MoveImage(&r[1], sheet->pixel_rect.x + x, sheet->pixel_rect.y + y);
    MoveImage(&r[2], sheet->pixel_rect.x + x + w, sheet->pixel_rect.y + y + h);
    MoveImage(&r[3], sheet->pixel_rect.x + x + w, sheet->pixel_rect.y + y);
    MoveImage(&r[4], sheet->pixel_rect.x + x + w + w, sheet->pixel_rect.y + y + h);
    MoveImage(&r[5], sheet->pixel_rect.x + x + w + w, sheet->pixel_rect.y + y);
    MoveImage(&r[6], sheet->pixel_rect.x + x + w + w + w, sheet->pixel_rect.y + y + h);
    MoveImage(&r[7], sheet->pixel_rect.x + x + w + w + w, sheet->pixel_rect.y + y);
}

/* 801DDEC8 */
void BioFade_Init(void)
{
    g_BioFade.rect.x = 0;
    g_BioFade.rect.y = 0;
    g_BioFade.rect.w = 544;
    g_BioFade.rect.h = 240;
    g_BioFade.colour[0] = 0;
    g_BioFade.colour[1] = 0;
    g_BioFade.colour[2] = 0;
    g_BioFade.colour[3] = 2;
    g_BioFade.shade = 0;
    g_BioFade.tick = 0;
}

/* 801DDF08 */
s32 BioFade_Step(s8 way)
{
    BioFade *f = &g_BioFade;

    Tile_AddRect(&f->rect, f->colour, g_OrderingTable);
    if (way == 1) {
        f->tick = (f->tick + 1) & 1;
        if (f->tick == 0) {
            f->shade += 15;
            f->colour[0] = f->shade;
            f->colour[1] = f->shade;
            f->colour[2] = f->shade;
        }
        if (f->shade >= 250) {
            f->shade = f->colour[0] = f->colour[1] = f->colour[2] = 255;
            return 1;
        }
    } else if (way == 2) {
        f->tick = (f->tick + 1) & 1;
        if (f->tick == 0) {
            f->shade -= 15;
            f->colour[0] = f->shade;
            f->colour[1] = f->shade;
            f->colour[2] = f->shade;
        }
        if (f->shade < 11) {
            f->shade = f->colour[0] = f->colour[1] = f->colour[2] = 0;
            return 2;
        }
    }
    return 0;
}

/* 801DE03C */
void BioTex_Cycle(void)
{
    TimSprite *sheet5 = &g_BioSheets[5], *sheet1 = &g_BioSheets[1], *sheet6, *sheet0;
    RECT r;
    s16 i;

    g_BioCycleTick++;
    if (g_BioCycleTick > 2)
        g_BioCycleTick = 0;
    if (g_BioCycleTick == 0)
        g_BioCycleA = (g_BioCycleA + 1) & 1;
    if (g_BioCycleTick == 1)
        g_BioCycleB = (g_BioCycleB + 1) & 1;
    COPY_CLUT(sheet5, g_BioCycleA, sheet1, 0)
    COPY_CLUT_STEP(sheet5, 2, g_BioCycleA, sheet1, 1)
    COPY_CLUT_STEP(sheet5, 4, g_BioCycleA, sheet1, 2)
    COPY_CLUT_STEP(sheet5, 6, g_BioCycleA, sheet1, 3)
    COPY_CLUT_STEP(sheet5, 8, g_BioCycleA, sheet1, 4)
    COPY_CLUT_STEP(sheet5, 10, g_BioCycleA, sheet1, 5)
    COPY_CLUT_STEP(sheet5, 12, g_BioCycleA, sheet1, 7)
    COPY_CLUT_STEP(sheet5, 14, g_BioCycleA, sheet1, 8)
    {
        s16 list[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };
        s32 y;

        sheet6 = &g_BioSheets[6];
        sheet0 = &g_BioSheets[0];
        for (i = 0; i < 3; i++) {
            g_BioCycleWait[i] = (g_BioCycleWait[i] + 1) & 3;
            if (g_BioCycleWait[i] == 0)
                g_BioCycleStep[i] = (g_BioCycleStep[i] + 1) & 7;
            r.x = sheet6->clut_rect.x;
            r.y = sheet6->clut_rect.y + list[g_BioCycleStep[i]];
            r.w = 16;
            r.h = 1;
            y = sheet0->clut_rect.y + 2;
            MoveImage(&r, sheet0->clut_rect.x, y + i);
        }
        COPY_CLUT(sheet6, list[g_BioCycleStep[0]] + 4, sheet0, 5)
    }
    COPY_CLUT_STEP(sheet6, 8, g_BioCycleA, sheet0, 7)
    COPY_CLUT_STEP(sheet6, 10, g_BioCycleA, sheet0, 8)
}
