/* Comet_Event: Comet's overlay, ovl+0x3D50 (P1 801D0260, P2 801D78B4), USA BAG2. DECOMPILED 2026-11-27 from the
 * retail bytes, every instruction (669 words). P1, P2 and costume 1 / 2 copies are the same code relocated. Comet's
 * event handler (comet_setup.c names it Comet_InitPose; Setup calls it with code 0). Codes (Confirmed from the
 * bytes; meanings Likely; m = Comet_NodeMap, filled by Setup per costume): 0 reset: the three frame bytes = 0xFF,
 * then codes 1, 4, 0x65, 0x68, 0xC9, 0x12D 1..3, 0x4B0 node m[0] draws node m[1 / 2 / 3 / 8] (node +0x98), the
 * actor's node remap byte (+0x7EA + m[11] - m[10]) and Comet_Shown[0] take that node number 4..6, 0x4B1 node m[4]
 * draws m[5 / 6 / 7 / 9] (remap slot m[12]), Comet_Shown[1] 0x65..0x67 frame 0..2 of strip A: MoveImage of a 10 x
 * 49 VRAM rect from the texture slot's strip (+0x58 + 4 / 0x16 / 0x28, +0x5A + 0xCC) to the slot's page + (0x32,
 * 0x24), unless Comet_FrameA shows it already 0x68..0x6A the same for strip B, to page + (0x20, 0x24), Comet_FrameB
 * 0xC9 / 0xCA frame 0 / 1 of strip C: an 18 x 52 rect from the strip home + (0x19, 0x28 / 0x50) (costume 1) or +
 * (0x2E, ...) (costume 2, actor +6 != 0) to the strip home + (0x19 / 0x2E, 0), Comet_FrameC 0x12D / 0x12E
 * Comet_Flag = 0 / 1; 0x12F / 0x130: Comet_InitProps (ovl+0x47EC) with 2 / 3 0x385..0x387 outside Dance View (actor
 * +7 == 0) in game types 1/2: Game Flow 800976AC / 800976D4 / 800976DC The texture slot is CharTexSlots[side][2]
 * (800548CC, [2][19] pointers; Comet is id 2). Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A VRAM destination */
    u8 opaque2C[0x2C];
    s16 src_x, src_y;                  /* +0x58 / +0x5A VRAM home of the frame strips */
} TexSlot;
typedef struct Node {                  /* 0xB0 bytes (Actor +0x28 node list) */
    u8 opaque0[0x98];
    struct Node *shape;                /* +0x98 node whose shape this node draws (0 = its own); Likely */
    u8 opaque9C[0x14];
} Node;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x05 */
    u8 costume;                        /* +0x06 */
    u8 viewer;                         /* +0x07 nonzero in Dance View */
    u8 opaque8[0x20];
    Node *nodes;                       /* +0x28 */
    u8 opaque2C[0x7BE];
    u8 remap[0x20];                    /* +0x7EA node shown per part, indexed by node number - the first one; length Likely */
} Actor;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */
void Dancer_StartVibration(Actor *a);  /* 800976AC Game Flow */
void GameFlow_Empty76D4(Actor *a);     /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(Actor *a);     /* 800976DC Game Flow, empty (jr ra) */

void Comet_InitProps(Actor *a, int which);  /* ovl+0x47EC (comet_setup.c; not decompiled) */

extern u8 Comet_FrameA;                /* ovl+0x60B4 frame shown, 0xFF = none (BSS) */
extern u8 Comet_FrameB;                /* ovl+0x60B5 */
extern u8 Comet_FrameC;                /* ovl+0x60B6 */
extern u8 Comet_Flag;                  /* ovl+0x60BA */
extern u8 Comet_ShownA;                /* ovl+0x60BB node shown by each slot */
extern u8 Comet_ShownB;                /* ovl+0x60BC */
extern u8 comet_joint_zero;         /* ovl+0x60BD */
extern u8 comet_joint_one;          /* ovl+0x60BE */
extern u8 comet_joint_two;          /* ovl+0x60BF */
extern u8 comet_joint_three;        /* ovl+0x60C0 */
extern u8 comet_joint_four;         /* ovl+0x60C1 */
extern u8 comet_joint_five;         /* ovl+0x60C2 */
extern u8 comet_joint_six;          /* ovl+0x60C3 */
extern u8 comet_joint_seven;        /* ovl+0x60C4 */
extern u8 comet_joint_eight;        /* ovl+0x60C5 */
extern u8 comet_joint_nine;         /* ovl+0x60C6 */
extern u8 comet_joint_ten;          /* ovl+0x60C7 */
extern u8 comet_joint_eleven;       /* ovl+0x60C8 */
extern u8 comet_joint_twelve;       /* ovl+0x60C9 */

#define COMET 2

/* node s draws node d; the remap byte of node r takes d (every byte is read again) */
#define SHOW(shown, s, d, r) \
    nodes[comet_joint_##s].shape = &nodes[comet_joint_##d]; \
    a->remap[comet_joint_##r - comet_joint_ten] = comet_joint_##d; \
    shown = comet_joint_##d;

/* strip A: copy frame n onto the displayed place, unless it is there already */
#define STRIP_A(n) \
    if (Comet_FrameA != (n)) { \
        t = CharTexSlots[a->side][COMET]; \
        r.x = t->src_x + 4 + (n) * 0x12; \
        r.y = t->src_y + 0xCC; \
        r.w = 0xA; \
        r.h = 0x31; \
        MoveImage(&r, t->page_x + 0x32, t->page_y + 0x24); \
        Comet_FrameA = (n); \
    }

/* strip B: copy frame n onto the displayed place, unless it is there already */
#define STRIP_B(n) \
    if (Comet_FrameB != (n)) { \
        t = CharTexSlots[a->side][COMET]; \
        r.x = t->src_x + 4 + (n) * 0x12; \
        r.y = t->src_y + 0xCC; \
        r.w = 0xA; \
        r.h = 0x31; \
        MoveImage(&r, t->page_x + 0x20, t->page_y + 0x24); \
        Comet_FrameB = (n); \
    }

/* strip C: its place depends on the costume */
#define STRIP_C(n) \
    if (Comet_FrameC != (n)) { \
        t = CharTexSlots[a->side][COMET]; \
        if (a->costume == 0) { \
            r.x = t->src_x + 0x19; \
        } else { \
            r.x = t->src_x + 0x2E; \
        } \
        r.y = t->src_y + 0x28 + (n) * 0x28; \
        r.w = 0x12; \
        r.h = 0x34; \
        if (a->costume == 0) \
            MoveImage(&r, t->src_x + 0x19, t->src_y); \
        else \
            MoveImage(&r, t->src_x + 0x2E, t->src_y); \
        Comet_FrameC = (n); \
    }

void Comet_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;

    TexSlot *t;
    RECT r;

    switch (code) {
    case 1:
        SHOW(Comet_ShownA, zero, one, eleven)
        break;
    case 2:
        SHOW(Comet_ShownA, zero, two, eleven)
        break;
    case 3:
        SHOW(Comet_ShownA, zero, three, eleven)
        break;
    case 4:
        SHOW(Comet_ShownB, four, five, twelve)
        break;
    case 5:
        SHOW(Comet_ShownB, four, six, twelve)
        break;
    case 6:
        SHOW(Comet_ShownB, four, seven, twelve)
        break;
    case 0x4B0:
        SHOW(Comet_ShownA, zero, eight, eleven)
        break;
    case 0x4B1:
        SHOW(Comet_ShownB, four, nine, twelve)
        break;
    case 0x65:
        STRIP_A(0)
        break;
    case 0x66:
        STRIP_A(1)
        break;
    case 0x67:
        STRIP_A(2)
        break;
    case 0x68:
        STRIP_B(0)
        break;
    case 0x69:
        STRIP_B(1)
        break;
    case 0x6A:
        STRIP_B(2)
        break;
    case 0xC9:
        STRIP_C(0)
        break;
    case 0xCA:
        STRIP_C(1)
        break;
    case 0x12D:
        Comet_Flag = 0;
        break;
    case 0x12E:
        Comet_Flag = 1;
        break;
    case 0x12F:
        Comet_InitProps(a, 2);
        break;
    case 0x130:
        Comet_InitProps(a, 3);
        break;
    case 0x385:
        if (a->viewer == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(a);
        break;
    case 0x386:
        if (a->viewer == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76D4(a);
        break;
    case 0x387:
        if (a->viewer == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76DC(a);
        break;
    case 0:
        Comet_FrameA = 0xFF;
        Comet_FrameB = 0xFF;
        Comet_FrameC = 0xFF;
        Comet_Event(a, 1);
        Comet_Event(a, 4);
        Comet_Event(a, 0x65);
        Comet_Event(a, 0x68);
        Comet_Event(a, 0xC9);
        Comet_Event(a, 0x12D);
        break;
    }
}
