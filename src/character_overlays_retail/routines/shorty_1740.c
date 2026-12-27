/* Shorty's overlay ovl+0x1740 (P1 801CDC50, P2 801D52A4; costume 1 and 2 copies alike), USA BAG2: Shorty_DrawDrops.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (277 words; the P2 copy is the same code
 * relocated). Eight 0x14-byte sprite records at ovl+0x549C follow the model node it is given (translation
 * +0x40/+0x44/+0x48 plus each record's offsets +8/+0xA and the common height ovl+0x5548). Unless the game is paused
 * (g_PauseByte), phase 1 and 3 only follow; phase 2 advances the angle ovl+0x554C by 42 per frame step up to 0x800
 * (then phase 3) and moves each record up and down by sin(angle) * +0x10 and sets its +0xC to sin(2 angle or 0x1000
 * - 2 angle) * +0xE. Then it builds the screen matrix from the camera and the root matrix of the dancer named by
 * ovl+0x539C (or ovl+0x53A4, unless ovl+0x5407 == 10) and draws the eight through ovl+0x1DC8 with the side's
 * texture-slot record (CharTexSlots[side][Shorty]) and the stage object's colour bytes +0x9C..+0x9E: odd records
 * with u = +0x3E + 0xB4, 48 wide, OT - 60 entries; even ones with u = the slot byte +0xE + 0x30 * index + 0x80 (a
 * retail read that walks past the slot's fields), 52 wide, OT - 30. Names: Speculative (from this code only), g_*
 * from annotations.json. */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_SHORTY 5
#define CHAR_ROWS 19

typedef struct { s16 m[3][3]; int t[3]; } MATRIX;   /* PsyQ */
typedef struct ModelNode {
    u8 opaque0[0x40];
    int t[3];                                    /* +0x40 translation (the world matrix's, node +0x2C) */
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x005 */
    u8 opaque6[0x14C4 - 6];
    MATRIX matrix;                               /* +0x14C4 the dancer's root matrix */
} Actor;
typedef struct TexSlot {                         /* 0x30 bytes; CharTexSlots points at an array of them */
    u8 opaque0[0xE];
    u8 u, v;                                     /* +0x0E, +0x0F */
    u8 opaque10[4];
    u16 clut;                                    /* +0x14 */
    u16 tpage;                                   /* +0x16 */
    u8 opaque18[0x18];
} TexSlot;
typedef struct Drop {                            /* 0x14 bytes */
    s16 x, y, z;                                 /* +0x00 */
    s16 opaque6;
    s16 ox, oz;                                  /* +0x08, +0x0A offsets from the node */
    s16 hC;                                      /* +0x0C */
    s16 hE;                                      /* +0x0E amplitude of +0xC */
    s16 bob;                                     /* +0x10 amplitude of the bob */
    u8 down;                                     /* +0x12 nonzero: +0xC uses 0x1000 - 2 angle */
    u8 opaque13;
} Drop;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u8 g_PauseByte;                           /* 8005E7C4 */
extern s16 g_SinTable[];                         /* 8004F800 */
extern int g_FrameStep;                          /* 8006EE8C */
#define SIN(a) g_SinTable[(a) & 0xFFF]
extern u8 *g_OrderingTable;                      /* 8006EE88 */
extern u8 *g_StageObject;                        /* 8008A2C8 */
extern MATRIX g_CameraMatrix;                    /* 8005E4D0 */
extern Actor *Shorty_Dancer[3];                  /* ovl+0x539C [0], [2] = ovl+0x53A4 */
extern u8 Shorty_Ovl53BC[];                      /* ovl+0x53BC (+0x4B tested) */
extern Drop Shorty_Drops[8];                     /* ovl+0x549C */
extern u16 Shorty_DropY;                         /* ovl+0x5548 */
extern s16 Shorty_Ovl554A;                       /* ovl+0x554A */
extern u16 Shorty_DropAngle;                     /* ovl+0x554C */
extern u8 Shorty_DropPhase;                      /* ovl+0x554E */

void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);   /* 8004572C */
void SetRotMatrix(MATRIX *m);                    /* 80045F4C */
void SetTransMatrix(MATRIX *m);                  /* 80045FDC */
void Shorty_Ovl1DC8(int r, int g, int b, Drop *d, /* ovl+0x1DC8 the drop sprite */
                    int u, int v, int h44, int w, int h, int h46, int a554A, int hC, int zero, void *ot);

/* every drop follows the node, Shorty_DropY above it */
#define FOLLOW() \
    for (i = 0; i < 8; i++) { \
        d = &Shorty_Drops[i]; \
        d->x = (u16)at->t[0] + d->ox; \
        d->z = (u16)at->t[2] + d->oz; \
        d->y = (u16)at->t[1] + Shorty_DropY; \
    }

/* NONMATCHING (CC1PSX 2.95.2 -O2): 263 of 277 words, equal size. Only register choice and the order it causes are left:
 * retail keeps g_StageObject's upper half in $s6 and g_OrderingTable's in $s8 (swapped here), and shifts the doubled
 * angle in two steps, before the 0x1000 - angle form. About 200 equivalent spellings did not change it. */
void Shorty_DrawDrops(Actor *actor, ModelNode *at)
{
    TexSlot *tex = CharTexSlots[actor->side][CHAR_SHORTY];
    MATRIX m;
    int i;
    Drop *d;
    u16 a;
    s16 angle;

    if (g_PauseByte == 0) {
        switch (Shorty_DropPhase) {
        case 1:
            FOLLOW()
            break;
        case 2:
            Shorty_DropAngle += g_FrameStep * 42;
            if ((s16)Shorty_DropAngle > 0x800) {
                Shorty_DropAngle = 0x800;
                Shorty_DropPhase++;
            }
            a = Shorty_DropAngle;
            for (i = 0; i < 8; i++) {
                d = &Shorty_Drops[i];
                d->x = (u16)at->t[0] + d->ox;
                d->z = (u16)at->t[2] + d->oz;
                d->y = (u16)at->t[1] + Shorty_DropY + ((SIN(a) * d->bob) >> 12);
                angle = d->down ? 0x1000 - a * 2 : a * 2;
                d->hC = (SIN(angle) * d->hE) >> 12;
            }
            break;
        case 3:
            FOLLOW()
            break;
        }
    }
    if (Shorty_Ovl53BC[0x4B] != 10)
        CompMatrix(&g_CameraMatrix, &Shorty_Dancer[2]->matrix, &m);
    else
        CompMatrix(&g_CameraMatrix, &Shorty_Dancer[0]->matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 8; i++) {
        d = &Shorty_Drops[i];
        if (i & 1)
            Shorty_Ovl1DC8(g_StageObject[0x9C], g_StageObject[0x9D], g_StageObject[0x9E], d,
                           (u8)(tex[1].u + 0xB4), (u8)(tex[1].v + 0x70), (u16)(tex[1].clut + 0xC0), 0x30, 0x40,
                           tex[1].tpage, Shorty_Ovl554A, (u16)d->hC, 0, g_OrderingTable - 0xF0);
        else                                     /* QUIRK: tex[i] reads past the slot's three records from i = 4 */
            Shorty_Ovl1DC8(g_StageObject[0x9C], g_StageObject[0x9D], g_StageObject[0x9E], d,
                           (u8)(tex[i].u + 0x80), (u8)(tex[1].v + 0x70), (u16)(tex[1].clut + 0x100), 0x34, 0x40,
                           tex[1].tpage, Shorty_Ovl554A, (u16)d->hC, 0, g_OrderingTable - 0x78);
    }
}
