/* shorty_strip.c -- a strip of 62 textured, Gouraud-shaded quads on BAG2 Shorty's stage (stage id 5; BUST2.BIN
 * entry 242 item 0, overlay base 801DB1B8, Studio component Stages/Shorty), drawn every frame by 801E33F8. Readable
 * representation; not built into the disc. Retail logic. Each of the 31 columns makes two quads: the upper half
 * spans row 0 and the midpoints of rows 0 and 1, the lower half spans those midpoints and row 1. Colours come from
 * a table of 64 halfwords (801E4CD4, one per point; only the low byte is a shade, the two halves of a midpoint are
 * averaged as signed halfwords). Every quad takes the same texture rectangle. */

#include "shorty_stage.h"

typedef struct {                /* PsyQ POLY_GT4, 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2; u8 u2, v2; u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3; u8 u3, v3; u16 pad3;
} POLY_GT4;

typedef struct { s16 x, y; } SXY;

extern s16 g_CameraYaw;                 /* 8005E532 */
void SetPolyGT4(POLY_GT4 *p);           /* 8004AEAC: len 12, code 0x3C */

/* 801E33F8 */
void ShortyStrip_Draw(void)
{
    SXY sxy[64];
    s32 sz[64];
    POLY_GT4 *p;
    s32 otz, yaw;
    s16 i, j;
    s16 *c = g_ShortyTrail.shade[0];

    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    PointList_Project(g_ShortyTrail.pt[0], (s32 *)sxy, sz, 64);
    for (i = 0; i < 31; i++) {
        for (j = 0; j < 2; j++) {
            p = NEXT_PRIM(POLY_GT4);
            SetPolyGT4(p);
            p->u0 = g_StageSheets[1].u + g_ShortyRects[21].u;
            p->v0 = g_StageSheets[1].v + g_ShortyRects[21].v + g_ShortyRects[21].h - 1;
            p->u1 = g_StageSheets[1].u + g_ShortyRects[21].u;
            p->v1 = g_StageSheets[1].v + g_ShortyRects[21].v;
            p->u2 = g_StageSheets[1].u + g_ShortyRects[21].u + g_ShortyRects[21].w - 1;
            p->v2 = g_StageSheets[1].v + g_ShortyRects[21].v + g_ShortyRects[21].h - 1;
            p->u3 = g_StageSheets[1].u + g_ShortyRects[21].u + g_ShortyRects[21].w - 1;
            p->v3 = g_StageSheets[1].v + g_ShortyRects[21].v;
            p->tpage = g_StageSheets[1].tpage;
            p->clut = g_StageSheets[1].clut + 0xC0;
            if (j == 0) {         /* the upper half: row 0 to the midpoints */
                otz = ((sz[i + 1] + ((sz[i] + sz[i + 32]) >> 1)) >> 3) - 0x60;
                if (otz >= 0 && otz < 0x1000) {
                    p->r0 = c[i] + 0x3C;
                    p->g0 = c[i] + 0x3C;
                    p->b0 = c[i] + 0x6E;
                    p->r1 = c[i + 1] + 0x3C;
                    p->g1 = c[i + 1] + 0x3C;
                    p->b1 = c[i + 1] + 0x6E;
                    p->r2 = (c[i] + c[i + 32] >> 1) + 0x3C;
                    p->g2 = (c[i] + c[i + 32] >> 1) + 0x3C;
                    p->b2 = (c[i] + c[i + 32] >> 1) + 0x6E;
                    p->r3 = (c[i + 1] + c[i + 33] >> 1) + 0x3C;
                    p->g3 = (c[i + 1] + c[i + 33] >> 1) + 0x3C;
                    p->b3 = (c[i + 1] + c[i + 33] >> 1) + 0x6E;
                    p->x0 = sxy[i].x;
                    p->y0 = sxy[i].y;
                    p->x1 = sxy[i + 1].x;
                    p->y1 = sxy[i + 1].y;
                    p->x2 = (sxy[i].x + sxy[i + 32].x) >> 1;
                    p->y2 = (sxy[i].y + sxy[i + 32].y) >> 1;
                    p->x3 = (sxy[i + 1].x + sxy[i + 33].x) >> 1;
                    p->y3 = (sxy[i + 1].y + sxy[i + 33].y) >> 1;
                    addPrim(&g_OrderingTable[otz + 0x200], p);
                }
            } else {              /* the lower half; its far edge depends on which way the camera faces */
                yaw = (g_CameraYaw - 0x800) & 0xFFF;
                if (yaw > 0x400 && yaw < 0xC00)
                    otz = ((sz[i + 33] + ((sz[i + 1] + sz[i + 33]) >> 1)) >> 3) - 0x60;
                else
                    otz = ((sz[i + 32] + ((sz[i] + sz[i + 32]) >> 1)) >> 3) - 0x60;
                if (otz >= 0 && otz < 0x1000) {
                    p->r0 = (c[i] + c[i + 32] >> 1) + 0x3C;
                    p->g0 = (c[i] + c[i + 32] >> 1) + 0x3C;
                    p->b0 = (c[i] + c[i + 32] >> 1) + 0x6E;
                    p->r1 = (c[i + 1] + c[i + 33] >> 1) + 0x3C;
                    p->g1 = (c[i + 1] + c[i + 33] >> 1) + 0x3C;
                    p->b1 = (c[i + 1] + c[i + 33] >> 1) + 0x6E;
                    p->r2 = c[i + 32] + 0x3C;
                    p->g2 = c[i + 32] + 0x3C;
                    p->b2 = c[i + 32] + 0x6E;
                    p->r3 = c[i + 33] + 0x3C;
                    p->g3 = c[i + 33] + 0x3C;
                    p->b3 = c[i + 33] + 0x6E;
                    p->x0 = (sxy[i].x + sxy[i + 32].x) >> 1;
                    p->y0 = (sxy[i].y + sxy[i + 32].y) >> 1;
                    p->x1 = (sxy[i + 1].x + sxy[i + 33].x) >> 1;
                    p->y1 = (sxy[i + 1].y + sxy[i + 33].y) >> 1;
                    p->x2 = sxy[i + 32].x;
                    p->y2 = sxy[i + 32].y;
                    p->x3 = sxy[i + 33].x;
                    p->y3 = sxy[i + 33].y;
                    addPrim(&g_OrderingTable[otz + 0x240], p);
                }
            }
        }
    }
}
