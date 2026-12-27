/* Heat's overlay ovl+0x2818 (P1 801CED28, P2 801D637C; costume 1 and 2 copies alike), USA BAG2: Heat_DrawHandGlow.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (221 words; the P2 copy is the same code
 * relocated). What it does, once per frame: steps the glow record at ovl+0x6430 (phase +0xC: 1 grows size and alpha
 * until the size reaches 0x80, 2 fades alpha to 0x40, 10 shrinks both to nothing and resets; the frame +0xB follows
 * the match timer), places it at the default right hand (node Heat_HandNode[5]: ApplyMatrixSV of the offset
 * ovl+0x40F4 by the node's matrix plus its translation), builds the screen matrix from the camera and the actor's
 * matrix, and draws it through ovl+0x2B8C with the side's texture-slot record (CharTexSlots[side][Heat]: u/v
 * +0x3E/+0x3F, +0x44, +0x46). The drawn scale is alpha * stage scale (stage object +4) / 256, a fourteenth of that
 * for a rider on the Robo-Z Gold stage (kind 11, side != g_Stage11Side), and alpha * scale / 512 whenever the
 * actor's matrix +0x14F4 is not 0x1000. Names: */

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_HEAT 0
#define CHAR_ROWS 19

typedef struct { s16 m[3][3]; int t[3]; } MATRIX;   /* PsyQ */
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;

typedef struct ModelNode {                       /* 0xB0 bytes */
    u8 opaque0[0x2C];
    MATRIX world;                                /* +0x2C world matrix (translation +0x40) */
    u8 opaque4C[0x64];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x005 */
    u8 opaque6[0x22];
    ModelNode *nodes;                            /* +0x028 */
    u8 opaque2C[0x14C4 - 0x2C];
    MATRIX matrix;                               /* +0x14C4 the dancer's root matrix */
    u8 opaque14E4[0x10];
    int scale_word;                              /* +0x14F4 (0x1000 = normal size) */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x3E];
    u8 u, v;                                     /* +0x3E, +0x3F */
    u8 opaque40[4];
    u16 h44;                                     /* +0x44 */
    u16 h46;                                     /* +0x46 */
} TexSlot;
typedef struct HandGlow {                        /* ovl+0x6430 */
    s16 pos[3];                                  /* +0x0 ApplyMatrixSV output, then + the node translation */
    u8 opaque6[2];
    u16 size;                                    /* +0x8 (its low byte is the drawn width/height) */
    u8 alpha;                                    /* +0xA */
    u8 frame;                                    /* +0xB */
    u8 phase;                                    /* +0xC */
} HandGlow;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u8 *g_StageObject;                        /* 8008A2C8 */
extern s8 g_Stage11Side;                         /* 801EA08C the giant's side on stage 11 */
extern u32 g_MatchTimer;                         /* 8006EE78 */
extern u32 g_Unk6EE80;                           /* 8006EE80 */
extern void *g_OrderingTable;                    /* 8006EE88 */
extern int g_FrameStep;                          /* 8006EE8C */
extern MATRIX g_CameraMatrix;                    /* 8005E4D0 */
extern u8 Heat_HandNode[11];                     /* ovl+0x4E49 node numbers (heat_setup.c) */
extern SVECTOR Heat_GlowOffset;                  /* ovl+0x40F4 */
extern HandGlow Heat_Glow;                       /* ovl+0x6430 */

void ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);   /* 80045D7C */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);        /* 8004572C */
void SetRotMatrix(MATRIX *m);                    /* 80045F4C */
void SetTransMatrix(MATRIX *m);                  /* 80045FDC */
void Heat_Ovl2B8C(int w, int h, int d, SVECTOR *pos, /* ovl+0x2B8C the glow sprite */
                  int u, int v, int h44, int sw, int sh, int h46, int scale, int mode, void *ot);

void Heat_DrawHandGlow(Actor *actor)
{
    ModelNode *hand = &actor->nodes[Heat_HandNode[5]];
    TexSlot *tex = CharTexSlots[actor->side][CHAR_HEAT];
    MATRIX m;
    SVECTOR pos;
    u8 *stage;
    u8 bank, kind;
    int scale;
    s16 drawn;

    Heat_Glow.frame = (g_MatchTimer >> 1) & 7;
    bank = ((g_Unk6EE80 >> 1) & 1) + 3;
    switch (Heat_Glow.phase) {
    case 1:                                      /* grow */
        Heat_Glow.alpha += g_FrameStep * 6;
        Heat_Glow.size += g_FrameStep * 8;
        if ((s16)Heat_Glow.size >= 0x80) {
            Heat_Glow.size = 0x80;
            Heat_Glow.phase++;
        }
        break;
    case 2:                                      /* fade to 0x40 */
        Heat_Glow.alpha -= g_FrameStep * 8;
        if (Heat_Glow.alpha <= 0x40) {
            Heat_Glow.alpha = 0x40;
            Heat_Glow.phase++;
        }
        break;
    case 10:                                     /* shrink away */
        Heat_Glow.alpha -= g_FrameStep * 4;
        Heat_Glow.size -= g_FrameStep * 8;
        if ((s16)Heat_Glow.size <= 0) {
            Heat_Glow.size = 0;
            Heat_Glow.alpha = 0;
            Heat_Glow.phase = 0;
        }
        break;
    }
    ApplyMatrixSV(&hand->world, &Heat_GlowOffset, (SVECTOR *)&Heat_Glow);
    Heat_Glow.pos[0] += (u16)hand->world.t[0];
    Heat_Glow.pos[1] += (u16)hand->world.t[1];
    Heat_Glow.pos[2] += (u16)hand->world.t[2];
    CompMatrix(&g_CameraMatrix, &actor->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    pos.vx = Heat_Glow.pos[0];
    pos.vy = Heat_Glow.pos[1];
    pos.vz = Heat_Glow.pos[2];
    stage = g_StageObject;
    scale = (Heat_Glow.alpha * *(s16 *)(stage + 4)) >> 8;
    drawn = scale;
    kind = stage[0];
    if (kind == 11 && actor->side != g_Stage11Side)
        drawn = (s16)(scale / 14);
    if (actor->scale_word != 0x1000)
        drawn = (Heat_Glow.alpha * *(s16 *)(g_StageObject + 4)) >> 9;
    Heat_Ovl2B8C((u8)Heat_Glow.size, (u8)Heat_Glow.size, (u8)Heat_Glow.size, &pos, (u8)(tex->u + Heat_Glow.frame * 32), (u8)(tex->v + 0xB4),
                 (u16)(tex->h44 + bank * 64), 0x20, 0x40, tex->h46, drawn, 2, g_OrderingTable);
}
