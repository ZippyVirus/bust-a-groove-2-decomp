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

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s32 x, y, w, h; s16 index; s16 pad; } SkyItem;       /* 20 bytes; a list ends with index 999 */
typedef struct { u16 u, pad0, v, pad1; s32 w, h; u16 clut_add, pad2; } SkySprite;   /* 801E429C, 20 bytes */

extern SkyItem *g_shorty_sky_lists[2];  /* 801DB22C */
extern SkySprite g_shorty_sky_sprites[];/* 801E429C */
extern s16 g_backdrop_rect[4];          /* 801E4384: x, y, w, h */
extern u8 g_backdrop_colour[4];         /* 801E4350: 72 95 2A, mode FF (opaque, no mode packet) */
extern u8 g_strip_tex[];                /* 80055244: +0x44 clut base, +0x46 tpage */
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
extern MATRIX g_CameraRot;              /* 8005E500 the camera rotation before the 1.6 x scale */
extern u16 g_ShortyPlatformHeading;    /* 801E4A9E */
extern s32 g_sky_turning;               /* 8005E4CC: nonzero adds the overlay halfword 801E4A9E to the yaw */
extern u16 g_camera_yaw;                /* 8005E532 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern u32 *g_ot;                       /* 8006EE88 */
extern u32 g_8005E6B4;                  /* 8005E6B4: set to 0xCAB85801 after each pass (meaning not established) */

typedef struct {                /* PsyQ POLY_FT4, 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

extern u8 *g_PrimNext;          /* 80052E10 */
void Tile_AddRect(const s16 rect[4], const u8 rgb[4], u32 *ot);                       /* 8002E96C */
void SetPolyFT4(POLY_FT4 *p);                                                          /* 8004AE6C */
void SetSemiTrans(POLY_FT4 *p, s32 abe);                                               /* 8004AD9C */
void SetRotMatrix(MATRIX *m);                                                          /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                                        /* 80045FDC */
s32 RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);                             /* 800460AC */
VECTOR *Gte_ApplyRotMatrixLV(VECTOR *v, VECTOR *out);  /* 8004540C: v by the loaded GTE rotation */

/* 801E17D8 (retail; called only from 801E1704). semi: 0 = opaque, else the blend mode + 1. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 106 words, 28 bytes longer. */
void ShortySky_AddSprite(u8 r, u8 g, u8 b, s16 x, s16 y, s16 w, s16 h, u8 u, u8 v, u16 clut,
                         u8 du, u8 dv, u16 tpage, s32 semi, u32 *ot)
{
    POLY_FT4 *q = (POLY_FT4 *)g_PrimNext;

    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(q);
    if (semi != 0) {
        SetSemiTrans(q, 1);
        tpage |= ((s16)semi - 1) * 0x20;
    }
    q->r0 = r; q->g0 = g; q->b0 = b;
    q->clut = clut; q->tpage = tpage;
    q->u0 = u;      q->v0 = v;
    q->u1 = u + du; q->v1 = v;
    q->u2 = u;      q->v2 = v + dv;
    q->u3 = u + du; q->v3 = v + dv;
    q->x0 = x;     q->y0 = y;
    q->x1 = x + w; q->y1 = y;
    q->x2 = x;     q->y2 = y + h;
    q->x3 = x + w; q->y3 = y + h;
    /* addPrim(ot, q) */
    q->tag = (q->tag & 0xFF000000) | (*ot & 0x00FFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)q & 0x00FFFFFF);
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
    SkyItem *lists[2];          /* sp+0x40 */
    VECTOR fwd;                 /* sp+0x48 */
    SVECTOR far;                /* sp+0x58 */
    s32 sxy, depth, flag;
    s16 sy;
    u32 yaw;
    s32 window, window_end;
    s32 pass;

    fwd.vx = g_CameraRot.m[2][0];
    fwd.vz = g_CameraRot.m[2][2];
    fwd.vy = 0;
    lists[0] = g_shorty_sky_lists[0];
    lists[1] = g_shorty_sky_lists[1];
    Gte_ApplyRotMatrixLV(&fwd, &fwd);
    far.vy = 0;
    far.vx = (s16)fwd.vx * 7;
    far.vz = (s16)fwd.vz * 7;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    RotTransPers(&far, &sxy, &depth, &flag);
    sy = (s16)(sxy >> 16);
    if (g_sky_turning == 0)
        yaw = -(u32)g_camera_yaw;
    else
        yaw = -(u32)g_ShortyPlatformHeading - (u32)g_camera_yaw;
    window = (s16)((yaw & 0x3FF) - 0x100);
    window_end = (yaw & 0x3FF) + 0x100;

    for (pass = 0; pass < 2; pass = (s16)(pass + 1)) {
        SkyItem *it = lists[pass];

        while (it->index != 999) {
            SkySprite *sp = &g_shorty_sky_sprites[it->index];
            s32 x = it->x;
            s32 off = 9999;

            if (window < x + sp->w * 2 && x < window_end)
                off = window;
            if (window < x + g_shorty_sky_sprites[it->index].w * 2 + 0x400 && x + 0x400 < window_end)
                off = (s16)(window - 0x400);
            if (window < x + g_shorty_sky_sprites[it->index].w * 2 - 0x400 && x - 0x400 < window_end)
                off = (s16)(window + 0x400);
            if (off != 9999) {
                sp = &g_shorty_sky_sprites[it->index];
                ShortySky_AddSprite(0x80, 0x80, 0x80, x - off, sy - it->y, it->w, it->h, sp->u, sp->v,
                                    *(u16 *)&g_strip_tex[0x44] + sp->clut_add, (s16)(sp->w - 1), (s16)(sp->h - 1),
                                    *(u16 *)&g_strip_tex[0x46], 0, &g_ot[0xFFB + pass]);
            }
            it++;
        }
        g_backdrop_rect[0] = 0;
        g_backdrop_rect[3] = 0xF0 - sy;
        g_backdrop_rect[1] = sy;
        g_backdrop_rect[2] = 0x200;
        if (sy < 1)
            g_backdrop_rect[1] = 0;
        if (g_backdrop_rect[3] < 1)
            g_backdrop_rect[3] = 0;
        Tile_AddRect(g_backdrop_rect, g_backdrop_colour, &g_ot[0xFFF]);
        g_8005E6B4 = 0xCAB85801;
    }
}
