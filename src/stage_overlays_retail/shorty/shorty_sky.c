/* shorty_sky.c -- the background sprites and backdrop of BAG2 Shorty's stage (stage id 5; BUST2.BIN entry 242 item
 * 0, overlay base 801DB1B8, Studio component Stages/Shorty): 801E1394, called once a frame from 801DB758. Shorty's
 * counterpart of Comet's CometSky_Draw (readable/comet_sky.c). Readable representation; not built into the disc.
 * Retail logic. The retail quirk: the backdrop TILE is added at the end of EACH pass, so it is added twice with
 * identical rectangle, colour and slot. Both copies sit next to each other in ot[0xFFF] (the sprites use ot[0xFFB +
 * pass]), the copy added second is drawn first and the first pass's copy repaints the same pixels. The panorama's
 * rate: one panorama pixel per camera yaw unit (the window is yaw & 0x3FF +-0x100), matched by the developers to
 * the 4:3 view. ShortySky_AddSprite maps both x edges x' = 256 + (x - 342) * 3 / 4 (y, h, UVs unchanged). Without
 * it the mountains and trees behind the fence ran ahead of the scenery as the camera turned ("the trees follow the
 * camera", user, 2026-11-16). WIDESCREEN off: the same memory as retail (ShortySkyWidescreen). */

#include "shorty_stage.h"

typedef struct { s32 x, y, w, h; s16 index; s16 pad; } SkyItem;       /* 20 bytes; a list ends with index 999 */
typedef struct { s32 u, v, w, h; u16 clut_add, pad; } SkySprite;       /* 801E429C, 20 bytes */
typedef struct { SkyItem *list[2]; } SkyLists;

extern SkyLists g_ShortySkyLists;       /* 801DB22C */
extern SkySprite g_ShortySkySprites[];  /* 801E429C */
extern RECT g_ShortyBackdropRect;       /* 801E4384 */
extern u8 g_ShortyBackdropColour[4];    /* 801E4350: 72 95 2A, mode FF (opaque, no mode packet) */
extern MATRIX g_CameraRot;              /* 8005E500 the camera rotation before the 1.6 x scale */
extern s16 g_ShortyPlatformHeading;     /* 801E4A9E */
extern s32 g_SkyTurning;                /* 8005E4CC: nonzero adds the platform's heading to the yaw */
extern s16 g_CameraYaw;                 /* 8005E532 */
void Tile_AddRect(RECT *rect, u8 *rgb, u32 *ot);                                       /* 8002E96C */
VECTOR *Gte_ApplyRotMatrixLV(VECTOR *v, VECTOR *out);  /* 8004540C: v by the loaded GTE rotation */

/* 801E17D8 (retail; called only from 801E1704). semi: 0 = opaque, else the blend mode + 1. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 106 words, 28 bytes longer. */
void ShortySky_AddSprite(u8 r, u8 g, u8 b, s32 x, s32 y, s32 w, s32 h, u16 u, u16 v, u16 clut,
                         s16 du, s16 dv, u16 tpage, s32 semi, u32 *ot)
{
    POLY_FT4 *q = NEXT_PRIM(POLY_FT4);
    SetPolyFT4(q);
    if (semi != 0) {
        SetSemiTrans(q, 1);
        tpage |= (semi - 1) << 5;
    }
    q->r0 = r;
    q->g0 = g;
    q->b0 = b;
    q->clut = clut;
    q->tpage = tpage;
    q->u0 = u;
    q->v0 = v;
    q->u1 = u + du;
    q->v1 = v;
    q->u2 = u;
    q->v2 = v + dv;
    q->u3 = u + du;
    q->v3 = v + dv;
    q->x0 = x;
    q->y0 = y;
    q->x1 = x + w;
    q->y1 = y;
    q->x2 = x;
    q->y2 = y + h;
    q->x3 = x + w;
    q->y3 = y + h;
    addPrim(ot, q);
}

/* 801E1394. The horizon: the camera's forward direction (the third row of g_CameraRot, x and z, y = 0) turned by
 * the GTE rotation matrix the previous effect left loaded (8004540C), pushed out x7 and projected with the camera:
 * its screen y is the sky's horizon line. The panorama: each item is a sprite at panorama x (0..0x3FF, one unit per
 * yaw step) seen through a 0x200-wide window centred on -yaw (& 0x3FF), tested here and one turn (0x400) either
 * side. Two passes: list 0 into ot[0xFFB], list 1 into ot[0xFFC], each followed by the backdrop TILE (from the
 * horizon to the bottom, 512 wide) at ot[0xFFF]: the back of the ordering table, so all 3D scenery covers them. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 8 of 273 words, 144 bytes shorter. */
void ShortySky_Draw(void)
{
    SkyLists lists = g_ShortySkyLists;
    VECTOR fwd;
    SVECTOR far;
    SVECTOR sxy;                /* RotTransPers stores one screen position (x, y) */
    s32 depth, flag;
    s16 yaw;
    s16 left, off, i;
    s32 right;
    s16 sy;
    SkyItem *it;

    fwd.vx = g_CameraRot.m[2][0];
    fwd.vy = 0;
    fwd.vz = g_CameraRot.m[2][2];
    Gte_ApplyRotMatrixLV(&fwd, &fwd);
    far.vx = fwd.vx + ((fwd.vx << 2) + (fwd.vx << 1));
    far.vy = 0;
    far.vz = fwd.vz + ((fwd.vz << 2) + (fwd.vz << 1));
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    RotTransPers(&far, (s32 *)&sxy, &depth, &flag);
    sy = sxy.vy;
    if (g_SkyTurning == 0)
        yaw = -g_CameraYaw & 0x3FF;
    else
        yaw = (-g_CameraYaw - g_ShortyPlatformHeading) & 0x3FF;
    left = yaw - 0x100;
    right = yaw + 0x100;
    for (i = 0; i < 2; i++) {
        it = lists.list[i];
        while (it->index != 999) {
            off = 9999;
            if (left < it->x + g_ShortySkySprites[it->index].w * 2 && it->x < right)
                off = left;
            if (left < it->x + 0x400 + g_ShortySkySprites[it->index].w * 2 && it->x + 0x400 < right)
                off = left - 0x400;
            if (left < it->x - 0x400 + g_ShortySkySprites[it->index].w * 2 && it->x - 0x400 < right)
                off = left + 0x400;
            if (off != 9999)
                ShortySky_AddSprite(0x80, 0x80, 0x80, it->x - off, sy - it->y, it->w, it->h, g_ShortySkySprites[it->index].u, g_ShortySkySprites[it->index].v,
                                    g_StageSheets[1].clut + g_ShortySkySprites[it->index].clut_add, g_ShortySkySprites[it->index].w - 1, g_ShortySkySprites[it->index].h - 1, g_StageSheets[1].tpage, 0,
                                    &g_OrderingTable[0xFFB + i]);
            it++;
        }
        g_ShortyBackdropRect.x = 0;
        g_ShortyBackdropRect.y = sy;
        g_ShortyBackdropRect.w = 0x200;
        g_ShortyBackdropRect.h = 0xF0 - sy;
        if (g_ShortyBackdropRect.y < 1)
            g_ShortyBackdropRect.y = 0;
        if (g_ShortyBackdropRect.h < 1)
            g_ShortyBackdropRect.h = 0;
        Tile_AddRect(&g_ShortyBackdropRect, g_ShortyBackdropColour, &g_OrderingTable[0xFFF]);
        g_StageObjectsReset = 0xCAB85801;
    }
}
