/* Strike_Event: Strike's overlay, ovl+0x1EA0 (P1 801CE3B0, P2 801D5A04), USA BAG2. DECOMPILED 2026-11-27 from the
 * retail bytes, every instruction (616 words). P1, P2 and costume 1 / 2 copies are the same code relocated.
 * Strike's event handler (the strike_setup.c Strike_Ovl1EA0; Setup calls it with code 0, the overlay's per-frame
 * routine at ovl+0x2870 with 0xC9 + an alternating bit of the match timer). Strike_FaceSel = 0xFF, then codes 1, 4,
 * 0x44D, 0x44F, 0x457, 0x459, 0x45B, 0x45D, 0xC9 1..3 first hand: node HandNode[2] draws HandNode[3 / 4 / 5] (node
 * +0x98), the actor's node remap byte (+0x7EA + HandNode[14] - HandNode[13]) and Strike_HandShown[0] take that node
 * number 4..6 second hand: HandNode[6] draws HandNode[7 / 8 / 9] (remap slot HandNode[15]), Strike_HandShown[1]
 * 0x44C / 0x44D nodes HandNode[3..5] draw HandNode[10] / nothing (+0x98 = 0) 0x44E / 0x44F nodes HandNode[7..9]
 * draw HandNode[11] / nothing; 0x450: HandNode[12] 0xC9 / 0xCA face frame 0 / 1: MoveImage of a 10 x 36 VRAM rect
 * from the texture slot's page + (0x1C, 0xA8 or 0xCC) to (page x, +0x5A + 0xC), unless Strike_FaceSel already shows
 * it 0x385..0x387 outside Dance View (actor +7 == 0) in game types 1/2: Game Flow 800976AC / 800976D4 / 800976DC
 * 0x456..0x459 Strike_PaletteRowA (ovl+0x1D40) / Strike_PaletteRowB (ovl+0x1DF0) with 1 / 0 0x45A / 0x45C arm
 * effect A / B: flag = 1, its counter = 0; 0x45B / 0x45D: flag = 0 and ovl+0x1C78 / ovl+0x1CDC with 0 The texture
 * slot is CharTexSlots[side][1] (800548CC, [2][19] pointers; Strike is id 1). Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A */
    u8 opaque2C[0x2E];
    s16 src_y;                         /* +0x5A */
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
#define NODE_REMAP(a) ((u8 *)(a) + 0x7EA)   /* actor bytes indexed by node number - HandNode[13] */

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */
void Dancer_StartVibration(Actor *a);  /* 800976AC Game Flow */
void GameFlow_Empty76D4(Actor *a);     /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(Actor *a);     /* 800976DC Game Flow, empty (jr ra) */

void Strike_Ovl1C78(Actor *a, int n);      /* ovl+0x1C78 arm effect A (not decompiled) */
void Strike_Ovl1CDC(Actor *a, int n);      /* ovl+0x1CDC arm effect B (not decompiled) */
void Strike_PaletteRowA(Actor *a, int sel); /* ovl+0x1D40 */
void Strike_PaletteRowB(Actor *a, int sel); /* ovl+0x1DF0 */

extern u8 Strike_FaceSel;              /* ovl+0x3E1A face frame shown, 0xFF = none (BSS) */
extern u8 Strike_EffectA;              /* ovl+0x3E1B */
extern u8 Strike_EffectB;              /* ovl+0x3E1C */
extern u16 Strike_EffectATime;         /* ovl+0x3E1E */
extern u16 Strike_EffectBTime;         /* ovl+0x3E20 */
extern u8 Strike_HandNode[16];         /* ovl+0x3E22 node numbers (Setup fills them per costume) */
extern u8 Strike_HandShown[2];         /* ovl+0x4A69 node shown by each hand */

#define STRIKE 1
#define HN Strike_HandNode

/* node HN[s] draws node HN[d]; the remap byte of node HN[r] takes HN[d] (retail re-reads every byte) */
#define SHOW(s, d, r) \
    (nodes[HN[s]].shape = &nodes[HN[d]], NODE_REMAP(a)[HN[r] - HN[13]] = HN[d])

static void face(Actor *a, int frame)
{
    TexSlot *t = CharTexSlots[a->side][STRIKE];
    RECT r;

    r.x = t->page_x + 0x1C;
    r.y = t->page_y + (frame ? 0xCC : 0xA8);
    r.w = 0xA;
    r.h = 0x24;
    MoveImage(&r, t->page_x, t->src_y + 0xC);
    Strike_FaceSel = frame;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 616 words, 164 bytes shorter. */
void Strike_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;

    switch (code) {
    case 0:
        Strike_FaceSel = 0xFF;
        Strike_Event(a, 1);
        Strike_Event(a, 4);
        Strike_Event(a, 0x44D);
        Strike_Event(a, 0x44F);
        Strike_Event(a, 0x457);
        Strike_Event(a, 0x459);
        Strike_Event(a, 0x45B);
        Strike_Event(a, 0x45D);
        Strike_Event(a, 0xC9);
        break;
    case 1: SHOW(2, 3, 14); Strike_HandShown[0] = HN[3]; break;
    case 2: SHOW(2, 4, 14); Strike_HandShown[0] = HN[4]; break;
    case 3: SHOW(2, 5, 14); Strike_HandShown[0] = HN[5]; break;
    case 4: SHOW(6, 7, 15); Strike_HandShown[1] = HN[7]; break;
    case 5: SHOW(6, 8, 15); Strike_HandShown[1] = HN[8]; break;
    case 6: SHOW(6, 9, 15); Strike_HandShown[1] = HN[9]; break;
    case 0xC9:
        if (Strike_FaceSel != 0)
            face(a, 0);
        break;
    case 0xCA:
        if (Strike_FaceSel != 1)
            face(a, 1);
        break;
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
    case 0x44C:
        nodes[HN[3]].shape = &nodes[HN[10]];
        nodes[HN[4]].shape = &nodes[HN[10]];
        nodes[HN[5]].shape = &nodes[HN[10]];
        break;
    case 0x44D:
        nodes[HN[3]].shape = 0;
        nodes[HN[4]].shape = 0;
        nodes[HN[5]].shape = 0;
        break;
    case 0x44E:
        nodes[HN[7]].shape = &nodes[HN[11]];
        nodes[HN[8]].shape = &nodes[HN[11]];
        nodes[HN[9]].shape = &nodes[HN[11]];
        break;
    case 0x44F:
        nodes[HN[7]].shape = 0;
        nodes[HN[8]].shape = 0;
        nodes[HN[9]].shape = 0;
        break;
    case 0x450:
        nodes[HN[7]].shape = &nodes[HN[12]];
        nodes[HN[8]].shape = &nodes[HN[12]];
        nodes[HN[9]].shape = &nodes[HN[12]];
        break;
    case 0x456: Strike_PaletteRowA(a, 1); break;
    case 0x457: Strike_PaletteRowA(a, 0); break;
    case 0x458: Strike_PaletteRowB(a, 1); break;
    case 0x459: Strike_PaletteRowB(a, 0); break;
    case 0x45A:
        Strike_EffectA = 1;
        Strike_EffectATime = 0;
        break;
    case 0x45B:
        Strike_EffectA = 0;
        Strike_Ovl1C78(a, 0);
        break;
    case 0x45C:
        Strike_EffectB = 1;
        Strike_EffectBTime = 0;
        break;
    case 0x45D:
        Strike_EffectB = 0;
        Strike_Ovl1CDC(a, 0);
        break;
    }
}
