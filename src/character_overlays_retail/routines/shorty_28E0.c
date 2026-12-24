/* Shorty's overlay ovl+0x28E0 (P1 801CEDF0, P2 801D6444; costume 1 and 2 copies alike), USA BAG2: Shorty_Event.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (558 words; the P2 copy is the same code
 * relocated). The overlay's event handler (Setup calls it with 0; shorty_setup.c Shorty_Ovl28E0). Events: 0 reset:
 * the four face-cell states (ovl+0x52E0..0x52E3) to 0xFF, then 0x65, 0x68, 0x6B, 0xC9, 0x12D, 0x5DD; 0x65..0x67,
 * 0x68..0x6A, 0x6B..0x6D, 0xC9..0xCA face cells: when a cell's state changes, MoveImage copies the chosen cell from
 * the side's texture slot (CharTexSlots[side][Shorty], source area +0x58/+0x5A) to the displayed cell (area
 * +0x28/+0x2A); the third cell's target depends on the costume (actor +6); 0x12D/0x12E ovl+0x5390 = 0 / 1;
 * 0x12F/0x130 ovl+0x31C0(actor, 2 / 3); 0x385..0x387 Game Flow 800976AC (Dancer_StartVibration) / 800976D4 /
 * 800976DC for a human dancer (actor +7 == 0) in game types 1 and 2; 0x5DC ovl+0x23C4(actor); 0x5DD/0x5DE costume
 * 1: node words +0xA34 / +0x18B0, costume 2: +0x8D8 / +0x1800 of the node list = (the node after) / 4, or both 0.
 * Names: Speculative (from this code only), except the Game Flow / executable names (annotations.json). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_SHORTY 5
#define CHAR_ROWS 19

typedef struct { s16 x, y, w, h; } RECT;          /* PsyQ */
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x05 */
    u8 costume;                                  /* +0x06 */
    u8 cpu;                                      /* +0x07 nonzero: no vibration */
    u8 opaque8[0x20];
    u8 *nodes;                                   /* +0x28 node list (0xB0 per node) */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x28];
    s16 dx, dy;                                  /* +0x28 VRAM position of the displayed cells */
    u8 opaque2C[0x2C];
    s16 sx, sy;                                  /* +0x58 VRAM position of the cell sheet */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u16 g_GameType;                           /* 8005E6A4 */
extern u8 Shorty_CellState[4];                   /* ovl+0x52E0 */
extern u8 Shorty_Ovl5390;                        /* ovl+0x5390 */

void MoveImage(RECT *r, int x, int y);           /* 800482F4 */
void Dancer_StartVibration(Actor *actor);        /* 800976AC (Game Flow) */
void GameFlow_Event386(Actor *actor);            /* 800976D4 (Game Flow, empty in retail) */
void GameFlow_Event387(Actor *actor);            /* 800976DC (Game Flow, empty in retail) */
void Shorty_Ovl31C0(Actor *actor, int arg);      /* ovl+0x31C0 */
void Shorty_Ovl23C4(Actor *actor);               /* ovl+0x23C4 */

#define NODE_WORD(n, off) (*(u32 *)((n) + (off)))

/* MoveImage of the w x h sheet cell at (+cx, +cy) to the displayed position (+tx, +ty) */
static void copy_cell(TexSlot *t, int cx, int cy, int w, int h, int tx, int ty)
{
    RECT r;
    r.x = t->sx + cx;
    r.y = t->sy + cy;
    r.w = w;
    r.h = h;
    MoveImage(&r, t->dx + tx, t->dy + ty);
}

/* the third cell: its target depends on the costume */
static void copy_cell3(Actor *actor, TexSlot *t, int cx)
{
    RECT r;
    r.x = t->sx + cx;
    r.y = t->sy + 0x58;
    r.w = 4;
    r.h = 0x1C;
    if (actor->costume == 0)
        MoveImage(&r, t->dx + 0x24, t->dy + 0x68);
    else
        MoveImage(&r, t->dx + 2, t->dy + 0xC0);
}

#define TEX(a) CharTexSlots[(a)->side][CHAR_SHORTY]

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 558 words, 1096 bytes shorter. */
void Shorty_Event(Actor *actor, u32 event)
{
    u8 *n = actor->nodes;

    switch (event) {
    case 0:
        Shorty_CellState[0] = 0xFF;
        Shorty_CellState[1] = 0xFF;
        Shorty_CellState[2] = 0xFF;
        Shorty_CellState[3] = 0xFF;
        Shorty_Event(actor, 0x65);
        Shorty_Event(actor, 0x68);
        Shorty_Event(actor, 0x6B);
        Shorty_Event(actor, 0xC9);
        Shorty_Event(actor, 0x12D);
        Shorty_Event(actor, 0x5DD);
        break;
    case 0x65: case 0x66: case 0x67:
        if (Shorty_CellState[0] != event - 0x65) {
            copy_cell(TEX(actor), (event - 0x65) * 0x0A, 0, 10, 0x38, 2, 0x10);
            Shorty_CellState[0] = event - 0x65;
        }
        break;
    case 0x68: case 0x69: case 0x6A:
        if (Shorty_CellState[1] != event - 0x68) {
            copy_cell(TEX(actor), (event - 0x68) * 0x0A, 0, 10, 0x38, 2, 0x58);
            Shorty_CellState[1] = event - 0x68;
        }
        break;
    case 0x6B: case 0x6C: case 0x6D:
        if (Shorty_CellState[2] != event - 0x6B) {
            copy_cell3(actor, TEX(actor), (event - 0x6B) * 4);
            Shorty_CellState[2] = event - 0x6B;
        }
        break;
    case 0xC9: case 0xCA:
        if (Shorty_CellState[3] != event - 0xC9) {
            copy_cell(TEX(actor), (event - 0xC9) * 0x0C, 0x38, 12, 0x20, 2, 0x98);
            Shorty_CellState[3] = event - 0xC9;
        }
        break;
    case 0x12D:
        Shorty_Ovl5390 = 0;
        break;
    case 0x12E:
        Shorty_Ovl5390 = 1;
        break;
    case 0x12F:
        Shorty_Ovl31C0(actor, 2);
        break;
    case 0x130:
        Shorty_Ovl31C0(actor, 3);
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
    case 0x5DC:
        Shorty_Ovl23C4(actor);
        break;
    case 0x5DD:     /* +0xA34 = node 14 +0x94 -> node 15, +0x8D8 = node 12 +0x98 -> node 13; node 35 / 34 +0xA0 = 4 */
        if (actor->costume == 0) {
            NODE_WORD(n, 0xA34) = (u32)(n + 0xA50);
            NODE_WORD(n, 0x18B0) = 4;
        } else {
            NODE_WORD(n, 0x8D8) = (u32)(n + 0x8F0);
            NODE_WORD(n, 0x1800) = 4;
        }
        break;
    case 0x5DE:
        if (actor->costume == 0) {
            NODE_WORD(n, 0xA34) = 0;
            NODE_WORD(n, 0x18B0) = 0;
        } else {
            NODE_WORD(n, 0x8D8) = 0;
            NODE_WORD(n, 0x1800) = 0;
        }
        break;
    }
}
