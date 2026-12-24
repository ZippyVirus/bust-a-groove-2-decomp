/* shorty_panel.c -- the hinged two-quad panels of BAG2 Shorty's stage (stage id 5; BUST2.BIN entry 242 item 0,
 * overlay base 801DB1B8, Studio component Stages/Shorty): 801DF8D4, called by 801DF464 (at 801DF884) for each
 * panel, 14 a heavy frame. Readable representation; not built into the disc. Retail logic. A panel has six points:
 * four (+0x18) placed by its own rotation and position, and two (+0x08) by a second rotation whose y origin is the
 * first point's y (+0x1A), so the upper pair swings about that line. Quad 0 spans points 0 1 2 3, quad 1 points 2 3
 * 4 5 (screen points 0-1 from the second chain, 2-5 from the first). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;          /* PsyQ */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

typedef struct {                /* PsyQ POLY_FT4, 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

typedef struct {                /* 801E4F34, 0x60 bytes */
    s16 x, y, z;                /* +0x00 position */
    u8 pad06[2];
    SVECTOR upper[2];           /* +0x08 the swinging pair */
    SVECTOR lower[4];           /* +0x18 (lower[0].vy at +0x1A is the hinge height) */
    SVECTOR rot;                /* +0x38 */
    SVECTOR swing;              /* +0x40 */
    u8 pad48[0x18];
} ShortyPanel;

extern u8 *g_PrimNext;          /* 80052E10 */
extern MATRIX g_base_matrix;    /* 80052000 (the starting matrix of both chains) */
extern u8 g_strip_tex[];        /* 80055244: +0x0E u, +0x0F v, +0x14 clut, +0x16 tpage */
extern MATRIX g_CameraView;     /* 8005E4D0 (BSS) */
extern u32 *g_ot;               /* 8006EE88 (BSS) */
extern u8 g_strip_rect[];       /* 801E4084: +0x60 + 8q rectangle of quad q (u, v, w, h halfwords) */
extern ShortyPanel g_panels[];  /* 801E4F34 */

void SetPolyFT4(POLY_FT4 *p);                                   /* 8004AE6C */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);                       /* 8001EEF8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */
void SetRotMatrix(MATRIX *m);                                   /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                 /* 80045FDC */
void PointList_Project(SVECTOR *v, s32 *sxy, s32 *sz, s32 n);   /* 8001F278 */

/* 801DF8D4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 14 of 242 words, 32 bytes longer. */
void ShortyPanel_Draw(s16 index)
{
    s32 sxy[6];                 /* sp+0x10: [0..1] upper pair, [2..5] lower four */
    s32 sz[6];                  /* sp+0x30 */
    MATRIX view;                /* sp+0x50 */
    MATRIX body;                /* sp+0x70 */
    MATRIX swing;               /* sp+0x90 */
    ShortyPanel *s = &g_panels[index];
    s32 q;

    body = g_base_matrix;       /* the copy covers the 3x3 part; the translation is set just after */
    swing = g_base_matrix;
    view = g_CameraView;
    body.t[0] = s->x; body.t[1] = s->y; body.t[2] = s->z;
    RotMatrix(&s->rot, &body);
    CompMatrix(&view, &body, &body);
    SetRotMatrix(&body);
    SetTransMatrix(&body);
    PointList_Project(s->lower, &sxy[2], &sz[2], 4);
    swing.t[1] = s->lower[0].vy;
    RotMatrix(&s->swing, &swing);
    CompMatrix(&body, &swing, &swing);
    SetRotMatrix(&swing);
    SetTransMatrix(&swing);
    PointList_Project(s->upper, &sxy[0], &sz[0], 2);

    for (q = 0; q < 2; q++) {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        u8 *r = &g_strip_rect[0x60 + 8 * q];     /* each field read as its low byte */
        s32 depth;

        g_PrimNext += sizeof(POLY_FT4);
        SetPolyFT4(p);
        p->r0 = p->g0 = p->b0 = 0x80;
        p->clut = *(u16 *)&g_strip_tex[0x14] + 0x140;
        p->tpage = *(u16 *)&g_strip_tex[0x16];
        p->u0 = g_strip_tex[0x0E] + r[0];               p->v0 = g_strip_tex[0x0F] + r[2];
        p->u1 = g_strip_tex[0x0E] + r[0] + r[4] - 1;    p->v1 = g_strip_tex[0x0F] + r[2];
        p->u2 = g_strip_tex[0x0E] + r[0];               p->v2 = g_strip_tex[0x0F] + r[2] + r[6] - 1;
        p->u3 = g_strip_tex[0x0E] + r[0] + r[4] - 1;    p->v3 = g_strip_tex[0x0F] + r[2] + r[6] - 1;
        depth = ((sz[2 * q] + sz[2 * q + 3]) >> 3) - 0x60;
        if ((u32)depth < 0x1000) {
            *(s32 *)&p->x0 = sxy[2 * q];        /* the corners are only written for a drawn quad */
            *(s32 *)&p->x1 = sxy[2 * q + 1];
            *(s32 *)&p->x2 = sxy[2 * q + 2];
            *(s32 *)&p->x3 = sxy[2 * q + 3];
            /* addPrim(&g_ot[0x1C0 + depth], p) */
            p->tag = (p->tag & 0xFF000000) | (g_ot[0x1C0 + depth] & 0x00FFFFFF);
            g_ot[0x1C0 + depth] = (g_ot[0x1C0 + depth] & 0xFF000000) | ((u32)p & 0x00FFFFFF);
        }
    }
}
