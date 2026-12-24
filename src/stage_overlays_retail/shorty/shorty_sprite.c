/* shorty_sprite.c -- the 32 linked semi-transparent sprites of BAG2 Shorty's stage (stage id 5; BUST2.BIN entry 242
 * item 0, overlay base 801DB1B8, Studio component Stages/Shorty): 801E2E64, called once per sprite (index 0..31, in
 * order) by 801DC90C after 801DCD40 has moved that sprite's record. Readable representation; not built into the
 * disc. Retail logic. Each sprite is a 100 x 100 square (corners at +-0x32) turned about y by its record's angle,
 * scaled, placed at its record's position and projected with RotTransPers4. Its right edge is then replaced by the
 * previous sprite's left edge, so the 31 drawn quads form one continuous ribbon; sprite 0 only provides the first
 * edge and is never drawn. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;          /* PsyQ */
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

typedef struct {                /* PsyQ POLY_FT4, 0x28 bytes */
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;

typedef struct {                /* 801E4394, 0x38 bytes */
    POLY_FT4 *prim;             /* +0x00 this frame's packet (read by the next sprite) */
    u8 pad04[8];
    s16 x, y, z;                /* +0x0C position (the model translation) */
    u8 pad12[10];
    VECTOR scale;               /* +0x1C (ScaleMatrix) */
    s16 angle;                  /* +0x2C y rotation */
    u8 pad2e[4];
    s16 hidden;                 /* +0x32 nonzero: not linked */
    s16 timer;                  /* +0x34 (counted down by 801DCD40) */
    u8 pad36[2];
} ShortySprite;

extern u8 *g_PrimNext;          /* 80052E10 */
extern u8 g_strip_tex[];        /* 80055244: +0x3E u, +0x3F v, +0x44 clut, +0x46 tpage of the stage texture */
extern MATRIX g_CameraView;     /* 8005E4D0 (BSS) */
extern u32 *g_ot;               /* 8006EE88 (BSS) */
/* Overlay data */
extern MATRIX g_sprite_base;    /* 801DB208: the model matrix before the y rotation */
extern u8 g_strip_rect[];       /* 801E4084: +0x50 rectangle A (u, v, w, h halfwords), +0x58 rectangle B */
extern ShortySprite g_sprites[32];  /* 801E4394 */

void SetPolyFT4(POLY_FT4 *p);                                   /* 8004AE6C */
void SetSemiTrans(POLY_FT4 *p, s32 abe);                        /* 8004AD9C */
MATRIX *RotMatrixY(s32 r, MATRIX *m);                           /* 80046E2C */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);                      /* 80045E0C */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */
void SetRotMatrix(MATRIX *m);                                   /* 80045F4C */
void SetTransMatrix(MATRIX *m);                                 /* 80045FDC */
s32 RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, /* 8004627C: returns the depth / 4 */
                  s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);

/* 801E2E64 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 357 words, 56 bytes shorter. */
void ShortySprite_Draw(s32 i)
{
    SVECTOR corner[4];          /* sp+0x28 */
    MATRIX view;                /* sp+0x48 */
    MATRIX model;               /* sp+0x68 */
    s32 p, flag;                /* sp+0x88, sp+0x8C */
    ShortySprite *s = &g_sprites[i];
    POLY_FT4 *q;
    u8 *r;
    s32 depth;

    corner[0].vx = -0x32; corner[0].vy = 0x32;  corner[0].vz = 0;
    corner[1].vx = 0x32;  corner[1].vy = 0x32;  corner[1].vz = 0;
    corner[2].vx = -0x32; corner[2].vy = -0x32; corner[2].vz = 0;
    corner[3].vx = 0x32;  corner[3].vy = -0x32; corner[3].vz = 0;
    model = g_sprite_base;

    q = s->prim = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += sizeof(POLY_FT4);
    SetPolyFT4(q);
    SetSemiTrans(q, 1);
    q->r0 = 0x64; q->g0 = 0x64; q->b0 = 0x78;
    q->clut = *(u16 *)&g_strip_tex[0x44] + 0x240;
    q->tpage = *(u16 *)&g_strip_tex[0x46] | 0x20;

    r = &g_strip_rect[0x50];                    /* rectangle A; each field is read as its low byte */
    q->u0 = g_strip_tex[0x3E] + r[0];               q->v0 = g_strip_tex[0x3F] + r[2];
    q->u1 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v1 = g_strip_tex[0x3F] + r[2];
    q->u2 = g_strip_tex[0x3E] + r[0];               q->v2 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
    q->u3 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v3 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
    if (i == 1) {                               /* the first drawn sprite: rectangle B */
        r = &g_strip_rect[0x58];
        q->u0 = g_strip_tex[0x3E] + r[0];               q->v0 = g_strip_tex[0x3F] + r[2];
        q->u1 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v1 = g_strip_tex[0x3F] + r[2];
        q->u2 = g_strip_tex[0x3E] + r[0];               q->v2 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
        q->u3 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v3 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
    }
    if (i == 31) {                              /* the last: rectangle B mirrored left-right */
        r = &g_strip_rect[0x58];
        q->u0 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v0 = g_strip_tex[0x3F] + r[2];
        q->u1 = g_strip_tex[0x3E] + r[0];               q->v1 = g_strip_tex[0x3F] + r[2];
        q->u2 = g_strip_tex[0x3E] + r[0] + r[4] - 1;    q->v2 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
        q->u3 = g_strip_tex[0x3E] + r[0];               q->v3 = g_strip_tex[0x3F] + r[2] + r[6] - 1;
    }

    view = g_CameraView;
    model.t[0] = s->x; model.t[1] = s->y; model.t[2] = s->z;
    RotMatrixY(s->angle, &model);
    ScaleMatrix(&model, &s->scale);
    CompMatrix(&view, &model, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    depth = RotTransPers4(&corner[0], &corner[1], &corner[2], &corner[3],
                          (s32 *)&q->x0, (s32 *)&q->x1, (s32 *)&q->x2, (s32 *)&q->x3, &p, &flag) - 0x60;

    if (i != 0) {                               /* join the previous sprite: its left edge is this one's right */
        q->x1 = g_sprites[i - 1].prim->x0; q->y1 = g_sprites[i - 1].prim->y0;
        q->x3 = g_sprites[i - 1].prim->x2; q->y3 = g_sprites[i - 1].prim->y2;
    }
    if ((u32)depth < 0x1000 && s->hidden == 0 && i != 0) {
        /* addPrim(&g_ot[0x1C0 + depth], q) */
        q->tag = (q->tag & 0xFF000000) | (g_ot[0x1C0 + depth] & 0x00FFFFFF);
        g_ot[0x1C0 + depth] = (g_ot[0x1C0 + depth] & 0xFF000000) | ((u32)q & 0x00FFFFFF);
    }
}
