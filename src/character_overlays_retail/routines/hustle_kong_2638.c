/* Hustle Kong's overlay ovl+0x2638 (P1 801CEB48, P2 801D619C; costume 1 and 2 copies alike), USA BAG2:
 * HustleKong_Event. DECOMPILED 2026-11-27 from the retail bytes, every instruction (212 words; the P2 copy is the
 * same code relocated). The overlay's event handler. Events: 0 reset: the face-cell state ovl+0x39EC to 0xFF, then
 * event 0x65; 1..3 node 14 links to node 15, 19 or 21; the part byte actor +0x7F7 and ovl+0x39F0 = 0xF, 0x13 or
 * 0x15; 4..6 node 17 links to node 18, 20 or 22; the part byte actor +0x7F5 and ovl+0x39F1 = 0x12, 0x14 or 0x16;
 * 0x65..0x67 face cell: when the state changes, MoveImage copies the chosen 8x51 cell of the side's texture slot
 * (CharTexSlots[side][Hustle Kong], VRAM position +0x28/+0x2A) onto the displayed cell; 0x385..0x387 Game Flow
 * 800976AC (Dancer_StartVibration) / 800976D4 / 800976DC for a human dancer (actor +7 == 0) in game types 1 and 2.
 * Names: Speculative (from this code only), except the Game Flow / executable names (annotations.json). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_HUSTLE_KONG 17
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
    u8 opaque0[0x28];
    s16 x, y;                                    /* +0x28 VRAM position of the face cells */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u16 g_GameType;                           /* 8005E6A4 */
extern u8 HustleKong_CellState;                  /* ovl+0x39EC */
extern u8 HustleKong_ShownA;                     /* ovl+0x39F0 */
extern u8 HustleKong_ShownB;                     /* ovl+0x39F1 */

void MoveImage(RECT *r, int x, int y);           /* 800482F4 */
void Dancer_StartVibration(Actor *actor);        /* 800976AC (Game Flow) */
void GameFlow_Event386(Actor *actor);            /* 800976D4 (Game Flow, empty in retail) */
void GameFlow_Event387(Actor *actor);            /* 800976DC (Game Flow, empty in retail) */

/* the face: copy the cell at cx of the texture slot onto the displayed one, unless it is there already */
#define FACE_CELL(n, cx) \
    if (HustleKong_CellState != (n)) { \
        t = CharTexSlots[actor->side][CHAR_HUSTLE_KONG]; \
        r.x = t->x + (cx); \
        r.y = t->y; \
        r.w = 8; \
        r.h = 0x33; \
        MoveImage(&r, t->x + 4, t->y + 0x10); \
        HustleKong_CellState = (n); \
    }

void HustleKong_Event(Actor *actor, u32 event)
{
    ModelNode *n = actor->nodes;
    TexSlot *t;
    RECT r;

    switch (event) {
    case 1:
        n[14].link = &n[15];
        HustleKong_ShownA = ACTOR_PART(actor)[13] = 15;
        break;
    case 2:
        n[14].link = &n[19];
        HustleKong_ShownA = ACTOR_PART(actor)[13] = 19;
        break;
    case 3:
        n[14].link = &n[21];
        HustleKong_ShownA = ACTOR_PART(actor)[13] = 21;
        break;
    case 4:
        n[17].link = &n[18];
        HustleKong_ShownB = ACTOR_PART(actor)[11] = 18;
        break;
    case 5:
        n[17].link = &n[20];
        HustleKong_ShownB = ACTOR_PART(actor)[11] = 20;
        break;
    case 6:
        n[17].link = &n[22];
        HustleKong_ShownB = ACTOR_PART(actor)[11] = 22;
        break;
    case 0x65:
        FACE_CELL(0, 0x1E)
        break;
    case 0x66:
        FACE_CELL(1, 0x0E)
        break;
    case 0x67:
        FACE_CELL(2, 0x16)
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
    case 0:
        HustleKong_CellState = 0xFF;
        HustleKong_Event(actor, 0x65);
        break;
    }
}
