/* Kelly_Event: Kelly's overlay, ovl+0x3FE4 (P1 801D04F4, P2 801D7B48), USA BAG2. DECOMPILED 2026-11-27 from the
 * retail bytes, every instruction (675 words). P1, P2 and costume 1 / 2 copies are the same code relocated. Kelly's
 * event handler (kelly_setup.c names it Kelly_PoseEvent; Setup calls it with code 0). Codes (Confirmed from the
 * bytes; meanings Likely; m = Kelly_NodeMap, filled by Setup per costume): 0 reset: the three frame bytes = 0xFF,
 * then codes 1, 4, 0x65, 0x68, 0xC9, 0x12D 1..3, 0x578, 0x579 node m[0] draws node m[1 / 2 / 3 / 8 / 9] (node
 * +0x98), the actor's node remap byte (+0x7EA + m[18] - m[17]) and Kelly_Shown[0] take that node number 4..6 node
 * m[4] draws m[5 / 6 / 7] (remap slot m[19]), Kelly_Shown[1] 0x65..0x67 frame 0..2 of strip A: MoveImage of a 16 x
 * 64 VRAM rect from the texture slot's strip (+0x58, +0x5A + 0 / 0x40 / 0x80) to the slot's page (+0x28, +0x2A),
 * unless Kelly_FrameA shows it already 0x68..0x6A the same for strip B, to page + (0x24, 0xC0), Kelly_FrameB 0xC9 /
 * 0xCA frame 0 / 1 of strip C: a 16 x 40 rect from page + (0, 0x98 / 0xC0) (costume 1) or + (0x10, 0xA0 / 0xC8)
 * (costume 2, actor +6 != 0) to page + (0, 0x70), Kelly_FrameC 0x12D / 0x12E Kelly_Flag = 0 / 1; 0x12F / 0x130:
 * Kelly_PropState (ovl+0x4A98) with 2 / 3 0x582 / 0x583 ovl+0x2814 / Kelly_ResetFlag (ovl+0x27F8), the actor only
 * 0x385..0x387 outside Dance View (actor +7 == 0) in game types 1/2: Game Flow 800976AC / 800976D4 / 800976DC The
 * texture slot is CharTexSlots[side][4] (800548CC, [2][19] pointers; Kelly is id 4). Stated as CHAR_ROWS. */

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
} Actor;
#define NODE_REMAP(a) ((u8 *)(a) + 0x7EA)   /* actor bytes indexed by node number - m[17] */

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */
void Dancer_StartVibration(Actor *a);  /* 800976AC Game Flow */
void GameFlow_Empty76D4(Actor *a);     /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(Actor *a);     /* 800976DC Game Flow, empty (jr ra) */

void Kelly_ResetFlag(Actor *a);        /* ovl+0x27F8 (kelly_setup.c; not decompiled) */
void Kelly_Ovl2814(Actor *a);          /* ovl+0x2814 (not decompiled) */
void Kelly_PropState(Actor *a, int cmd);   /* ovl+0x4A98 (kelly_setup.c; not decompiled) */

extern u8 Kelly_FrameA;                /* ovl+0x626C frame shown, 0xFF = none (BSS) */
extern u8 Kelly_FrameB;                /* ovl+0x626D */
extern u8 Kelly_FrameC;                /* ovl+0x626E */
extern u8 Kelly_Flag;                  /* ovl+0x6273 */
extern u8 Kelly_Shown[2];              /* ovl+0x6274 node shown by each slot */
extern u8 Kelly_NodeMap[20];           /* ovl+0x6276 */

#define KELLY 4
#define M Kelly_NodeMap

/* node M[s] draws node M[d]; the remap byte of node M[r] takes M[d] (retail re-reads every byte) */
#define SHOW(s, d, r) \
    (nodes[M[s]].shape = &nodes[M[d]], NODE_REMAP(a)[M[r] - M[17]] = M[d])

static void strip(Actor *a, int y, int dx, int dy)
{
    TexSlot *t = CharTexSlots[a->side][KELLY];
    RECT r;

    r.x = t->src_x;
    r.y = t->src_y + y;
    r.w = 0x10;
    r.h = 0x40;
    MoveImage(&r, t->page_x + dx, t->page_y + dy);
}

static void strip_c(Actor *a, int y0, int y1)
{
    TexSlot *t = CharTexSlots[a->side][KELLY];
    RECT r;

    if (a->costume == 0) {
        r.x = t->page_x;
        r.y = t->page_y + y0;
    } else {
        r.x = t->page_x + 0x10;
        r.y = t->page_y + y1;
    }
    r.w = 0x10;
    r.h = 0x28;
    MoveImage(&r, t->page_x, t->page_y + 0x70);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 57 of 675 words, 788 bytes shorter. */
void Kelly_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;

    switch (code) {
    case 0:
        Kelly_FrameA = 0xFF;
        Kelly_FrameB = 0xFF;
        Kelly_FrameC = 0xFF;
        Kelly_Event(a, 1);
        Kelly_Event(a, 4);
        Kelly_Event(a, 0x65);
        Kelly_Event(a, 0x68);
        Kelly_Event(a, 0xC9);
        Kelly_Event(a, 0x12D);
        break;
    case 1: SHOW(0, 1, 18); Kelly_Shown[0] = M[1]; break;
    case 2: SHOW(0, 2, 18); Kelly_Shown[0] = M[2]; break;
    case 3: SHOW(0, 3, 18); Kelly_Shown[0] = M[3]; break;
    case 0x578: SHOW(0, 8, 18); Kelly_Shown[0] = M[8]; break;
    case 0x579: SHOW(0, 9, 18); Kelly_Shown[0] = M[9]; break;
    case 4: SHOW(4, 5, 19); Kelly_Shown[1] = M[5]; break;
    case 5: SHOW(4, 6, 19); Kelly_Shown[1] = M[6]; break;
    case 6: SHOW(4, 7, 19); Kelly_Shown[1] = M[7]; break;
    case 0x65:
        if (Kelly_FrameA != 0) { strip(a, 0, 0, 0); Kelly_FrameA = 0; }
        break;
    case 0x66:
        if (Kelly_FrameA != 1) { strip(a, 0x40, 0, 0); Kelly_FrameA = 1; }
        break;
    case 0x67:
        if (Kelly_FrameA != 2) { strip(a, 0x80, 0, 0); Kelly_FrameA = 2; }
        break;
    case 0x68:
        if (Kelly_FrameB != 0) { strip(a, 0, 0x24, 0xC0); Kelly_FrameB = 0; }
        break;
    case 0x69:
        if (Kelly_FrameB != 1) { strip(a, 0x40, 0x24, 0xC0); Kelly_FrameB = 1; }
        break;
    case 0x6A:
        if (Kelly_FrameB != 2) { strip(a, 0x80, 0x24, 0xC0); Kelly_FrameB = 2; }
        break;
    case 0xC9:
        if (Kelly_FrameC != 0) { strip_c(a, 0x98, 0xA0); Kelly_FrameC = 0; }
        break;
    case 0xCA:
        if (Kelly_FrameC != 1) { strip_c(a, 0xC0, 0xC8); Kelly_FrameC = 1; }
        break;
    case 0x12D: Kelly_Flag = 0; break;
    case 0x12E: Kelly_Flag = 1; break;
    case 0x12F: Kelly_PropState(a, 2); break;
    case 0x130: Kelly_PropState(a, 3); break;
    case 0x385:
        if (a->viewer == 0 && (unsigned)(g_GameType - 1) < 2)
            Dancer_StartVibration(a);
        break;
    case 0x386:
        if (a->viewer == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76D4(a);
        break;
    case 0x387:
        if (a->viewer == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76DC(a);
        break;
    case 0x582: Kelly_Ovl2814(a); break;
    case 0x583: Kelly_ResetFlag(a); break;
    }
}
