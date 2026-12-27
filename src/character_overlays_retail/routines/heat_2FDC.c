/* Heat's overlay ovl+0x2FDC (P1 801CF4EC, P2 801D6B40; costume 1 and 2 copies alike), USA BAG2: Heat_Event.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (574 words; the P2 copy is the same code
 * relocated). The overlay's event handler (Setup calls it with 0; heat_setup.c Heat_Ovl2FDC). Events: 0 reset: the
 * three face-cell states to 0xFF, then events 1, 4, 0x65, 0x68, 0xC9, 0x12D; 1..3 left hand: node Heat_HandNode[0]
 * links to node [1], [2] or [3]; the part byte actor +0x7EA + (Heat_HandNode[9] - Heat_HandNode[8]) and ovl+0x4E47
 * take that node number; 4..6 right hand: node [4] links to node [5], [6] or [7]; part byte +(Heat_HandNode[10] -
 * [8]); ovl+0x4E48; 0x65..0x67, 0x68..0x6A, 0xC9..0xCA face cells: when the cell's state (ovl+0x4E40 / +0x4E41 /
 * +0x4E42) changes, MoveImage copies the chosen 12x24, 12x28 or 10x20 cell of the side's texture slot
 * (CharTexSlots[side][Heat], VRAM position +0x58/+0x5A) onto the displayed cell; 0x12D/0x12E ovl+0x4E46 = 0 / 1;
 * 0x12F/0x130 ovl+0x38FC(actor, 2 / 3); 0x385..0x387 Game Flow 800976AC (Dancer_StartVibration) / 800976D4 /
 * 800976DC for a human dancer (actor +7 == 0) in game types 1 and 2; 0x3E8/0x3E9 ovl+0x2784(actor, event). Names:
 * Speculative (from this code only), except the Game Flow / executable names (annotations.json). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_HEAT 0
#define CHAR_ROWS 19

typedef struct { s16 x, y, w, h; } RECT;          /* PsyQ */
typedef struct ModelNode {                       /* 0xB0 bytes */
    u8 opaque0[0x98];
    struct ModelNode *link;                      /* +0x98 the node drawn in this node's place */
    u8 opaque9C[0x14];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x05 */
    u8 opaque6;
    u8 cpu;                                      /* +0x07 nonzero: no vibration */
    u8 opaque8[0x20];
    ModelNode *nodes;                            /* +0x28 */
    u8 opaque2C[0x7BE];
    u8 part[0x20];                     /* +0x7EA node shown per part, indexed by node number - the first one; length Likely */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x58];
    s16 x, y;                                    /* +0x58 VRAM position of the face cells */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u16 g_GameType;                           /* 8005E6A4 */
extern u8 Heat_CellA;                            /* ovl+0x4E40 face cell shown, 0xFF = none */
extern u8 Heat_CellB;                            /* ovl+0x4E41 */
extern u8 Heat_CellC;                            /* ovl+0x4E42 */
extern u8 Heat_Ovl4E46;                          /* ovl+0x4E46 */
extern u8 Heat_LeftShown;                        /* ovl+0x4E47 */
extern u8 Heat_RightShown;                       /* ovl+0x4E48 */
extern u8 Heat_HandNode0;          /* ovl+0x4E49 */
extern u8 Heat_HandNode1;          /* ovl+0x4E4A */
extern u8 Heat_HandNode2;          /* ovl+0x4E4B */
extern u8 Heat_HandNode3;          /* ovl+0x4E4C */
extern u8 Heat_HandNode4;          /* ovl+0x4E4D */
extern u8 Heat_HandNode5;          /* ovl+0x4E4E */
extern u8 Heat_HandNode6;          /* ovl+0x4E4F */
extern u8 Heat_HandNode7;          /* ovl+0x4E50 */
extern u8 Heat_HandNode8;          /* ovl+0x4E51 */
extern u8 Heat_HandNode9;          /* ovl+0x4E52 */
extern u8 Heat_HandNode10;         /* ovl+0x4E53 */

void MoveImage(RECT *r, int x, int y);           /* 800482F4 */
void Dancer_StartVibration(Actor *actor);        /* 800976AC (Game Flow) */
void GameFlow_Event386(Actor *actor);            /* 800976D4 (Game Flow, empty in retail) */
void GameFlow_Event387(Actor *actor);            /* 800976DC (Game Flow, empty in retail) */
void Heat_Ovl38FC(Actor *actor, int arg);        /* ovl+0x38FC */
void Heat_Ovl2784(Actor *actor, int event);      /* ovl+0x2784 */

/* node s draws node d; the part byte of node r takes d (every byte is read again) */
#define SHOW(shown, s, d, r) \
    n[Heat_HandNode##s].link = &n[Heat_HandNode##d]; \
    actor->part[Heat_HandNode##r - Heat_HandNode8] = Heat_HandNode##d; \
    shown = Heat_HandNode##d;

/* face cell A: copy cell n onto the displayed one, unless it is there already */
#define CELL_A(n) \
    if (Heat_CellA != (n)) { \
        t = CharTexSlots[actor->side][CHAR_HEAT]; \
        r.x = t->x + 0x0C + (n) * 12; \
        r.y = t->y; \
        r.w = 12; \
        r.h = 24; \
        MoveImage(&r, t->x, t->y + 0x20); \
        Heat_CellA = (n); \
    }

/* face cell B: copy cell n onto the displayed one, unless it is there already */
#define CELL_B(n) \
    if (Heat_CellB != (n)) { \
        t = CharTexSlots[actor->side][CHAR_HEAT]; \
        r.x = t->x + 0x0C + (n) * 12; \
        r.y = t->y + 0x18; \
        r.w = 12; \
        r.h = 0x1C; \
        MoveImage(&r, t->x, t->y + 0x5C); \
        Heat_CellB = (n); \
    }

/* face cell C: copy cell n onto the displayed one, unless it is there already */
#define CELL_C(n) \
    if (Heat_CellC != (n)) { \
        t = CharTexSlots[actor->side][CHAR_HEAT]; \
        r.x = t->x + 0x0C + (n) * 10; \
        r.y = t->y + 0x34; \
        r.w = 10; \
        r.h = 0x14; \
        MoveImage(&r, t->x + 2, t->y + 0x94); \
        Heat_CellC = (n); \
    }

void Heat_Event(Actor *actor, u32 event)
{
    ModelNode *n = actor->nodes;
    TexSlot *t;
    RECT r;

    switch (event) {
    case 1:
        SHOW(Heat_LeftShown, 0, 1, 9)
        break;
    case 2:
        SHOW(Heat_LeftShown, 0, 2, 9)
        break;
    case 3:
        SHOW(Heat_LeftShown, 0, 3, 9)
        break;
    case 4:
        SHOW(Heat_RightShown, 4, 5, 10)
        break;
    case 5:
        SHOW(Heat_RightShown, 4, 6, 10)
        break;
    case 6:
        SHOW(Heat_RightShown, 4, 7, 10)
        break;
    case 0x65:
        CELL_A(0)
        break;
    case 0x66:
        CELL_A(1)
        break;
    case 0x67:
        CELL_A(2)
        break;
    case 0x68:
        CELL_B(0)
        break;
    case 0x69:
        CELL_B(1)
        break;
    case 0x6A:
        CELL_B(2)
        break;
    case 0xC9:
        CELL_C(0)
        break;
    case 0xCA:
        CELL_C(1)
        break;
    case 0x12D:
        Heat_Ovl4E46 = 0;
        break;
    case 0x12E:
        Heat_Ovl4E46 = 1;
        break;
    case 0x12F:
        Heat_Ovl38FC(actor, 2);
        break;
    case 0x130:
        Heat_Ovl38FC(actor, 3);
        break;
    case 0x385:
        if (actor->cpu == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(actor);
        break;
    case 0x386:
        if (actor->cpu == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Event386(actor);
        break;
    case 0x387:
        if (actor->cpu == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Event387(actor);
        break;
    case 0x3E8:
    case 0x3E9:
        Heat_Ovl2784(actor, (s16)event);
        break;
    case 0:
        Heat_CellA = 0xFF;
        Heat_CellB = 0xFF;
        Heat_CellC = 0xFF;
        Heat_Event(actor, 1);
        Heat_Event(actor, 4);
        Heat_Event(actor, 0x65);
        Heat_Event(actor, 0x68);
        Heat_Event(actor, 0xC9);
        Heat_Event(actor, 0x12D);
        break;
    }
}
