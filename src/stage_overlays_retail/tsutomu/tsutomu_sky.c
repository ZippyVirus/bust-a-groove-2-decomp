/*
 * tsutomu_sky.c -- the backdrop of BAG2 Tsutomu's stage and the two packet helpers it shares with the lamps.
 * Retail reconstruction.
 *
 *   801E1108  TsutomuSky_Draw            the moon and three rows of buildings, the first with its reflection
 *   801E175C  TsutomuSprite_Draw         a textured rectangle on the screen
 *   801E192C  TsutomuLine_Draw           a shaded line on the screen
 *   801E1AC8  TsutomuStage_FloorMatrix   the camera's matrix without the stage's own turn
 *
 * The backdrop is flat. A half turn of the camera moves it by 2048 dots, which is also its width, so a building is
 * looked for at its own place and one width to the left and right.
 */
#include "tsutomu_stage.h"
#include "../../main_executable_retail/scale_rows.h"

typedef struct { s32 x, y, w, h; s16 picture; } SkyItem;    /* 0x14 bytes; picture 999 ends a list */
typedef struct { SkyItem *row[3]; } SkyRows;
typedef struct { u8 u, v; s8 w, h; s16 clut, unused6; } SkyPicture;
typedef struct { u8 unk00[0x1E]; s16 attack; u8 unk20[0x12]; } MatchSide;   /* 0x32 bytes */

extern SkyRows g_TsutomuSkyRows;            /* 801DB200 */
extern SkyPicture g_TsutomuSkyPictures[];   /* 801E210C */
extern MATRIX g_CameraRot;                  /* 8005E500 the camera's rotation before its x row is widened */
extern SVECTOR g_CameraAngles;              /* 8005E530 */
extern s16 g_CameraYaw;                     /* 8005E532 */
extern s16 g_CameraDistance;                /* 8005E548 */
extern s32 g_CameraRollShake;               /* 8005E4C0 added while either side attacks */
extern MatchSide g_MatchSide[2];            /* 8005FC18 */

VECTOR *VectorNormal(VECTOR *v, VECTOR *out);                     /* 8004540C */
void TransMatrix(MATRIX *m, VECTOR *v);                           /* 80045DDC */

/* -1 for a positive number, 1 for a negative one */
#define AGAINST(v) ((((v) >> 31) & 1) * 2 - 1)

s32 TsutomuSky_Draw(s32 height)                                         /* 801E1108 */
{
    SkyRows rows = g_TsutomuSkyRows;
    VECTOR fwd;
    SVECTOR far[4];                         /* three are used */
    DVECTOR sxy[3];
    MATRIX m;
    s32 depth, flag;
    s16 yaw, left, off;
    s32 right, turn, i;
    SkyItem *it;

    fwd.vx = g_CameraRot.m[2][0];
    fwd.vy = 0;
    fwd.vz = g_CameraRot.m[2][2];
    VectorNormal(&fwd, &fwd);
    far[0].vx = (AGAINST(fwd.vx) << 8) + ((s16)fwd.vx << 3);
    far[0].vy = 0;
    far[0].vz = (AGAINST(fwd.vz) << 8) + ((s16)fwd.vz << 3);
    far[1].vx = (AGAINST(fwd.vx) << 8) + ((s16)fwd.vx << 3);
    far[1].vy = 0;
    far[1].vz = (AGAINST(fwd.vz) << 8) + ((s16)fwd.vz << 3);
    far[2].vx = (AGAINST(fwd.vx) << 8) + ((s16)fwd.vx << 3);
    far[2].vy = 0;
    far[2].vz = (AGAINST(fwd.vz) << 8) + ((s16)fwd.vz << 3);
    SetRotMatrix(&g_CameraView);
    m.t[0] = 0;
    m.t[1] = g_CameraView.t[1];
    m.t[2] = 0;
    SetTransMatrix(&m);
    RotTransPers3(&far[0], &far[1], &far[2], (s32 *)&sxy[0], (s32 *)&sxy[1], (s32 *)&sxy[2], &depth, &flag);
    yaw = (-g_CameraYaw - g_TsutomuFloat.vy) & 0x7FF;
    left = yaw - 0x100;
    right = yaw + 0x100;
    turn = (-g_CameraYaw - g_TsutomuFloat.vy) & 0xFFF;
    if (turn > 0 && turn < 0xC00)
        TsutomuSprite_Draw(128, 128, 128, 176 - ((turn - 0x600) >> 2), sxy[2].vy - 160, 160, 80, 0, 32,
                           g_TsutomuSheets[0].clut + 0x40, 80, 80, g_TsutomuSheets[0].tpage, 0, g_OrderingTable + 0xFF6);
    for (i = 0; i < 3; i++) {
        it = rows.row[i];
        while (it->picture != 999) {
            off = 9999;
            if (left < it->x + g_TsutomuSkyPictures[it->picture].w * 2 && it->x < right)
                off = left;
            if (left < it->x + 0x800 + g_TsutomuSkyPictures[it->picture].w * 2 && it->x + 0x800 < right)
                off = left - 0x800;
            if (left < it->x - 0x800 + g_TsutomuSkyPictures[it->picture].w * 2 && it->x - 0x800 < right)
                off = left + 0x800;
            if (off != 9999) {
                if (i != 0) {
                    TsutomuSprite_Draw(74, 76, 95, it->x - off, sxy[i].vy - it->y, it->w, it->h,
                                       g_TsutomuSkyPictures[it->picture].u, g_TsutomuSkyPictures[it->picture].v,
                                       g_TsutomuSheets[5].clut + g_TsutomuSkyPictures[it->picture].clut,
                                       g_TsutomuSkyPictures[it->picture].w, g_TsutomuSkyPictures[it->picture].h,
                                       g_TsutomuSheets[5].tpage, 0, g_OrderingTable + 0xFF1 + i);
                } else {
                    TsutomuSprite_Draw(106, 106, 120, it->x - off, sxy[0].vy - it->y, it->w, it->h,
                                       g_TsutomuSkyPictures[it->picture].u, g_TsutomuSkyPictures[it->picture].v,
                                       g_TsutomuSheets[5].clut + g_TsutomuSkyPictures[it->picture].clut,
                                       g_TsutomuSkyPictures[it->picture].w, g_TsutomuSkyPictures[it->picture].h,
                                       g_TsutomuSheets[5].tpage, 0, g_OrderingTable + 0xFF1);
                    /* the water: three quarters as tall, upside down */
                    TsutomuSprite_Draw(35, 35, 40, it->x - off, sxy[0].vy, it->w, (it->h >> 1) + (it->h >> 2),
                                       g_TsutomuSkyPictures[it->picture].u,
                                       g_TsutomuSkyPictures[it->picture].v + g_TsutomuSkyPictures[it->picture].h,
                                       g_TsutomuSheets[5].clut + g_TsutomuSkyPictures[it->picture].clut,
                                       g_TsutomuSkyPictures[it->picture].w, -g_TsutomuSkyPictures[it->picture].h,
                                       g_TsutomuSheets[5].tpage, 0, g_OrderingTable + 0xFF1);
                }
            }
            it++;
        }
    }
    return 1;
}

s32 TsutomuSprite_Draw(u8 r, u8 g, u8 b, s32 x, s32 y, s32 w, s32 h, u8 u, u8 v, u16 clut, s16 uw, s16 vh,
                       u16 tpage, s32 semi, u32 *ot)                    /* 801E175C */
{
    POLY_FT4 *p = NEXT_PRIM(POLY_FT4);
    s16 left, top, right, bottom;

    SetPolyFT4(p);
    if (semi) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->clut = clut;
    p->tpage = tpage;
    setUVWH(p, u, v, uw, vh);
    left = x - 256;
    top = y - 120;
    right = x + w - 256;
    bottom = y + h - 120;
    p->x0 = left + 256;
    p->y0 = top + 120;
    p->x1 = right + 256;
    p->y1 = top + 120;
    p->x2 = left + 256;
    p->y2 = bottom + 120;
    p->x3 = right + 256;
    p->y3 = bottom + 120;
    addPrim(ot, p);
    return 1;
}

s32 TsutomuLine_Draw(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, s16 x0, s16 y0, s16 x1, s16 y1, s32 semi,
                     u32 *ot)                                           /* 801E192C */
{
    LINE_G2 *p = NEXT_PRIM(LINE_G2);

    SetLineG2(p);
    p->r0 = r0;
    p->g0 = g0;
    p->b0 = b0;
    p->r1 = r1;
    p->g1 = g1;
    p->b1 = b1;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    addPrim(ot, p);
    if (semi) {
        p->code |= 2;
        *(u32 *)g_PrimNext = 1 << 24;                                   /* PsyQ setDrawTPage: one word long */
        { u32 mode = 0xE1000600;
 mode |= (semi - 1) << 5;
 ((DR_TPAGE *)g_PrimNext)->code[0] = mode; }
        addPrim(ot, g_PrimNext);
        g_PrimNext += sizeof(DR_TPAGE);
    }
    return 1;
}

s32 TsutomuStage_FloorMatrix(MATRIX *out)                               /* 801E1AC8 */
{
    MATRIX m;
    VECTOR *turned = (VECTOR *)0x1F800000;
    VECTOR *pos = (VECTOR *)0x1F800010;
    s32 *scale = (s32 *)0x1F800000;
    s32 roll;

    pos->vx = -g_CameraPos[0];
    pos->vy = -g_CameraPos[1];
    pos->vz = -g_CameraPos[2];
    if (g_CameraDistQuarter)
        pos->vz -= g_CameraDistance >> 2;
    else
        pos->vz -= g_CameraDistance;
    roll = g_CameraRoll;
    if (g_MatchSide[0].attack != 0 || g_MatchSide[1].attack != 0)
        roll += g_CameraRollShake;
    RotMatrix(&g_CameraAngles, &m);
    RotMatrixZ(roll, &m);
    ApplyMatrixLV(&m, pos, turned);
    TransMatrix(&m, turned);
    Copy32Bytes(out, &m);
    scale[0] = 0x199A;                                                  /* 1.6: the 512-dot picture's narrower pixels */
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    SCALE_ROWS(out, scale);
    out->t[0] = out->t[0] * scale[0] / 4096;
    return 1;
}
