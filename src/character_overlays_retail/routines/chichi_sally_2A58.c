/* ChichiSally_DrawLight: Chichi and Sally's overlay, ovl+0x2A58 (P1 801CEF68, P2 801D65BC; costume 1 and 2 copies
 * alike), 944 bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (236 words; the P2
 * copy is the same code relocated). Called from ovl+0x27D8 (801CECE8) with a dancer index k (0 = Chichi, 1 = Sally:
 * g_DancerObjects[side][k]; Likely). What it does (Confirmed from the bytes; names Speculative): per dancer k a
 * light record (ovl+0x47A0 + 4k: level +0, on +2, previous on +3). It is on during the first 16 frames of every 128
 * (match timer >> 4 & 7 == 0). When it switches, a 16 x 1 VRAM line of the side's texture slot (CharTexSlots[side &
 * 1][14], +0x20/+0x22) is copied from row +6 / +7 (on, k 0 / other) or +8 / +9 (off) onto row +3 / +4. The level
 * climbs by 8 per frame step to 0x80 while on and falls to 0 while off; while above 0 it is drawn: a 32 x 32 sprite
 * (Sprite3D_DrawFT4) of grey level (low byte), at dancer k's node 0 (ApplyMatrixSV of the offset ovl+0x358C + 8k
 * plus node 0's translation), scaled by that dancer's scale words times 3/4 (as (v * 3 << 14) >> 16), with u/v
 * +0x3E + 0x80 / +0x3F + 0x40, clut +0x44 + (k + 10) * 64, +0x46, through the dancer's screen matrix. Both the
 * texture row and the dancers use side & 1. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

#define CHAR_ROWS 19
#define CHAR_CHICHI 14

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;   /* PsyQ libgte */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 x, y, w, h; } RECT;
typedef struct ModelNode {             /* 0xB0 bytes */
    u8 opaque0[0x2C];
    MATRIX world;                      /* +0x2C (translation +0x40) */
    u8 opaque4C[0x64];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x005 */
    u8 opaque6[0x22];
    ModelNode *nodes;                  /* +0x028 */
    u8 opaque2C[0x14C4 - 0x2C];
    MATRIX matrix;                     /* +0x14C4 */
    u8 opaque14E4[4];
    int scale_a;                       /* +0x14E8 */
    u8 opaque14EC[0xC];
    int scale_b;                       /* +0x14F8 */
    u8 opaque14FC[0xC];
    int scale_c;                       /* +0x1508 */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x20];
    s16 line_x, line_y;                /* +0x20 / +0x22 */
    u8 opaque24[0x1A];
    u8 u, v;                           /* +0x3E, +0x3F */
    u8 opaque40[4];
    u16 clut;                          /* +0x44 */
    u16 tpage;                         /* +0x46 */
} TexSlot;
typedef struct Light {                 /* ovl+0x47A0, one per dancer */
    s16 level;                         /* +0 0..0x80 */
    u8 on;                             /* +2 */
    u8 was_on;                         /* +3 */
} Light;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern Actor *g_DancerObjects[2][2];   /* 80060E30 [side][dancer] */
extern u32 g_MatchTimer;               /* 8006EE78 */
extern int g_FrameStep;                /* 8006EE8C */
extern void *g_OrderingTable;          /* 8006EE88 */
extern MATRIX g_CameraMatrix;          /* 8005E4D0 */
extern SVECTOR g_ChichiLightOffset[2]; /* ovl+0x358C */
extern Light g_ChichiLight[2];         /* ovl+0x47A0 */

int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);   /* 80045D7C */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);        /* 8004572C */
void SetRotMatrix(MATRIX *m);          /* 80045F4C */
void SetTransMatrix(MATRIX *m);        /* 80045FDC */
void Sprite3D_DrawFT4(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h, /* 8002DDE4 */
                      int tpage, int scale, int mode, void *ot);

/* one of the four palette-row copies (row `from` of the character's lines onto row `to`) */
#define LINE(from, to) \
    r.x = t->line_x; \
    r.y = t->line_y + (from); \
    r.w = 0x10; \
    r.h = 1; \
    MoveImage(&r, t->line_x, t->line_y + (to));

void ChichiSally_DrawLight(Actor *a, int which)
{
    s16 k = which;                     /* a short parameter: the callee sign-extends the low half */
    Light *l = &g_ChichiLight[k];
    TexSlot *t = CharTexSlots[a->side & 1][CHAR_CHICHI];
    RECT r;
    Actor *d;
    ModelNode *n;
    SVECTOR pos;
    MATRIX m;
    int size;
    s16 scale;

    l->was_on = l->on;
    if (((g_MatchTimer >> 4) & 7) == 0)
        l->on = 1;
    else
        l->on = 0;
    if (l->on != l->was_on) {
        if (l->on) {
            if (k == 0) {
                LINE(6, 3)
            } else {
                LINE(7, 4)
            }
        } else {
            if (k == 0) {
                LINE(8, 3)
            } else {
                LINE(9, 4)
            }
        }
    }
    if (l->on) {
        l->level += g_FrameStep * 8;
        if (l->level >= 0x80)
            l->level = 0x80;
    } else {
        if ((l->level -= g_FrameStep * 8) <= 0)
            l->level = 0;
    }
    if (l->level <= 0)
        return;
    d = g_DancerObjects[a->side & 1][k];
    n = d->nodes;
    ApplyMatrixSV(&n->world, &g_ChichiLightOffset[k], &pos);
    pos.vx += (u16)n->world.t[0];
    pos.vy += (u16)n->world.t[1];
    pos.vz += (u16)n->world.t[2];
    size = d->scale_a;
    size *= d->scale_b;
    size >>= 12;
    size *= d->scale_c;
    size >>= 12;
    scale = size * 3 >> 2;
    CompMatrix(&g_CameraMatrix, &g_DancerObjects[a->side & 1][k]->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    Sprite3D_DrawFT4((u8)l->level, (u8)l->level, (u8)l->level, &pos, (u8)(t->u + 0x80), (u8)(t->v + 0x40),
                     (u16)(t->clut + (k + 10) * 64), 0x20, 0x20, t->tpage, scale, 2, g_OrderingTable);
}
