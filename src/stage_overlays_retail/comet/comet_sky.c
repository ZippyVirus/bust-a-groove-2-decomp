/*
 * comet_sky.c -- the background of BAG2 Comet's stage (BUST2.BIN entry 233 item 0). Retail reconstruction.
 *
 *   801E2360  CometSky_Draw
 *
 * Two lists of sprites on a panorama that is 0x400 units around, one unit for each step of the camera's heading. A window 0x200
 * wide around the heading decides which are drawn. Each sprite is tested three times, at its place and a whole turn to either
 * side, so that one across the seam is not lost. Below the horizon lies a plain rectangle. The horizon is the screen height
 * of a far point straight ahead at the camera's own height. Shorty's stage has the same routine (shorty_sky.c).
 */
#include "comet_stage.h"

typedef struct { s32 x, y, w, h; s16 index; s16 pad; } SkyItem;     /* 0x14 bytes; a list ends with index 999 */
typedef struct { s32 u, v, w, h; u16 clut_add, pad; } SkySprite;    /* 0x14 bytes */
typedef struct { SkyItem *list[2]; } SkyLists;

extern SkyLists g_CometSkyLists;            /* 801DB2D0 */
extern SkySprite g_CometSkySprites[];       /* 801E3FE8 */
extern u8 g_CometGroundColour[4];           /* 801E4344 */
extern MATRIX g_CameraRot;                  /* 8005E500 the camera's rotation before its x row is widened */
extern s16 g_CameraYaw;                     /* 8005E532 */
void Tile_AddRect(RECT *rect, u8 *rgb, u32 *ot);                  /* 8002E96C */
VECTOR *VectorNormal(VECTOR *v, VECTOR *out);                     /* 8004540C */

/* PsyQ libgpu.h */
#define setUVWH(p, _u, _v, _w, _h) \
    (p)->u0 = (_u), (p)->v0 = (_v), (p)->u1 = (_u) + (_w), (p)->v1 = (_v), (p)->u2 = (_u), (p)->v2 = (_v) + (_h), \
    (p)->u3 = (_u) + (_w), (p)->v3 = (_v) + (_h)
#define setXYWH(p, _x, _y, _w, _h) \
    (p)->x0 = (_x), (p)->y0 = (_y), (p)->x1 = (_x) + (_w), (p)->y1 = (_y), (p)->x2 = (_x), (p)->y2 = (_y) + (_h), \
    (p)->x3 = (_x) + (_w), (p)->y3 = (_y) + (_h)

void CometSky_Draw(void)                                                /* 801E2360 */
{
    SkyLists lists = g_CometSkyLists;
    VECTOR fwd;
    SVECTOR far;
    SVECTOR sxy;
    RECT ground;
    s32 depth, flag;
    s16 yaw;
    s16 left, off, i;
    s32 right;
    s16 sy;
    SkyItem *it;
    POLY_FT4 *q;
    SkySprite *sprite = g_CometSkySprites;

    fwd.vx = g_CameraRot.m[2][0];
    fwd.vy = 0;
    fwd.vz = g_CameraRot.m[2][2];
    VectorNormal(&fwd, &fwd);
    far.vx = fwd.vx + ((fwd.vx << 2) + (fwd.vx << 1));
    far.vy = 0;
    far.vz = fwd.vz + ((fwd.vz << 2) + (fwd.vz << 1));
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    RotTransPers(&far, (s32 *)&sxy, &depth, &flag);
    sy = sxy.vy;
    yaw = -g_CameraYaw & 0x3FF;
    left = yaw - 0x100;
    right = yaw + 0x100;
    for (i = 0; i < 2; i++) {
        it = lists.list[i];
        while (it->index != 999) {
            off = 9999;
            if (left < it->x + sprite[it->index].w * 2 && it->x < right)
                off = left;
            if (left < it->x + 0x400 + sprite[it->index].w * 2 && it->x + 0x400 < right)
                off = left - 0x400;
            if (left < it->x - 0x400 + sprite[it->index].w * 2 && it->x - 0x400 < right)
                off = left + 0x400;
            if (off != 9999) {
                q = NEXT_PRIM(POLY_FT4);
                SetPolyFT4(q);
                q->r0 = 0x64;
                q->g0 = 0x64;
                q->b0 = 0x64;
                q->clut = g_CometSheets[3].clut + sprite[it->index].clut_add;
                q->tpage = g_CometSheets[3].tpage;
                setUVWH(q, sprite[it->index].u, sprite[it->index].v, sprite[it->index].w - 1, sprite[it->index].h - 1);
                setXYWH(q, it->x - off, sy - it->y, it->w, it->h);
                addPrim(&g_OrderingTable[0xFFF], q);
            }
            it++;
        }
    }
    ground.x = 0;
    ground.y = sy;
    ground.w = 0x200;
    ground.h = 0xF0 - sy;
    if (ground.h < 0) ground.h = 1;
    Tile_AddRect(&ground, g_CometGroundColour, &g_OrderingTable[0xFFF]);
}
