/* shorty_sprite.c -- the 32 linked semi-transparent sprites of BAG2 Shorty's stage (stage id 5; BUST2.BIN entry 242
 * item 0, overlay base 801DB1B8, Studio component Stages/Shorty): 801E2E64, called once per sprite (index 0..31, in
 * order) by 801DC90C after 801DCD40 has moved that sprite's record. Readable representation; not built into the
 * disc. Retail logic. Each sprite is a 100 x 100 square (corners at +-0x32) turned about z by its record's angle,
 * scaled, placed at its record's position and projected with RotTransPers4. Its right edge is then replaced by the
 * previous sprite's left edge, so the 31 drawn quads form one continuous ribbon; sprite 0 only provides the first
 * edge and is never drawn. */

#include "shorty_stage.h"

extern MATRIX g_ShortySpriteBase;       /* 801DB208: the model matrix before the y rotation */
extern ShortySprite g_ShortyFlock[32];  /* 801E4394 */

/* 801E2E64 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 337 of 357 words, same size; only the preamble is scheduled differently: retail adds base and offset of the record
 * after the matrix loads. */
void ShortySprite_Draw(s32 i)
{
    SVECTOR corner[4];
    MATRIX view;
    MATRIX model;
    s32 p, flag, otz;
    ShortySprite *s = &g_ShortyFlock[i];

    setVector(&corner[0], -50, 50, 0);
    setVector(&corner[1], 50, 50, 0);
    setVector(&corner[2], -50, -50, 0);
    setVector(&corner[3], 50, -50, 0);
    model = g_ShortySpriteBase;
    s->prim = NEXT_PRIM(POLY_FT4);
    SetPolyFT4(s->prim);
    SetSemiTrans(s->prim, 1);
    s->prim->r0 = 0x64;
    s->prim->g0 = 0x64;
    s->prim->b0 = 0x78;
    s->prim->clut = g_StageSheets[1].clut + 0x240;
    s->prim->tpage = g_StageSheets[1].tpage | 0x20;
    s->prim->u0 = g_StageSheets[1].u + g_ShortyRects[10].u;
    s->prim->v0 = g_StageSheets[1].v + g_ShortyRects[10].v;
    s->prim->u1 = g_StageSheets[1].u + g_ShortyRects[10].u + g_ShortyRects[10].w - 1;
    s->prim->v1 = g_StageSheets[1].v + g_ShortyRects[10].v;
    s->prim->u2 = g_StageSheets[1].u + g_ShortyRects[10].u;
    s->prim->v2 = g_StageSheets[1].v + g_ShortyRects[10].v + g_ShortyRects[10].h - 1;
    s->prim->u3 = g_StageSheets[1].u + g_ShortyRects[10].u + g_ShortyRects[10].w - 1;
    s->prim->v3 = g_StageSheets[1].v + g_ShortyRects[10].v + g_ShortyRects[10].h - 1;
    if (i == 1) {               /* the first drawn sprite: the other rectangle */
        s->prim->u0 = g_StageSheets[1].u + g_ShortyRects[11].u;
        s->prim->v0 = g_StageSheets[1].v + g_ShortyRects[11].v;
        s->prim->u1 = g_StageSheets[1].u + g_ShortyRects[11].u + g_ShortyRects[11].w - 1;
        s->prim->v1 = g_StageSheets[1].v + g_ShortyRects[11].v;
        s->prim->u2 = g_StageSheets[1].u + g_ShortyRects[11].u;
        s->prim->v2 = g_StageSheets[1].v + g_ShortyRects[11].v + g_ShortyRects[11].h - 1;
        s->prim->u3 = g_StageSheets[1].u + g_ShortyRects[11].u + g_ShortyRects[11].w - 1;
        s->prim->v3 = g_StageSheets[1].v + g_ShortyRects[11].v + g_ShortyRects[11].h - 1;
    }
    if (i == 31) {              /* the last: the same, mirrored left to right */
        s->prim->u0 = g_StageSheets[1].u + g_ShortyRects[11].u + g_ShortyRects[11].w - 1;
        s->prim->v0 = g_StageSheets[1].v + g_ShortyRects[11].v;
        s->prim->u1 = g_StageSheets[1].u + g_ShortyRects[11].u;
        s->prim->v1 = g_StageSheets[1].v + g_ShortyRects[11].v;
        s->prim->u2 = g_StageSheets[1].u + g_ShortyRects[11].u + g_ShortyRects[11].w - 1;
        s->prim->v2 = g_StageSheets[1].v + g_ShortyRects[11].v + g_ShortyRects[11].h - 1;
        s->prim->u3 = g_StageSheets[1].u + g_ShortyRects[11].u;
        s->prim->v3 = g_StageSheets[1].v + g_ShortyRects[11].v + g_ShortyRects[11].h - 1;
    }
    view = g_CameraView;
    model.t[0] = s->pos.vx;
    model.t[1] = s->pos.vy;
    model.t[2] = s->pos.vz;
    RotMatrixZ(s->rot.vx, &model);
    ScaleMatrix(&model, &s->scale);
    CompMatrix(&view, &model, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    otz = RotTransPers4(&corner[0], &corner[1], &corner[2], &corner[3], (s32 *)&s->prim->x0, (s32 *)&s->prim->x1,
                        (s32 *)&s->prim->x2, (s32 *)&s->prim->x3, &p, &flag) - 0x60;
    if (i != 0) {               /* join the previous sprite: its left edge is this one's right */
        s->prim->x1 = (g_ShortyFlock - 1 + i)->prim->x0;
        s->prim->y1 = (g_ShortyFlock - 1 + i)->prim->y0;
        s->prim->x3 = (g_ShortyFlock - 1 + i)->prim->x2;
        s->prim->y3 = (g_ShortyFlock - 1 + i)->prim->y2;
    }
    if (otz >= 0 && otz < 0x1000 && s->rot.pad == 0 && i != 0)
        addPrim(&g_OrderingTable[otz + 0x1C0], s->prim);
}
