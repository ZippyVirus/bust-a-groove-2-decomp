/* SushiBoy_Event: Sushi Boy's overlay, ovl+0x3E64 (P1 801D0374, P2 801D79C8; costume 1 and 2 copies alike), 1160
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (290 words; the P2 copy is the
 * same code relocated). CharOverlay_Event[side][13] (800565DC: row 0 entry 13 = 801D0374, row 1 = 801D79C8;
 * Confirmed); also called from the copy itself (ovl+0x42A8.., ovl+0x43F8, ovl+0x4480, ovl+0x45F0). Game Flow
 * 800976AC / 800976D4 / 800976DC The codes 2, 3 and everything else do nothing. The slot is CharTexSlots[side][13]
 * (Sushi Boy is id 13). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

#define CHAR_ROWS 19
#define CHAR_SUSHI 13

typedef struct { s16 x, y, w, h; } RECT;
typedef struct TexSlot {
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A */
} TexSlot;
typedef struct ModelNode {
    u8 opaque0[0x98];
    struct ModelNode *child;
    u8 opaque9C[0x14];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x005 */
    u8 opaque6;
    u8 view;                           /* +0x007 non-zero in Dance View */
    u8 opaque8[0x20];
    ModelNode *nodes;                  /* +0x028 */
    u8 opaque2C[0x7F0 - 0x2C];
    u8 left_hand;                      /* +0x7F0 */
    u8 opaque7F1;
    u8 right_hand;                     /* +0x7F2 */
} Actor;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
void Dancer_StartVibration(Actor *a);  /* 800976AC Game Flow */
void GameFlow_Empty76D4(Actor *a);     /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(Actor *a);     /* 800976DC Game Flow, empty (jr ra) */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */

extern u8 g_SushiFaceA;                /* ovl+0x53A0 frame shown, 0xFF = none */
extern u8 g_SushiFaceB;                /* ovl+0x53A1 */
extern u8 g_SushiLeftHand;             /* ovl+0x5470 */
extern u8 g_SushiRightHand;            /* ovl+0x5471 */

void SushiBoy_Event(Actor *a, unsigned code);

/* the first face area: copy cell n of the texture slot onto the displayed one, unless it is there already */
#define FACE_A(n) \
    if (g_SushiFaceA != (n)) { \
        t = CharTexSlots[a->side][CHAR_SUSHI]; \
        r.x = t->page_x + 0x30; \
        r.y = t->page_y + (n) * 0x30; \
        r.w = 8; \
        r.h = 0x30; \
        MoveImage(&r, t->page_x + 4, t->page_y); \
        g_SushiFaceA = (n); \
    }

/* the second face area: copy cell n of the texture slot onto the displayed one, unless it is there already */
#define FACE_B(n) \
    if (g_SushiFaceB != (n)) { \
        t = CharTexSlots[a->side][CHAR_SUSHI]; \
        r.x = t->page_x + (n) * 0x14; \
        r.y = t->page_y + 0xC0; \
        r.w = 0x14; \
        r.h = 0x28; \
        MoveImage(&r, t->page_x + 0xE, t->page_y); \
        g_SushiFaceB = (n); \
    }

void SushiBoy_Event(Actor *a, unsigned code)
{
    ModelNode *n = a->nodes;

    TexSlot *t;
    RECT r;

    switch (code) {
    case 1:
        n[13].child = &n[14];
        g_SushiLeftHand = a->left_hand = 14;
        break;
    case 4:
        n[16].child = &n[17];
        g_SushiRightHand = a->right_hand = 17;
        break;
    case 0x65:
        FACE_A(0)
        break;
    case 0x66:
        FACE_A(1)
        break;
    case 0x67:
        FACE_A(2)
        break;
    case 0xC9:
        FACE_B(0)
        break;
    case 0xCA:
        FACE_B(1)
        break;
    case 0x385:
        if (a->view == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(a);
        break;
    case 0x386:
        if (a->view == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76D4(a);
        break;
    case 0x387:
        if (a->view == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76DC(a);
        break;
    case 0x8FC:
        n[16].child = &n[18];
        g_SushiRightHand = a->right_hand = 18;
        break;
    case 0x8FD:
        n[13].child = &n[20];
        g_SushiLeftHand = a->left_hand = 20;
        break;
    case 0:
        g_SushiFaceA = 0xFF;
        g_SushiFaceB = 0xFF;
        SushiBoy_Event(a, 1);
        SushiBoy_Event(a, 4);
        SushiBoy_Event(a, 0x65);
        SushiBoy_Event(a, 0xC9);
        break;
    }
}
