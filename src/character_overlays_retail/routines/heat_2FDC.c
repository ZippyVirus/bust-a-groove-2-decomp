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
} Actor;
#define ACTOR_PART(a) ((u8 *)(a) + 0x7EA)        /* per-part model selection bytes */
typedef struct TexSlot {
    u8 opaque0[0x58];
    s16 x, y;                                    /* +0x58 VRAM position of the face cells */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u16 g_GameType;                           /* 8005E6A4 */
extern u8 Heat_CellState[3];                     /* ovl+0x4E40 */
extern u8 Heat_Ovl4E46;                          /* ovl+0x4E46 */
extern u8 Heat_LeftShown;                        /* ovl+0x4E47 */
extern u8 Heat_RightShown;                       /* ovl+0x4E48 */
extern u8 Heat_HandNode[11];                     /* ovl+0x4E49 node numbers (heat_setup.c) */

void MoveImage(RECT *r, int x, int y);           /* 800482F4 */
void Dancer_StartVibration(Actor *actor);        /* 800976AC (Game Flow) */
void GameFlow_Event386(Actor *actor);            /* 800976D4 (Game Flow, empty in retail) */
void GameFlow_Event387(Actor *actor);            /* 800976DC (Game Flow, empty in retail) */
void Heat_Ovl38FC(Actor *actor, int arg);        /* ovl+0x38FC */
void Heat_Ovl2784(Actor *actor, int event);      /* ovl+0x2784 */

/* MoveImage of the w x h cell at (+sx, +sy) of the slot's area to (+dx, +dy) */
static void copy_cell(TexSlot *t, int sx, int sy, int w, int h, int dx, int dy)
{
    RECT r;
    r.x = t->x + sx;
    r.y = t->y + sy;
    r.w = w;
    r.h = h;
    MoveImage(&r, t->x + dx, t->y + dy);
}

/* hand `slot` shows node `alt`: link, part byte (selected by `sel` - [8]), returns the shown node number */
static u8 show_hand(Actor *actor, int slot, int alt, int sel)
{
    ModelNode *n = actor->nodes;
    n[Heat_HandNode[slot]].link = &n[Heat_HandNode[alt]];
    ACTOR_PART(actor)[Heat_HandNode[sel] - Heat_HandNode[8]] = Heat_HandNode[alt];
    return Heat_HandNode[alt];
}

#define TEX(a) CharTexSlots[(a)->side][CHAR_HEAT]

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 574 words, 896 bytes shorter. */
void Heat_Event(Actor *actor, u32 event)
{
    switch (event) {
    case 0:
        Heat_CellState[0] = 0xFF;
        Heat_CellState[1] = 0xFF;
        Heat_CellState[2] = 0xFF;
        Heat_Event(actor, 1);
        Heat_Event(actor, 4);
        Heat_Event(actor, 0x65);
        Heat_Event(actor, 0x68);
        Heat_Event(actor, 0xC9);
        Heat_Event(actor, 0x12D);
        break;
    case 1: case 2: case 3:
        Heat_LeftShown = show_hand(actor, 0, event, 9);
        break;
    case 4: case 5: case 6:
        Heat_RightShown = show_hand(actor, 4, event + 1, 10);
        break;
    case 0x65:
        if (Heat_CellState[0] != 0) {
            copy_cell(TEX(actor), 0x0C, 0, 12, 24, 0, 0x20);
            Heat_CellState[0] = 0;
        }
        break;
    case 0x66:
        if (Heat_CellState[0] != 1) {
            copy_cell(TEX(actor), 0x18, 0, 12, 24, 0, 0x20);
            Heat_CellState[0] = 1;
        }
        break;
    case 0x67:
        if (Heat_CellState[0] != 2) {
            copy_cell(TEX(actor), 0x24, 0, 12, 24, 0, 0x20);
            Heat_CellState[0] = 2;
        }
        break;
    case 0x68:
        if (Heat_CellState[1] != 0) {
            copy_cell(TEX(actor), 0x0C, 0x18, 12, 0x1C, 0, 0x5C);
            Heat_CellState[1] = 0;
        }
        break;
    case 0x69:
        if (Heat_CellState[1] != 1) {
            copy_cell(TEX(actor), 0x18, 0x18, 12, 0x1C, 0, 0x5C);
            Heat_CellState[1] = 1;
        }
        break;
    case 0x6A:
        if (Heat_CellState[1] != 2) {
            copy_cell(TEX(actor), 0x24, 0x18, 12, 0x1C, 0, 0x5C);
            Heat_CellState[1] = 2;
        }
        break;
    case 0xC9:
        if (Heat_CellState[2] != 0) {
            copy_cell(TEX(actor), 0x0C, 0x34, 10, 0x14, 2, 0x94);
            Heat_CellState[2] = 0;
        }
        break;
    case 0xCA:
        if (Heat_CellState[2] != 1) {
            copy_cell(TEX(actor), 0x16, 0x34, 10, 0x14, 2, 0x94);
            Heat_CellState[2] = 1;
        }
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
        if (actor->cpu == 0 && (u32)(g_GameType - 1) < 2)
            Dancer_StartVibration(actor);
        break;
    case 0x386:
        if (actor->cpu == 0 && (u32)(g_GameType - 1) < 2)
            GameFlow_Event386(actor);
        break;
    case 0x387:
        if (actor->cpu == 0 && (u32)(g_GameType - 1) < 2)
            GameFlow_Event387(actor);
        break;
    case 0x3E8: case 0x3E9:
        Heat_Ovl2784(actor, (s16)event);
        break;
    }
}
