/* shorty_panel.c -- the hinged two-quad panels of BAG2 Shorty's stage (stage id 5; BUST2.BIN entry 242 item 0,
 * overlay base 801DB1B8, Studio component Stages/Shorty): 801DF8D4, called by 801DF464 (at 801DF884) for each
 * panel, 14 a heavy frame. Readable representation; not built into the disc. Retail logic. A panel has six points:
 * four (+0x18) placed by its own rotation and position, and two (+0x08) by a second rotation whose y origin is the
 * first point's y (+0x1A), so the upper pair swings about that line. Quad 0 spans points 0 1 2 3, quad 1 points 2 3
 * 4 5 (screen points 0-1 from the second chain, 2-5 from the first). */

#include "shorty_stage.h"

typedef struct {                /* 801E4F34, 0x60 bytes */
    s16 x, y, z;                /* +0x00 position */
    u8 pad06[2];
    SVECTOR upper[2];           /* +0x08 the swinging pair */
    SVECTOR lower[4];           /* +0x18 (lower[0].vy at +0x1A is the hinge height) */
    SVECTOR rot;                /* +0x38 */
    SVECTOR swing;              /* +0x40 */
    u8 pad48[0x18];
} ShortyPanel;

extern ShortyPanel g_ShortyPanels[];    /* 801E4F34 */

/* 801DF8D4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 14 of 242 words, 32 bytes longer. */
void ShortyPanel_Draw(s16 index)
{
    s32 sxy[8];                 /* sp+0x10: [0..1] upper pair, [2..5] lower four */
    s32 sz[8];                  /* sp+0x30 */
    MATRIX view;                /* sp+0x50 */
    MATRIX body;                /* sp+0x70 */
    MATRIX swing;               /* sp+0x90 */
    ShortyPanel *s = &g_ShortyPanels[index];
    POLY_FT4 *p;
    s32 otz;
    s16 i;

    body = g_IdentityMatrix;
    swing = g_IdentityMatrix;
    view = g_CameraView;
    body.t[0] = s->x;
    body.t[1] = s->y;
    body.t[2] = s->z;
    Node_RotMatrix(&s->rot, &body);
    CompMatrix(&view, &body, &body);
    SetRotMatrix(&body);
    SetTransMatrix(&body);
    PointList_Project(s->lower, &sxy[2], &sz[2], 4);
    swing.t[1] = s->lower[0].vy;
    Node_RotMatrix(&s->swing, &swing);
    CompMatrix(&body, &swing, &swing);
    SetRotMatrix(&swing);
    SetTransMatrix(&swing);
    PointList_Project(s->upper, &sxy[0], &sz[0], 2);

    for (i = 0; i < 2; i++) {
        p = NEXT_PRIM(POLY_FT4);
        SetPolyFT4(p);
        p->r0 = 0x80;
        p->g0 = 0x80;
        p->b0 = 0x80;
        otz = ((sz[i * 2] + sz[i * 2 + 3]) >> 3) - 0x60;
        p->clut = g_StageSheets[0].clut + 0x140;
        p->tpage = g_StageSheets[0].tpage;
        p->u0 = g_StageSheets[0].u + g_ShortyRects[i + 12].u;
        p->v0 = g_StageSheets[0].v + g_ShortyRects[i + 12].v;
        p->u1 = g_StageSheets[0].u + g_ShortyRects[i + 12].u + g_ShortyRects[i + 12].w - 1;
        p->v1 = g_StageSheets[0].v + g_ShortyRects[i + 12].v;
        p->u2 = g_StageSheets[0].u + g_ShortyRects[i + 12].u;
        p->v2 = g_StageSheets[0].v + g_ShortyRects[i + 12].v + g_ShortyRects[i + 12].h - 1;
        p->u3 = g_StageSheets[0].u + g_ShortyRects[i + 12].u + g_ShortyRects[i + 12].w - 1;
        p->v3 = g_StageSheets[0].v + g_ShortyRects[i + 12].v + g_ShortyRects[i + 12].h - 1;
        if (otz >= 0 && otz < 0x1000) {         /* the corners are only written for a drawn quad */
            s32 *c = (s32 *)(i * 8 + (u32)sxy);

            *(s32 *)&p->x0 = c[0];
            *(s32 *)&p->x1 = c[1];
            *(s32 *)&p->x2 = c[2];
            *(s32 *)&p->x3 = c[3];
            addPrim(&g_OrderingTable[otz + 0x1C0], p);
        }
    }
}
