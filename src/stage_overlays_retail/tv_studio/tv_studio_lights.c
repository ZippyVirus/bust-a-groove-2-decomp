/*
 * tv_studio_lights.c -- the light bulbs of the ending TV studio (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8).
 * Retail reconstruction.
 *
 *   801DE2A4  Studio_DrawLamps     18 large bulbs in red, green and blue
 *   801DE4D0  Studio_DrawBulbs     63 small white bulbs, the running light in the palette, and the blinking sign
 *
 * Node 1 of the set is never seen as a model. Its corners are the places of the bulbs: 0..62 the small ones, 63..80 the
 * large ones. They are stored in quarter units, so each is shifted right by two. Every bulb is one glow picture, always
 * turned to the camera.
 */
#include "tv_studio_stage.h"

typedef struct { s16 r, g, b; } BulbColour;
typedef struct { s16 r, g, b, semi; } BulbShade;        /* semi: 0 opaque, else blend mode + 1 */

extern BulbColour g_StudioLampColour[];         /* 801E7CE0: 18 */
extern s16 g_StudioLampTick;                    /* 801E7D4C */
extern s16 g_StudioLampPhase;                   /* 801E7D4E */
extern BulbShade g_StudioBulbShade[];           /* 801E7D50: bright, dim */
extern u8 g_StudioCycleRow[];                   /* 801E7D60: 0 1 2 3 2 1 */
extern s16 g_StudioBulbTick;                    /* 801E7D66 */
extern s16 g_StudioBulbPhase;                   /* 801E7D68 */
extern s16 g_StudioSignTick;                    /* 801E7D6A */

/* Every second frame the odd and the even bulbs change places: the ones whose turn it is are nearly dark (0x10). */
void Studio_DrawLamps(void)                                             /* 801DE2A4 */
{
    SpriteRecord *spr = &g_StageSprites[1];
    StageMesh *mesh;
    SVECTOR pos;
    s16 i, k;

    g_StudioLampTick++;
    g_StudioLampTick %= 2;
    if (g_StudioLampTick == 0) {
        g_StudioLampPhase++;
        g_StudioLampPhase %= 2;
    }
    mesh = g_StageObject->node[1].mesh;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 63, k = 0; i < 81; i++, k++) {
        s32 r = g_StudioLampColour[k].r;
        s32 g = g_StudioLampColour[k].g;
        s32 b = g_StudioLampColour[k].b;
        s16 odd = i % 2;

        if (g_StudioLampPhase == odd) {
            if (r) r = 0x10;
            else if (g) g = 0x10;
            else b = 0x10;
        }
        pos.vx = mesh->v[i].vx >> 2;
        pos.vy = mesh->v[i].vy >> 2;
        pos.vz = mesh->v[i].vz >> 2;
        Sprite3D_DrawFT4(r, g, b, &pos, 0xD8, 0xD8, spr->clut + 0x100, 0x28, 0x28, spr->tpage, 0x40, 2,
                         g_OrderingTable - 0x100);
    }
}

/* Bright and dim bulbs change places every fourth frame. With the lamps off all of them are dull and do not glow. */
void Studio_DrawBulbs(void)                                             /* 801DE4D0 */
{
    StudioState *st = &g_Studio;
    SpriteRecord *spr = &g_StageSprites[1];
    StageMesh *mesh;
    SVECTOR pos;
    RECT rect;
    s16 i;

    g_StudioBulbTick++;
    if (g_StudioBulbTick % 4 == 0) {
        g_StudioBulbPhase++;
        g_StudioBulbPhase %= 2;
    }
    mesh = g_StageObject->node[1].mesh;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    for (i = 0; i < 63; i++) {
        s32 r = g_StudioBulbShade[(g_StudioBulbPhase + i) % 2].r;
        s32 g = g_StudioBulbShade[(g_StudioBulbPhase + i) % 2].g;
        s32 b = g_StudioBulbShade[(g_StudioBulbPhase + i) % 2].b;
        s32 semi = g_StudioBulbShade[(g_StudioBulbPhase + i) % 2].semi;

        if (st->lamps == 0) {
            r = g = b = 0x18;
            semi = 0;
        }
        pos.vx = mesh->v[i].vx >> 2;
        pos.vy = mesh->v[i].vy >> 2;
        pos.vz = mesh->v[i].vz >> 2;
        Sprite3D_DrawFT4(r, g, b, &pos, 0xD8, 0xD8, spr->clut + 0x100, 0x28, 0x28, spr->tpage, 0x1C, semi,
                         g_OrderingTable - 0x100);
    }
    spr = &g_StageSprites[0];
    if (st->lamps == 0) {
        g_StageObject->nodeShown[0x18] = 0;
        g_StageObject->nodeShown[0x14] = 1;
    } else {                                            /* the running light: one of four palette rows a frame */
        g_StudioBulbTick &= 0xFFF;
        g_StageObject->nodeShown[0x18] = 1;
        g_StageObject->nodeShown[0x14] = 0;
        rect.x = spr->clutX;
        rect.y = spr->clutY + (g_StudioCycleRow[g_StudioBulbTick % 6] + 8);
        rect.w = 16;
        rect.h = 1;
        MoveImage(&rect, spr->clutX, spr->clutY);
    }
    if (st->lamps == 0) {
        g_StageObject->nodeShown[0x13] = 1;
        g_StageObject->nodeShown[2] = 0;
    } else {                                            /* the sign: 4 frames off, 12 on */
        g_StudioSignTick++;
        g_StudioSignTick %= 16;
        if (g_StudioSignTick >= 4) g_StageObject->nodeShown[2] = 1;
        else g_StageObject->nodeShown[2] = 0;
    }
}
