/* McLoad's overlay ovl+0x28FC (P1 801CEE0C, P2 801D6460; costume 1 and 2 copies alike), USA BAG2: McLoad_Event.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (174 words; the P2 copy is the same code
 * relocated). The overlay's event handler. Events: 0 reset: the face-cell state ovl+0x3BC6 to 0xFF, then event
 * 0x65; 0x65..0x67 face cell: when the state changes, MoveImage copies the chosen 12x84 cell of the side's texture
 * slot (CharTexSlots[side][McLoad], VRAM position +0x58/+0x5A) onto the displayed cell; 0x385..0x387 Game Flow
 * 800976AC (Dancer_StartVibration) / 800976D4 / 800976DC for a human dancer (actor +7 == 0) in game types 1 and 2;
 * 0xA28/0xA29 ovl+0x2664(actor, event). Names: Speculative (from this code only), except the Game Flow / executable
 * names (annotations.json). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_MCLOAD 16
#define CHAR_ROWS 19

typedef struct { s16 x, y, w, h; } RECT;          /* PsyQ */
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x05 */
    u8 opaque6;
    u8 cpu;                                      /* +0x07 nonzero: no vibration */
} Actor;
typedef struct TexSlot {
    u8 opaque0[0x58];
    s16 x, y;                                    /* +0x58 VRAM position of the face cells */
} TexSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u16 g_GameType;                           /* 8005E6A4 */
extern u8 McLoad_CellState;                      /* ovl+0x3BC6 */

void MoveImage(RECT *r, int x, int y);           /* 800482F4 */
void Dancer_StartVibration(Actor *actor);        /* 800976AC (Game Flow) */
void GameFlow_Event386(Actor *actor);            /* 800976D4 (Game Flow, empty in retail) */
void GameFlow_Event387(Actor *actor);            /* 800976DC (Game Flow, empty in retail) */
void McLoad_Ovl2664(Actor *actor, int event);    /* ovl+0x2664 */

/* the face cell: copy cell n of the texture slot onto the displayed one, unless it is there already */
#define FACE_CELL(n) \
    if (McLoad_CellState != (n)) { \
        t = CharTexSlots[actor->side][CHAR_MCLOAD]; \
        r.x = t->x + 0x12 + (n) * 0x10; \
        r.y = t->y + 4; \
        r.w = 12; \
        r.h = 0x54; \
        MoveImage(&r, t->x + 2, t->y + 4); \
        McLoad_CellState = (n); \
    }

void McLoad_Event(Actor *actor, u32 event)
{
    TexSlot *t;
    RECT r;

    switch (event) {
    case 0x65:
        FACE_CELL(0)
        break;
    case 0x66:
        FACE_CELL(1)
        break;
    case 0x67:
        FACE_CELL(2)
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
    case 0xA28:
    case 0xA29:
        McLoad_Ovl2664(actor, (s16)event);
        break;
    case 0:
        McLoad_CellState = 0xFF;
        McLoad_Event(actor, 0x65);
        break;
    }
}
