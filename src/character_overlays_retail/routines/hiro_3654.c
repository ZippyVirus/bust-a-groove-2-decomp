/* Hiro_Event: Hiro's overlay, ovl+0x3654 (P1 801CFB64, P2 801D71B8; costumes 1 and 2 alike), 1748 bytes, USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes (capstone listing of all four copies; P1 and P2 are the same code
 * relocated). CharOverlay_Event[side][8] (800565DC holds 801CFB64 / 801D71B8): the character's clip events. Events
 * (Confirmed from the bytes; meanings Likely): 0 reset: both icon states 0xFF, then events 1, 4, 0x65, 0x68, 0x12D,
 * 0x70A 1, 2, 3 node 14's sibling = node 15 / 19 / 21; hand node A (actor +0x7F5, ovl copy) = 15 / 19 / 21 4, 5, 6
 * node 17's sibling = node 18 / 20 / 22; hand node B (actor +0x7F7, ovl copy) = 18 / 20 / 22 0x708 node 14's
 * sibling = node 23, hand node A = 23, then Hiro_PropEvent(0x726) 0x709 node 17's sibling = node 24, hand node B =
 * 24 0x70A node 11's sibling = node 12, actor +0x80A = 12; 0x70B (costume 2): node 25, 25 0x65..0x67 costume 1:
 * copy icon frame 0 / 1 / 2 (VRAM 0x12 x 0x20 from the slot's +0x88 spot) unless shown 0x68..0x6A costume 1: the
 * same for the second icon (to the slot's +0x28 spot + (2, 0x38)) 0x12D / 0x12E ovl flag +0x50BD = 0 / 1; 0x12F /
 * 0x130 Hiro_InitProps(actor, 2 / 3) 0x385..0x387 when the actor's +7 byte is 0 and g_GameType is 1 or 2: */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct { s16 x, y, w, h; } RECT;

typedef struct ModelNode {
    u8 opaque00[0x98];
    struct ModelNode *sibling;      /* +0x98 the node drawn next (the hand variants are switched through it) */
    u8 opaque9C[0x14];
} ModelNode;

typedef struct Actor {
    u8 opaque000[5];
    u8 side;                        /* +0x005 0 = P1, 1 = P2 */
    u8 costume;                     /* +0x006 nonzero for costume 2 */
    u8 b7;                          /* +0x007 nonzero: no vibration events (Unknown) */
    u8 opaque008[0x20];
    ModelNode *nodes;               /* +0x028 node list */
    u8 opaque02C[0x7C9];
    u8 hand_node_a;                 /* +0x7F5 node linked under node 14 */
    u8 opaque7F6;
    u8 hand_node_b;                 /* +0x7F7 node linked under node 17 */
    u8 opaque7F8[0x12];
    u8 node_80A;                    /* +0x80A node linked under node 11 (12 / 25) */
} Actor;

typedef struct CharTexSlot {        /* 0x90-byte records the CharTexSlots table points at (executable data) */
    u8 opaque00[0x28];
    s16 dst28_x, dst28_y;           /* +0x28 */
    u8 opaque2C[0x5C];
    s16 src88_x, src88_y;           /* +0x88 */
} CharTexSlot;

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern u16 g_GameType;                            /* 8005E6A4 */

extern u8 Hiro_IconA;                             /* ovl+0x50B8 icon frame shown (0xFF = none) */
extern u8 Hiro_IconB;                             /* ovl+0x50B9 */
extern u8 Hiro_Flag12D;                           /* ovl+0x50BD */
extern u8 Hiro_HandNodeA;                         /* ovl+0x50BE copy of actor +0x7F5 */
extern u8 Hiro_HandNodeB;                         /* ovl+0x50BF copy of actor +0x7F7 */

void Hiro_PropEvent(Actor *actor, s16 event);     /* ovl+0x124 (hiro_0124.c) */
void Hiro_InitProps(Actor *actor, int which);     /* ovl+0x3D50 */
void Dancer_StartVibration(Actor *actor);         /* 800976AC Game Flow */
void GameFlow_76D4(Actor *actor);                 /* 800976D4 Game Flow (empty in retail) */
void GameFlow_76DC(Actor *actor);                 /* 800976DC Game Flow (empty in retail) */
int MoveImage(RECT *rect, int x, int y);          /* 800482F4 PsyQ libgpu */

#define HIRO 8

static void hand_a(Actor *actor, ModelNode *n, int node)
{
    n[14].sibling = &n[node];
    actor->hand_node_a = node;
    Hiro_HandNodeA = node;
}

static void hand_b(Actor *actor, ModelNode *n, int node)
{
    n[17].sibling = &n[node];
    actor->hand_node_b = node;
    Hiro_HandNodeB = node;
}

/* icon A: frame `frame` (0x20 rows each) of the slot's +0x88 spot to its +0x28 spot + (0x18, 0xD8) */
static void icon_a(Actor *actor, int frame)
{
    CharTexSlot *tex = CharTexSlots[actor->side][HIRO];
    RECT r;
    r.x = tex->src88_x;
    r.y = tex->src88_y + 0x20 * frame;
    r.w = 0x12;
    r.h = 0x20;
    MoveImage(&r, tex->dst28_x + 0x18, tex->dst28_y + 0xD8);
}

static void icon_b(Actor *actor, int frame)
{
    CharTexSlot *tex = CharTexSlots[actor->side][HIRO];
    RECT r;
    r.x = tex->src88_x;
    r.y = tex->src88_y + 0x20 * frame;
    r.w = 0x12;
    r.h = 0x20;
    MoveImage(&r, tex->dst28_x + 2, tex->dst28_y + 0x38);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 9 of 437 words, 684 bytes shorter. */
void Hiro_Event(Actor *actor, u32 event)
{
    ModelNode *n = actor->nodes;

    switch (event) {
    case 0:
        Hiro_IconA = 0xFF;
        Hiro_IconB = 0xFF;
        Hiro_Event(actor, 1);
        Hiro_Event(actor, 4);
        Hiro_Event(actor, 0x65);
        Hiro_Event(actor, 0x68);
        Hiro_Event(actor, 0x12D);
        Hiro_Event(actor, 0x70A);
        return;
    case 1: hand_a(actor, n, 15); return;
    case 2: hand_a(actor, n, 19); return;
    case 3: hand_a(actor, n, 21); return;
    case 4: hand_b(actor, n, 18); return;
    case 5: hand_b(actor, n, 20); return;
    case 6: hand_b(actor, n, 22); return;
    case 0x65: case 0x66: case 0x67:
        if (actor->costume != 0 || Hiro_IconA == event - 0x65)
            return;
        icon_a(actor, event - 0x65);
        Hiro_IconA = event - 0x65;
        return;
    case 0x68: case 0x69: case 0x6A:
        if (actor->costume != 0 || Hiro_IconB == event - 0x68)
            return;
        icon_b(actor, event - 0x68);
        Hiro_IconB = event - 0x68;
        return;
    case 0x12D: Hiro_Flag12D = 0; return;
    case 0x12E: Hiro_Flag12D = 1; return;
    case 0x12F: Hiro_InitProps(actor, 2); return;
    case 0x130: Hiro_InitProps(actor, 3); return;
    case 0x385:
        if (actor->b7 == 0 && (u16)(g_GameType - 1) < 2)
            Dancer_StartVibration(actor);
        return;
    case 0x386:
        if (actor->b7 == 0 && (u16)(g_GameType - 1) < 2)
            GameFlow_76D4(actor);
        return;
    case 0x387:
        if (actor->b7 == 0 && (u16)(g_GameType - 1) < 2)
            GameFlow_76DC(actor);
        return;
    case 0x708:
        hand_a(actor, n, 23);
        Hiro_PropEvent(actor, 0x726);
        return;
    case 0x709: hand_b(actor, n, 24); return;
    case 0x70A:
        n[11].sibling = &n[12];
        actor->node_80A = 12;
        return;
    case 0x70B:
        if (actor->costume == 0)
            return;
        n[11].sibling = &n[25];
        actor->node_80A = 25;
        return;
    case 0x712: case 0x713: case 0x71C: case 0x71D:
        Hiro_PropEvent(actor, (s16)event);
        return;
    }
}
