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

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern u16 g_GameType;                            /* 8005E6A4 */

/* the P1 and P2 copies keep their state at different offsets */
extern u8 KittyN_IconA;                 /* ovl+0x6458 (P1 build) icon A frame shown (0xFF = none) */
extern u8 KittyN_IconB;                 /* ovl+0x6459 (P1 build) icon B */
extern u8 KittyN_IconC;                 /* ovl+0x645A (P1 build) icon C */
extern u8 KittyN_Flag12D;               /* ovl+0x645F (P1 build) set by events 0x12D / 0x12E */
extern u8 KittyN_HandNodeA;             /* ovl+0x6460 (P1 build) copy of actor +0x7F8 */
extern u8 KittyN_HandNodeB;             /* ovl+0x6461 (P1 build) copy of actor +0x7FA */
extern u8 KittyN_P2_IconA;              /* ovl+0x4058 (P2 build) */
extern u8 KittyN_P2_IconB;              /* ovl+0x4059 (P2 build) */
extern u8 KittyN_P2_IconC;              /* ovl+0x405A (P2 build) */
extern u8 KittyN_P2_Flag12D;            /* ovl+0x405F (P2 build) */
extern u8 KittyN_P2_HandNodeA;          /* ovl+0x4060 (P2 build) */
extern u8 KittyN_P2_HandNodeB;          /* ovl+0x4061 (P2 build) */
void KittyN_InitProps(void *actor, int which);    /* ovl+0x3608 (P1 build) */
void KittyN_P2_InitProps(void *actor, int which); /* ovl+0x2DD0 (P2 build) */
#if defined(OVL_BASE) && OVL_BASE == 0x801D3B64u
#define KittyN_IconA KittyN_P2_IconA
#define KittyN_IconB KittyN_P2_IconB
#define KittyN_IconC KittyN_P2_IconC
#define KittyN_Flag12D KittyN_P2_Flag12D
#define KittyN_HandNodeA KittyN_P2_HandNodeA
#define KittyN_HandNodeB KittyN_P2_HandNodeB
#define KittyN_InitProps KittyN_P2_InitProps
#endif

void Dancer_StartVibration(Actor *actor);         /* 800976AC Game Flow */
void GameFlow_76D4(Actor *actor);                 /* 800976D4 Game Flow (empty in retail) */
void GameFlow_76DC(Actor *actor);                 /* 800976DC Game Flow (empty in retail) */
int MoveImage(RECT *rect, int x, int y);          /* 800482F4 PsyQ libgpu */

#define KITTY_N 7

/* icon A: copy cell n of the texture slot onto the displayed one, unless it is there already */
#define ICON_A(n) \
    if (KittyN_IconA != (n)) { \
        t = CharTexSlots[actor->side][KITTY_N]; \
        r.x = t->src58_x; \
        r.y = t->src58_y + (n) * 0x40; \
        r.w = 0x10; \
        r.h = 0x40; \
        MoveImage(&r, t->dst28_x, t->dst28_y); \
        KittyN_IconA = (n); \
    }

/* icon B: copy cell n of the texture slot onto the displayed one, unless it is there already */
#define ICON_B(n) \
    if (KittyN_IconB != (n)) { \
        t = CharTexSlots[actor->side][KITTY_N]; \
        r.x = t->src58_x; \
        r.y = t->src58_y + (n) * 0x40; \
        r.w = 0x10; \
        r.h = 0x40; \
        MoveImage(&r, t->dst28_x, t->dst28_y + 0x40); \
        KittyN_IconB = (n); \
    }

/* icon C: the source depends on the costume */
#define ICON_C(n) \
    if (KittyN_IconC != (n)) { \
        t = CharTexSlots[actor->side][KITTY_N]; \
        if (actor->costume == 0) { \
            r.x = t->dst28_x + 0x30; \
            r.y = t->dst28_y + 0x40 + (n) * 0x28; \
        } else { \
            r.x = t->src58_x + 0x10; \
            r.y = t->src58_y + (n) * 0x28; \
        } \
        r.w = 0x10; \
        r.h = 0x28; \
        MoveImage(&r, t->dst28_x, t->src58_y + 0x80); \
        KittyN_IconC = (n); \
    }

void KittyN_Event(Actor *actor, u32 event)
{
    ModelNode *n = actor->nodes;

    CharTexSlot *t;
    RECT r;

    switch (event) {
    case 1:
        n[21].sibling = &n[22];
        KittyN_HandNodeA = actor->hand_node_a = 22;
        break;
    case 2:
        n[21].sibling = &n[26];
        KittyN_HandNodeA = actor->hand_node_a = 26;
        break;
    case 3:
        n[21].sibling = &n[28];
        KittyN_HandNodeA = actor->hand_node_a = 28;
        break;
    case 4:
        n[24].sibling = &n[25];
        KittyN_HandNodeB = actor->hand_node_b = 25;
        break;
    case 5:
        n[24].sibling = &n[27];
        KittyN_HandNodeB = actor->hand_node_b = 27;
        break;
    case 6:
        n[24].sibling = &n[29];
        KittyN_HandNodeB = actor->hand_node_b = 29;
        break;
    case 0x65:
        ICON_A(0)
        break;
    case 0x66:
        ICON_A(1)
        break;
    case 0x67:
        ICON_A(2)
        break;
    case 0x68:
        ICON_B(0)
        break;
    case 0x69:
        ICON_B(1)
        break;
    case 0x6A:
        ICON_B(2)
        break;
    case 0xC9:
        ICON_C(0)
        break;
    case 0xCA:
        ICON_C(1)
        break;
    case 0x12D:
        KittyN_Flag12D = 0;
        break;
    case 0x12E:
        KittyN_Flag12D = 1;
        break;
    case 0x12F:
        KittyN_InitProps(actor, 2);
        break;
    case 0x130:
        KittyN_InitProps(actor, 3);
        break;
    case 0x385:
        if (actor->b7 == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(actor);
        break;
    case 0x386:
        if (actor->b7 == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_76D4(actor);
        break;
    case 0x387:
        if (actor->b7 == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_76DC(actor);
        break;
    case 0:
        KittyN_IconA = 0xFF;
        KittyN_IconB = 0xFF;
        KittyN_IconC = 0xFF;
        KittyN_Event(actor, 1);
        KittyN_Event(actor, 4);
        KittyN_Event(actor, 0x65);
        KittyN_Event(actor, 0x68);
        KittyN_Event(actor, 0xC9);
        KittyN_Event(actor, 0x12D);
        break;
    }
}
