/*
 * comet_screen.c -- what moves on the walls of BAG2 Comet's stage: the swaying side objects, the sliding picture of the big
 * screen, the flickering signs and the two frames of running lights (BUST2.BIN entry 233 item 0). Retail reconstruction.
 *
 *   801DF648  CometStage_Sway         shear and stretch objects 3 and 4
 *   801DF720  CometTex_ResetScroll
 *   801DF734  CometTex_Scroll         scroll a picture in VRAM, in four blocks
 *   801DFF8C  CometScreen_Init
 *   801E0024  CometScreen_Step
 *   801E0378  CometSigns_Init
 *   801E05D8  CometSigns_Step         exchange palettes
 *   801E0AE4  CometBulbs_Init
 *   801E0BDC  CometBulbs_StepA        24 bulbs around node 11
 *   801E0FC4  CometBulbs_StepB        16 bulbs around node 16
 *   801E1394  CometBulb_Step
 *
 * Scrolling with wrap-around: a picture of w x h is cut at (sx, sy) into four rectangles, and each is copied to the corner
 * opposite to it. MoveImage counts in 16-bit VRAM pixels, and the picture has 4 bits a texel, so widths are divided by 4.
 * An empty rectangle is made one pixel wide, because the GPU would take a width of 0 for 1024.
 */
#include "comet_stage.h"

void CometStage_Sway(void)                                              /* 801DF648 */
{
    g_StageObject->object[3].m[0][1] = SIN(g_CometSway.vx) >> 3;
    g_StageObject->object[4].m[0][1] = SIN(g_CometSway.vx) >> 3;
    g_StageObject->scale[3].vy = (COS(g_CometSway.vy) >> 6) + 0x440;
    g_StageObject->scale[4].vy = (COS(g_CometSway.vy) >> 6) + 0x440;
    g_CometSway.vy += g_FrameStep << 6;
    g_CometSway.vx += g_FrameStep << 5;
}

void CometTex_ResetScroll(void)                                         /* 801DF720 */
{
    g_CometScroll.y = 0;
    g_CometScroll.x = 0;
}

void CometTex_Scroll(TimSprite *row, s32 x, s32 y, s32 w, s32 h, s32 speed, s32 dir)      /* 801DF734 */
{
    RECT a, b, c, d;

    x >>= 2;
    w >>= 2;
    switch (dir) {
    case 0:
        g_CometScroll.y += speed * 4;
        if (g_CometScroll.y >= h) g_CometScroll.y = 0;
        break;
    case 1:
        g_CometScroll.y -= speed * 4;
        if (g_CometScroll.y <= 0) g_CometScroll.y = h;
        break;
    case 2:
        g_CometScroll.x += speed;
        if (g_CometScroll.x >= w) g_CometScroll.x = 0;
        break;
    case 3:
        g_CometScroll.x -= speed;
        if (g_CometScroll.x <= 0) g_CometScroll.x = w;
        break;
    }
    a.x = row->pixel_rect.x + x;
    a.y = row->pixel_rect.y + y;
    a.w = g_CometScroll.x;
    a.h = g_CometScroll.y;
    b.x = row->pixel_rect.x + x + g_CometScroll.x;
    b.y = row->pixel_rect.y + y;
    b.w = w - g_CometScroll.x;
    b.h = g_CometScroll.y;
    c.x = row->pixel_rect.x + x;
    c.y = row->pixel_rect.y + y + g_CometScroll.y;
    c.w = g_CometScroll.x;
    c.h = h - g_CometScroll.y;
    d.x = row->pixel_rect.x + x + g_CometScroll.x;
    d.y = row->pixel_rect.y + y + g_CometScroll.y;
    d.w = w - g_CometScroll.x;
    d.h = h - g_CometScroll.y;
    if (c.w <= 0) c.w = 1;
    if (d.w <= 0) d.w = 1;
    if (c.h <= 0) c.h = 1;
    if (d.h <= 0) d.h = 1;
    if (a.h <= 0) a.h = 1;
    if (b.h <= 0) b.h = 1;
    if (a.w <= 0) a.w = 1;
    if (b.w <= 0) b.w = 1;
    MoveImage(&a, g_CometSheets[2].pixel_rect.x + (w - g_CometScroll.x + 0x23),
              g_CometSheets[2].pixel_rect.y + (h - g_CometScroll.y + 0x7F));
    MoveImage(&b, g_CometSheets[2].pixel_rect.x + 0x23, g_CometSheets[2].pixel_rect.y + (h - g_CometScroll.y + 0x7F));
    MoveImage(&c, g_CometSheets[2].pixel_rect.x + (w - g_CometScroll.x + 0x23), g_CometSheets[2].pixel_rect.y + 0x7F);
    MoveImage(&d, g_CometSheets[2].pixel_rect.x + 0x23, g_CometSheets[2].pixel_rect.y + 0x7F);
}

void CometScreen_Init(void)                                             /* 801DFF8C */
{
    RECT r;

    g_CometScreen.steps = 0;
    g_CometScreen.state = 3;
    g_CometScreen.skip = 0;
    g_CometScreen.turn = 0;
    g_CometScreen.wait = 100;
    g_CometScreen.room[0] = 1;
    g_CometScreen.room[1] = 1;
    g_CometScreen.room[2] = 1;
    g_CometScreen.room[3] = 1;
    r.x = g_CometSheets[5].pixel_rect.x + 0x1C;
    r.y = g_CometSheets[5].pixel_rect.y + 0xBD;
    r.w = 0x17;
    r.h = 0x3F;
    MoveImage(&r, g_CometSheets[2].pixel_rect.x + 0x23, g_CometSheets[2].pixel_rect.y + 0x7F);
}

void CometScreen_Step(void)                                             /* 801E0024 */
{
    CometScreen *s = &g_CometScreen;

    switch (s->state) {
    case 0:
        if (s->room[0] < 2) {
            s->skip = (s->skip + 1) & 1;
            if (s->skip == 0) {
                CometTex_Scroll(&g_CometSheets[5], 0x70, 0xBD, 0x5F, 0x3F, 1, 0);
                s->steps++;
            }
            if (s->steps == 3) {
                s->state = 4;
                s->room[0]++;
                s->room[1]--;
            }
        } else {
            s->state = 4;
        }
        break;
    case 1:
        if (s->room[1] < 2) {
            s->skip = (s->skip + 1) & 1;
            if (s->skip == 0) {
                CometTex_Scroll(&g_CometSheets[5], 0x70, 0xBD, 0x5F, 0x3F, 1, 1);
                s->steps++;
            }
            if (s->steps == 3) {
                s->state = 4;
                s->room[1]++;
                s->room[0]--;
            }
        } else {
            s->state = 4;
        }
        break;
    case 2:
        if (s->room[2] < 2) {
            s->skip = (s->skip + 1) & 1;
            if (s->skip == 0) {
                CometTex_Scroll(&g_CometSheets[5], 0x70, 0xBD, 0x5F, 0x3F, 1, 2);
                s->steps++;
            }
            if (s->steps == 3) {
                s->state = 4;
                s->room[2]++;
                s->room[3]--;
            }
        } else {
            s->state = 4;
        }
        break;
    case 3:
        if (s->room[3] < 2) {
            s->skip = (s->skip + 1) & 1;
            if (s->skip == 0) {
                CometTex_Scroll(&g_CometSheets[5], 0x70, 0xBD, 0x5F, 0x3F, 1, 3);
                s->steps++;
            }
            if (s->steps == 3) {
                s->state = 4;
                s->room[3]++;
                s->room[2]--;
            }
        } else {
            s->state = 4;
        }
        break;
    case 4:
        s->wait -= g_FrameStep;
        if (s->wait <= 0) {
            s->state = g_CometScreenOrder[s->turn];
            s->skip = 0;
            s->steps = 0;
            s->wait = rand() % 100;
            s->turn = (s->turn + 1) & 0xF;
        }
        break;
    }
}

void CometSigns_Init(void)                                              /* 801E0378 */
{
    s16 from[7] = { 5, 6, 7, 8, 9, 11, 10 };
    s16 to[7] = { 1, 3, 2, 2, 4, 0, 0 };
    s16 sheet[7] = { 0, 0, 0, 5, 1, 0, 2 };
    CometSign *s = g_CometSigns;
    RECT r;
    s16 i;

    for (i = 0; i < 7; i++) {
        s->phase = 0;
        s->count = 0;
        s->timer = rand() % 350;
        s->state = 0;
        s->from[0] = 4;
        s->from[1] = from[i];
        s->to = to[i];
        s->sheet = sheet[i];
        s++;
    }
    s = g_CometSigns;
    for (i = 0; i < 7; i++) {
        r.x = g_CometSheets[0].clut_rect.x;
        r.y = g_CometSheets[0].clut_rect.y + s->from[1];
        r.w = 16;
        r.h = 1;
        MoveImage(&r, g_CometSheets[s->sheet].clut_rect.x, g_CometSheets[s->sheet].clut_rect.y + s->to);
        s++;
    }
}

void CometSigns_Step(void)                                              /* 801E05D8 */
{
    CometSign *s = g_CometSigns;
    RECT r;
    s16 i;

    for (i = 0; i < 7; i++) {
        switch (s->state) {
        case 0:
            s->timer -= g_FrameStep;
            if (s->timer <= 0) {
                s->state = 1;
                g_CometSignSheets[i] = &g_CometSheets[s->sheet];
            }
            break;
        case 1:
            r.x = g_CometSheets[0].clut_rect.x;
            r.y = g_CometSheets[0].clut_rect.y + s->from[s->phase];
            r.w = 16;
            r.h = 1;
            MoveImage(&r, g_CometSignSheets[i]->clut_rect.x, g_CometSignSheets[i]->clut_rect.y + s->to);
            s->phase = (s->phase + 1) & 1;
            s->count++;
            if (s->count >= 8) {
                s->timer = 200;
                s->count = 0;
                s->state = 0;
            }
            break;
        }
        s++;
    }
}

void CometBulbs_Init(void)                                              /* 801E0AE4 */
{
    s32 i;

    for (i = 1; i < 24; i++) {
        g_CometBulbsA[i].pos.vx = 0;
        g_CometBulbsA[i].pos.vy = 0;
        g_CometBulbsA[i].pos.vz = 0;
        g_CometBulbsA[i].lit = 0;
        g_CometBulbsA[i].timer = (i + 1) * 30;
        g_CometBulbsA[i].shade = 0x46;
        g_CometBulbsA[i].count = 0;
        g_CometBulbsA[i].index = i;
        g_CometBulbsA[i].state = -1;
    }
    for (i = 1; i < 16; i++) {
        g_CometBulbsB[i].pos.vx = 0;
        g_CometBulbsB[i].pos.vy = 0;
        g_CometBulbsB[i].pos.vz = 0;
        g_CometBulbsB[i].lit = 0;
        g_CometBulbsB[i].timer = (i + 1) * 10;
        g_CometBulbsB[i].shade = 0x46;
        g_CometBulbsB[i].count = 0;
        g_CometBulbsB[i].index = i;
        g_CometBulbsB[i].state = -1;
    }
    g_CometFrames[0].bulbs = 24;
    g_CometFrames[0].unused02 = -1;
    g_CometFrames[0].wave = 0;
    g_CometFrames[0].rounds = 6;
    g_CometFrames[1].bulbs = 16;
    g_CometFrames[1].unused02 = -1;
    g_CometFrames[1].wave = 0;
    g_CometFrames[1].rounds = 3;
}

#define DRAW_BULB(b) Sprite3D_DrawFT4((b)->shade, (b)->shade, (b)->shade, &(b)->pos, g_CometSheets[4].u + 0xA8, \
    g_CometSheets[4].v + 0x50, g_CometSheets[4].clut + 0x100, g_CometSheets[4].u + 0x38, g_CometSheets[4].v + 0x38, \
    g_CometSheets[4].tpage, 0x23, 2, g_OrderingTable)

void CometBulbs_StepA(void)                                             /* 801E0BDC */
{
    VECTOR at;
    s32 corner[4] = { 0, 4, 12, 16 };
    SVECTOR way[4];
    CometBulb *b = g_CometBulbsA;
    StageNode *n = NODE(11);
    s32 i, k;

    for (i = 0; i < 4; i++) {
        ApplyMatrixLV(&n->world, &g_CometFrameCornersA[i], &at);
        at.vx += n->world.t[0];
        at.vy += n->world.t[1];
        at.vz += n->world.t[2];
        b[corner[i]].pos.vx = at.vx;
        b[corner[i]].pos.vy = at.vy;
        b[corner[i]].pos.vz = at.vz;
    }
    way[0].vx = (b[4].pos.vx - b[0].pos.vx) >> 2;
    way[0].vy = (b[4].pos.vy - b[0].pos.vy) >> 2;
    way[1].vx = (b[16].pos.vx - b[12].pos.vx) >> 2;
    way[1].vy = (b[16].pos.vy - b[12].pos.vy) >> 2;
    way[2].vx = (b[12].pos.vx - b[4].pos.vx) >> 3;
    way[2].vy = (b[12].pos.vy - b[4].pos.vy) >> 3;
    way[3].vx = (b[0].pos.vx - b[16].pos.vx) >> 3;
    way[3].vy = (b[0].pos.vy - b[16].pos.vy) >> 3;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, k = 1; i < 24; i++, k++) {
        if (k >= 1 && k < 4) {
            b[k].pos.vx = b[0].pos.vx + way[0].vx * k;
            b[k].pos.vy = b[0].pos.vy + way[0].vy * k;
            b[k].pos.vz = b[0].pos.vz;
            b[k + 12].pos.vx = b[12].pos.vx + way[1].vx * k;
            b[k + 12].pos.vy = b[12].pos.vy + way[1].vy * k;
            b[k + 12].pos.vz = b[12].pos.vz;
        }
        if (k >= 5 && k < 12) {
            b[k].pos.vx = b[4].pos.vx + way[2].vx * (k - 4);
            b[k].pos.vy = b[4].pos.vy + way[2].vy * (k - 4);
            b[k].pos.vz = b[4].pos.vz;
            b[k + 12].pos.vx = b[16].pos.vx + way[3].vx * (k - 4);
            b[k + 12].pos.vy = b[16].pos.vy + way[3].vy * (k - 4);
            b[k + 12].pos.vz = b[16].pos.vz;
        }
        if (!g_PauseFlag) CometBulb_Step(&b[i], &g_CometFrames[0]);
        if (i != 0 && i != 4 && i != 12 && i != 16) DRAW_BULB(&b[i]);
    }
}

void CometBulbs_StepB(void)                                             /* 801E0FC4 */
{
    VECTOR at;
    SVECTOR way[4];
    CometBulb *b = g_CometBulbsB;
    StageNode *n = NODE(16);
    s32 i, k;

    for (i = 0; i < 4; i++) {
        ApplyMatrixLV(&n->world, &g_CometFrameCornersB[i], &at);
        at.vx += n->world.t[0];
        at.vy += n->world.t[1];
        at.vz += n->world.t[2];
        b[g_CometFrameCornerB[i]].pos.vx = at.vx;
        b[g_CometFrameCornerB[i]].pos.vy = at.vy;
        b[g_CometFrameCornerB[i]].pos.vz = at.vz;
    }
    way[0].vx = (b[4].pos.vx - b[0].pos.vx) >> 2;
    way[0].vy = (b[4].pos.vy - b[0].pos.vy) >> 2;
    way[1].vx = (b[12].pos.vx - b[8].pos.vx) >> 2;
    way[1].vy = (b[12].pos.vy - b[8].pos.vy) >> 2;
    way[2].vx = (b[8].pos.vx - b[4].pos.vx) >> 2;
    way[2].vy = (b[8].pos.vy - b[4].pos.vy) >> 2;
    way[3].vx = (b[0].pos.vx - b[12].pos.vx) >> 2;
    way[3].vy = (b[0].pos.vy - b[12].pos.vy) >> 2;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0, k = 1; i < 16; i++, k++) {
        if (k >= 1 && k < 4) {
            b[k].pos.vx = b[0].pos.vx + way[0].vx * k;
            b[k].pos.vy = b[0].pos.vy + way[0].vy * k;
            b[k].pos.vz = b[0].pos.vz;
            b[k + 8].pos.vx = b[8].pos.vx + way[1].vx * k;
            b[k + 8].pos.vy = b[8].pos.vy + way[1].vy * k;
            b[k + 8].pos.vz = b[8].pos.vz;
            b[k + 4].pos.vx = b[4].pos.vx + way[2].vx * k;
            b[k + 4].pos.vy = b[4].pos.vy + way[2].vy * k;
            b[k + 4].pos.vz = b[4].pos.vz;
            b[k + 12].pos.vx = b[12].pos.vx + way[3].vx * k;
            b[k + 12].pos.vy = b[12].pos.vy + way[3].vy * k;
            b[k + 12].pos.vz = b[12].pos.vz;
        }
        if (!g_PauseFlag) CometBulb_Step(&b[i], &g_CometFrames[1]);
        if (i != 0 && i != 4 && i != 8 && i != 12) DRAW_BULB(&b[i]);
    }
}

void CometBulb_Step(CometBulb *b, CometFrame *f)                        /* 801E1394 */
{
    switch (b->state) {
    case -1:
        b->timer = 30;
        b->count = 0;
        b->state = 0;
        b->lit = 0;
        break;
    case 0:
        b->timer -= g_FrameStep;
        if (b->timer <= 0) {
            b->timer = 30;
            b->lit = (b->lit + 1) & 1;
            b->count++;
            if (b->count >= 20) b->state = 1;
        }
        break;
    case 1:
        b->lit = 0;
        b->count = 0;
        b->state = 2;
        b->timer = b->index * 2;
        break;
    case 2:
        b->timer -= g_FrameStep;
        if (b->timer <= 0) {
            b->lit = 1;
            if (b->index == f->bulbs - 1) f->wave = 1;
            if (f->wave == 1) {
                b->state = 3;
                b->timer = b->index * 2;
            }
        }
        break;
    case 3:
        b->timer -= g_FrameStep;
        if (b->timer <= 0) {
            b->lit = 0;
            if (b->index == f->bulbs - 1) f->wave = 2;
            if (f->wave == 2) {
                b->state = 2;
                b->timer = b->index * 2;
                b->count++;
                if (b->count >= f->rounds) b->state = -1;
            }
        }
        break;
    }
    if (b->lit == 1) b->shade = 0xE6;
    else b->shade = 0x46;
}
