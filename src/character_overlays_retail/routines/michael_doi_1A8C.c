/* MichaelDoi_Event: Michael Doi's overlay, ovl+0x1A8C (P1 801CDF9C, P2 801D55F0; costume 1 and 2 copies alike),
 * 1152 bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (288 words; the P2 copy is
 * the same code relocated). CharOverlay_Event[side][15] (800565DC: row 0 entry 15 = 801CDF9C, row 1 = 801D55F0;
 * Confirmed); also called from the copy itself (ovl+0x1EC8.., ovl+0x2024, ovl+0x2034, ovl+0x20C0, ovl+0x22C0). Game
 * Flow 800976AC / 800976D4 / 800976DC Everything else does nothing. The slot is CharTexSlots[side][15] (Michael Doi
 * is id 15). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

#define CHAR_ROWS 19
#define CHAR_DOI 15

typedef struct { s16 x, y, w, h; } RECT;
typedef struct TexSlot {
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A */
    u8 opaque2C[0x2C];
    u16 src_x, src_y;                  /* +0x58 / +0x5A */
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
    u8 opaque2C[0x7F5 - 0x2C];
    u8 hand_a;                         /* +0x7F5 */
    u8 opaque7F6;
    u8 hand_b;                         /* +0x7F7 */
} Actor;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
void Dancer_StartVibration(Actor *a);  /* 800976AC Game Flow */
void GameFlow_Empty76D4(Actor *a);     /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(Actor *a);     /* 800976DC Game Flow, empty (jr ra) */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */

extern u8 g_DoiFaceA;                  /* ovl+0x2F78 frame shown, 0xFF = none */
extern u8 g_DoiFaceB;                  /* ovl+0x2F79 */
extern u8 g_DoiHandA;                  /* ovl+0x2F7D */
extern u8 g_DoiHandB;                  /* ovl+0x2F7E */

void MichaelDoi_Event(Actor *a, unsigned code);

static void face_a(Actor *a, int frame)
{
    TexSlot *t = CharTexSlots[a->side][CHAR_DOI];
    RECT r;

    r.x = t->src_x + 0x10 * frame;
    r.w = 0x10;
    r.h = 0x40;
    r.y = t->src_y;
    MoveImage(&r, t->page_x + 2, t->page_y + 8);
    g_DoiFaceA = frame;
}

static void face_b(Actor *a, int frame)
{
    TexSlot *t = CharTexSlots[a->side][CHAR_DOI];
    RECT r;

    r.x = t->src_x + 0x14 * frame;
    r.w = 0x14;
    r.h = 0x30;
    r.y = t->src_y + 0x40;
    MoveImage(&r, t->page_x, t->page_y + 0x58);
    g_DoiFaceB = frame;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 23 of 288 words, 364 bytes shorter. */
void MichaelDoi_Event(Actor *a, unsigned code)
{
    ModelNode *n = a->nodes;

    switch (code) {
    case 0:
        g_DoiFaceA = 0xFF;
        MichaelDoi_Event(a, 1);
        MichaelDoi_Event(a, 4);
        MichaelDoi_Event(a, 0x65);
        MichaelDoi_Event(a, 0xC9);
        break;
    case 1: n[17].child = &n[18]; a->hand_a = g_DoiHandA = 18; break;
    case 2: n[17].child = &n[22]; a->hand_a = g_DoiHandA = 22; break;
    case 3: n[17].child = &n[24]; a->hand_a = g_DoiHandA = 24; break;
    case 4: n[20].child = &n[21]; a->hand_b = g_DoiHandB = 21; break;
    case 5: n[20].child = &n[23]; a->hand_b = g_DoiHandB = 23; break;
    case 6: n[20].child = &n[25]; a->hand_b = g_DoiHandB = 25; break;
    case 0x65: if (g_DoiFaceA != 0) face_a(a, 0); break;
    case 0x66: if (g_DoiFaceA != 1) face_a(a, 1); break;
    case 0x67: if (g_DoiFaceA != 2) face_a(a, 2); break;
    case 0xC9: if (g_DoiFaceB != 0) face_b(a, 0); break;
    case 0xCA: if (g_DoiFaceB != 1) face_b(a, 1); break;
    case 0x385:
        if (a->view == 0 && (unsigned)(g_GameType - 1) < 2)
            Dancer_StartVibration(a);
        break;
    case 0x386:
        if (a->view == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76D4(a);
        break;
    case 0x387:
        if (a->view == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76DC(a);
        break;
    }
}
