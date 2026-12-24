/* KittyN_Event: Kitty-N's overlay, P1 ovl+0x2ED4 (801CF3E4), P2 ovl+0x269C (801D6200); costumes 1 and 2 alike; 1804
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes (capstone listing of all four copies). InitProps P1
 * ovl+0x3608, P2 ovl+0x2DD0); OVL_BASE selects them below. CharOverlay_Event[side][7] (800565DC holds 801CF3E4 /
 * 801D6200); Kitty-N's Setup calls it with event 0 (the setup file names this entry KittyN_InitPose: it is the
 * event handler, and event 0 is its reset). Events (Confirmed from the bytes; meanings Likely): 0 reset: the three
 * icon states 0xFF, then events 1, 4, 0x65, 0x68, 0xC9, 0x12D 1, 2, 3 node 21's sibling = node 22 / 26 / 28; actor
 * +0x7F8 and an ovl copy = that node 4, 5, 6 node 24's sibling = node 25 / 27 / 29; actor +0x7FA and an ovl copy =
 * that node 0x65..0x67 icon A frame 0 / 1 / 2 (VRAM 0x10 x 0x40 from the slot's +0x58 spot) to its +0x28 spot,
 * unless shown 0x68..0x6A icon B: the same to the +0x28 spot + (0, 0x40) 0xC9 / 0xCA icon C frame 0 / 1 (0x10 x
 * 0x28; source by costume) to the (+0x28 x, +0x58 y + 0x80) spot 0x12D / 0x12E ovl flag = 0 / 1; 0x12F / 0x130
 * KittyN_InitProps(actor, 2 / 3) 0x385..0x387 when the actor's +7 byte is 0 and g_GameType is 1 or 2: */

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
    u8 opaque02C[0x7CC];
    u8 hand_node_a;                 /* +0x7F8 node linked under node 21 */
    u8 opaque7F9;
    u8 hand_node_b;                 /* +0x7FA node linked under node 24 */
} Actor;

typedef struct CharTexSlot {        /* 0x90-byte records the CharTexSlots table points at (executable data) */
    u8 opaque00[0x28];
    s16 dst28_x, dst28_y;           /* +0x28 */
    u8 opaque2C[0x2C];
    s16 src58_x, src58_y;           /* +0x58 */
    u8 opaque5C[0x34];
} CharTexSlot;

typedef struct KittyState {         /* P1 ovl+0x6458, P2 ovl+0x4058 */
    u8 icon_a;                      /* +0 icon A frame shown (0xFF = none) */
    u8 icon_b;                      /* +1 */
    u8 icon_c;                      /* +2 */
    u8 pad3[4];
    u8 flag12D;                     /* +7 */
    u8 hand_node_a;                 /* +8 copy of actor +0x7F8 */
    u8 hand_node_b;                 /* +9 copy of actor +0x7FA */
} KittyState;

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern u16 g_GameType;                            /* 8005E6A4 */

extern KittyState KittyN_State;                   /* ovl+0x6458 (P1 build) */
extern KittyState KittyN_P2_State;                /* ovl+0x4058 (P2 build) */
void KittyN_InitProps(void *actor, int which);    /* ovl+0x3608 (P1 build) */
void KittyN_P2_InitProps(void *actor, int which); /* ovl+0x2DD0 (P2 build) */
#if defined(OVL_BASE) && OVL_BASE == 0x801D3B64u
#define KittyN_State KittyN_P2_State
#define KittyN_InitProps KittyN_P2_InitProps
#endif

void Dancer_StartVibration(Actor *actor);         /* 800976AC Game Flow */
void GameFlow_76D4(Actor *actor);                 /* 800976D4 Game Flow (empty in retail) */
void GameFlow_76DC(Actor *actor);                 /* 800976DC Game Flow (empty in retail) */
int MoveImage(RECT *rect, int x, int y);          /* 800482F4 PsyQ libgpu */

#define KITTY_N 7

static void hand_a(Actor *actor, ModelNode *n, int node)
{
    n[21].sibling = &n[node];
    actor->hand_node_a = node;
    KittyN_State.hand_node_a = node;
}

static void hand_b(Actor *actor, ModelNode *n, int node)
{
    n[24].sibling = &n[node];
    actor->hand_node_b = node;
    KittyN_State.hand_node_b = node;
}

/* icons A / B: frame `frame` (0x40 rows each) of the slot's +0x58 spot to its +0x28 spot (+ dy) */
static void icon_ab(Actor *actor, int frame, int dy)
{
    CharTexSlot *tex = CharTexSlots[actor->side][KITTY_N];
    RECT r;
    r.x = tex->src58_x;
    r.y = tex->src58_y + 0x40 * frame;
    r.w = 0x10;
    r.h = 0x40;
    MoveImage(&r, tex->dst28_x, tex->dst28_y + dy);
}

/* icon C: frame 0 / 1 (0x28 rows apart) from the +0x28 spot + (0x30, 0x40) (costume 1) or the +0x58 spot + 0x10
 * (costume 2), to (+0x28 x, +0x58 y + 0x80) */
static void icon_c(Actor *actor, int frame)
{
    CharTexSlot *tex = CharTexSlots[actor->side][KITTY_N];
    RECT r;
    if (actor->costume == 0) {
        r.x = tex->dst28_x + 0x30;
        r.y = tex->dst28_y + 0x40 + 0x28 * frame;
    } else {
        r.x = tex->src58_x + 0x10;
        r.y = tex->src58_y + 0x28 * frame;
    }
    r.w = 0x10;
    r.h = 0x28;
    MoveImage(&r, tex->dst28_x, tex->src58_y + 0x80);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 451 words, 952 bytes shorter. */
void KittyN_Event(Actor *actor, u32 event)
{
    ModelNode *n = actor->nodes;

    switch (event) {
    case 0:
        KittyN_State.icon_a = 0xFF;
        KittyN_State.icon_b = 0xFF;
        KittyN_State.icon_c = 0xFF;
        KittyN_Event(actor, 1);
        KittyN_Event(actor, 4);
        KittyN_Event(actor, 0x65);
        KittyN_Event(actor, 0x68);
        KittyN_Event(actor, 0xC9);
        KittyN_Event(actor, 0x12D);
        return;
    case 1: hand_a(actor, n, 22); return;
    case 2: hand_a(actor, n, 26); return;
    case 3: hand_a(actor, n, 28); return;
    case 4: hand_b(actor, n, 25); return;
    case 5: hand_b(actor, n, 27); return;
    case 6: hand_b(actor, n, 29); return;
    case 0x65: case 0x66: case 0x67:
        if (KittyN_State.icon_a == event - 0x65)
            return;
        icon_ab(actor, event - 0x65, 0);
        KittyN_State.icon_a = event - 0x65;
        return;
    case 0x68: case 0x69: case 0x6A:
        if (KittyN_State.icon_b == event - 0x68)
            return;
        icon_ab(actor, event - 0x68, 0x40);
        KittyN_State.icon_b = event - 0x68;
        return;
    case 0xC9: case 0xCA:
        if (KittyN_State.icon_c == event - 0xC9)
            return;
        icon_c(actor, event - 0xC9);
        KittyN_State.icon_c = event - 0xC9;
        return;
    case 0x12D: KittyN_State.flag12D = 0; return;
    case 0x12E: KittyN_State.flag12D = 1; return;
    case 0x12F: KittyN_InitProps(actor, 2); return;
    case 0x130: KittyN_InitProps(actor, 3); return;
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
    }
}
