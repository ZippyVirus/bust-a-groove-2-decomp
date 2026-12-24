/* shorty_strip.c -- a strip of 62 textured, Gouraud-shaded quads on BAG2 Shorty's stage (stage id 5; BUST2.BIN
 * entry 242 item 0, overlay base 801DB1B8, Studio component Stages/Shorty), drawn every frame by 801E33F8. Readable
 * representation; not built into the disc. Retail logic. Each of the 31 columns makes two quads: the upper half
 * spans row 0 and the midpoints of rows 0 and 1, the lower half spans those midpoints and row 1. Colours come from
 * a table of 64 halfwords (801E4CD4, one per point; only the low byte is a shade, the two halves of a midpoint are
 * averaged as signed halfwords). Every quad takes the same texture rectangle. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct {                /* PsyQ POLY_GT4, 0x34 bytes */
    u32 tag;
    u8 r0, g0, b0, code;        /* +0x04 */
    s16 x0, y0;                 /* +0x08 */
    u8 u0, v0; u16 clut;        /* +0x0C */
    u8 r1, g1, b1, p1;          /* +0x10 */
    s16 x1, y1;                 /* +0x14 */
    u8 u1, v1; u16 tpage;       /* +0x18 */
    u8 r2, g2, b2, p2;          /* +0x1C */
    s16 x2, y2;                 /* +0x20 */
    u8 u2, v2; u16 pad2;        /* +0x24 */
    u8 r3, g3, b3, p3;          /* +0x28 */
    s16 x3, y3;                 /* +0x2C */
    u8 u3, v3; u16 pad3;        /* +0x30 */
} POLY_GT4;

typedef struct { s16 x, y; } SXY;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

extern u8 *g_PrimNext;            /* 80052E10: primitive bump allocator */
extern u8 g_strip_tex[];        /* 80055244: +0x3E u, +0x3F v, +0x44 clut, +0x46 tpage of the stage texture */
extern s16 g_camera_yaw;        /* 8005E532 (BSS) */
extern u8 g_CameraView[];       /* 8005E4D0 */
extern u32 *g_ot;               /* 8006EE88 (BSS) */
/* Overlay data */
extern s16 g_strip_shade[64];   /* 801E4CD4: row 0 then row 1 */
extern SVECTOR g_strip_points[64];  /* 801E4AD4 = g_strip_shade - 0x200 */
extern u8 g_strip_rect[];       /* 801E4084: +0xA8 u, +0xAA v, +0xAC width, +0xAE height (bytes of halfwords) */

void PointList_Project(SVECTOR *v, SXY *sxy, s32 *sz, s32 n);      /* 8001F278: RotTransPers per point, sz = depth * 4 */
void SetPolyGT4(POLY_GT4 *p);                                    /* 8004AEAC: len 12, code 0x3C */
void SetRotMatrix(void *m);                                      /* 80045F4C */
void SetTransMatrix(void *m);                                    /* 80045FDC */

#define SHADE(i, add)   ((u8)((u8)g_strip_shade[i] + (add)))
#define MIX(i, add)     ((u8)(((g_strip_shade[i] + g_strip_shade[(i) + 32]) >> 1) + (add)))

/* 801E33F8 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 23 of 449 words, 28 bytes shorter. */
void ShortyStrip_Draw(void)
{
    SXY sxy[64];                /* sp+0x10 */
    s32 sz[64];                 /* sp+0x110 */
    s16 col, half;

    SetRotMatrix(g_CameraView);
    SetTransMatrix(g_CameraView);
    PointList_Project(g_strip_points, sxy, sz, 64);

    for (col = 0; col < 31; col++) {
        s32 a = col, b = col + 1, c = col + 32, d = col + 33;      /* row 0: a b, row 1: c d */
        for (half = 0; half < 2; half++) {
            POLY_GT4 *p = (POLY_GT4 *)g_PrimNext;
            u8 u = g_strip_tex[0x3E] + g_strip_rect[0xA8], v = g_strip_tex[0x3F] + g_strip_rect[0xAA];
            u8 w = g_strip_rect[0xAC], h = g_strip_rect[0xAE];
            u32 depth, slot;

            g_PrimNext += sizeof(POLY_GT4);       /* allocated and set up even when it is not drawn */
            SetPolyGT4(p);
            p->u0 = u;         p->v0 = v + h - 1;
            p->u1 = u;         p->v1 = v;
            p->u2 = u + w - 1; p->v2 = v + h - 1;
            p->u3 = u + w - 1; p->v3 = v;
            p->tpage = *(u16 *)&g_strip_tex[0x46];
            p->clut = *(u16 *)&g_strip_tex[0x44] + 0xC0;

            if (half == 0) {
                depth = ((((sz[a] + sz[c]) >> 1) + sz[b]) >> 3) - 0x60;
                if (depth >= 0x1000)
                    continue;
                p->r0 = SHADE(a, 0x3C); p->g0 = SHADE(a, 0x3C); p->b0 = SHADE(a, 0x6E);
                p->r1 = SHADE(b, 0x3C); p->g1 = SHADE(b, 0x3C); p->b1 = SHADE(b, 0x6E);
                p->r2 = MIX(a, 0x3C);   p->g2 = MIX(a, 0x3C);   p->b2 = MIX(a, 0x6E);
                p->r3 = MIX(b, 0x3C);   p->g3 = MIX(b, 0x3C);   p->b3 = MIX(b, 0x6E);
                p->x0 = sxy[a].x; p->y0 = sxy[a].y;
                p->x1 = sxy[b].x; p->y1 = sxy[b].y;
                p->x2 = (sxy[a].x + sxy[c].x) >> 1; p->y2 = (sxy[a].y + sxy[c].y) >> 1;
                p->x3 = (sxy[b].x + sxy[d].x) >> 1; p->y3 = (sxy[b].y + sxy[d].y) >> 1;
                slot = depth + 0x200;
            } else {
                /* the far edge depends on which way the camera faces */
                s32 near = ((u32)(((g_camera_yaw - 0x800) & 0xFFF) - 0x401) < 0x7FF) ? sz[b] : sz[a];
                s32 far = ((u32)(((g_camera_yaw - 0x800) & 0xFFF) - 0x401) < 0x7FF) ? sz[d] : sz[c];
                depth = ((((near + far) >> 1) + far) >> 3) - 0x60;
                if (depth >= 0x1000)
                    continue;
                p->r0 = MIX(a, 0x3C);   p->g0 = MIX(a, 0x3C);   p->b0 = MIX(a, 0x6E);
                p->r1 = MIX(b, 0x3C);   p->g1 = MIX(b, 0x3C);   p->b1 = MIX(b, 0x6E);
                p->r2 = SHADE(c, 0x3C); p->g2 = SHADE(c, 0x3C); p->b2 = SHADE(c, 0x6E);
                p->r3 = SHADE(d, 0x3C); p->g3 = SHADE(d, 0x3C); p->b3 = SHADE(d, 0x6E);
                p->x0 = (sxy[a].x + sxy[c].x) >> 1; p->y0 = (sxy[a].y + sxy[c].y) >> 1;
                p->x1 = (sxy[b].x + sxy[d].x) >> 1; p->y1 = (sxy[b].y + sxy[d].y) >> 1;
                p->x2 = sxy[c].x; p->y2 = sxy[c].y;
                p->x3 = sxy[d].x; p->y3 = sxy[d].y;
                slot = depth + 0x240;
            }
            /* addPrim(&g_ot[slot], p) */
            p->tag = (p->tag & 0xFF000000) | (g_ot[slot] & 0x00FFFFFF);
            g_ot[slot] = (g_ot[slot] & 0xFF000000) | ((u32)p & 0x00FFFFFF);
        }
    }
}
