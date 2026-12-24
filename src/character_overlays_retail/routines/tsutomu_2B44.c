/* Tsutomu_Event: Tsutomu's overlay, ovl+0x2B44 (P1 801CF054) / ovl+0x273C (P2 801D62A0), USA BAG2. DECOMPILED
 * 2026-11-27 from the retail bytes, every instruction (338 words; costume 1 and 2 copies identical; the P2 copy is
 * a smaller build: code 0x408 lower, data 0x1CD8 lower relative to its base). CharOverlay_Event[side][3] (800565DC:
 * row 0 entry 3 = 801CF054, row 1 entry 3 = 801D62A0); Codes (Confirmed from the bytes; meanings Likely): 0 reset:
 * both face states 0xFF, then codes 1, 4, 0x65, 0xC9 1, 2, 0x514 hand A: node 17's attachment (+0x98) = node 18 /
 * 22 / 26 (2 also clears node 22's); actor +0x7F8 and g_TsutomuHandA = that node number 4, 5, 0x515 hand B: node
 * 20's attachment = node 21 / 23 / 27 (5 also clears node 23's); actor +0x7F6, g_TsutomuHandB 0x516, 0x517 code 2 /
 * 5, then node 22 / 23's attachment = node 24 / 25 0x65..0x67 face A frame 0..2: MoveImage of a 14 x 96 VRAM rect
 * from the character's texture slot (column 0 / 14 / 28) to the slot's page + (2, 8), unless g_TsutomuFaceA already
 * shows it 0xC9, 0xCA face B frame 0..1: an 18 x 64 rect (row 0 / 64, column 42) to the page + (18, 0), unless
 * shown 0x385..0x387 outside Dance View (actor +7 == 0) in game types 1/2: Game Flow 800976AC
 * (Dancer_StartVibration) / 800976D4 / 800976DC 0x51E Tsutomu_Ovl2A28(rand() % 8 + 1); 0x51F Tsutomu_Ovl2A28(-1)
 * The texture slot is CharTexSlots[side][3] (800548CC, [2][19] pointers; Tsutomu is id 3). Stated as CHAR_ROWS. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

typedef struct { s16 x, y, w, h; } RECT;
typedef struct {                       /* a character texture slot record (executable data, 80052FAC..); Likely */
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A VRAM destination of the face frames */
    u8 opaque2C[0x2C];
    u16 src_x, src_y;                  /* +0x58 / +0x5A VRAM home of the frame strip */
} TexSlot;

#define CHAR_ROWS 19
extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
extern u16 g_GameType;                 /* 8005E6A4 1 = normal 1P, 2 = VS, ... */
int MoveImage(RECT *r, int x, int y);  /* 800482F4 PsyQ libgpu */
int rand(void);                        /* 8004B5DC PsyQ libc (BIOS A(2Fh)) */
void Dancer_StartVibration(u8 *actor); /* 800976AC Game Flow */
void GameFlow_Empty76D4(u8 *actor);    /* 800976D4 Game Flow, empty (jr ra) */
void GameFlow_Empty76DC(u8 *actor);    /* 800976DC Game Flow, empty (jr ra) */

extern u8 g_TsutomuFace[2];            /* 801D2274 (P1) [0] face A frame, [1] face B frame (0xFF = none) */
extern u8 g_TsutomuHandA;              /* 801D2279 (P1) */
extern u8 g_TsutomuHandB;              /* 801D227A (P1) */
void Tsutomu_Ovl2A28(int arg);         /* ovl+0x2A28 (P1) */
extern u8 g_TsutomuFace_P2[2];         /* 801D7BF0 (P2) */
extern u8 g_TsutomuHandA_P2;           /* 801D7BF5 (P2) */
extern u8 g_TsutomuHandB_P2;           /* 801D7BF6 (P2) */
void Tsutomu_Ovl2A28_P2(int arg);      /* ovl+0x2620 (P2) */
#if OVL_BASE == 0x801D3B64u
#define P2(x) x##_P2
#define g_TsutomuFace P2(g_TsutomuFace)
#define g_TsutomuHandA P2(g_TsutomuHandA)
#define g_TsutomuHandB P2(g_TsutomuHandB)
#define Tsutomu_Ovl2A28 P2(Tsutomu_Ovl2A28)
#endif

#define NODE(n, k) ((n) + (k) * 0xB0)                  /* model node k (0xB0 bytes) */
#define ATTACH(n, k) (*(u8 **)(NODE(n, k) + 0x98))     /* node k's attachment */
#define TSUTOMU 3

static void face_move(u8 *chr, int dx, int dy, int w, int h, int to_x, int to_y)
{
    TexSlot *t = CharTexSlots[chr[5]][TSUTOMU];
    RECT r;

    r.x = t->src_x + dx;
    r.w = w;
    r.h = h;
    r.y = t->src_y + dy;
    MoveImage(&r, t->page_x + to_x, t->page_y + to_y);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 338 words, 208 bytes shorter. */
void Tsutomu_Event(u8 *chr, unsigned code)
{
    u8 *n = *(u8 **)(chr + 0x28);      /* the model's node list */
    int r;

    switch (code) {
    case 0:
        g_TsutomuFace[0] = 0xFF;
        g_TsutomuFace[1] = 0xFF;
        Tsutomu_Event(chr, 1);
        Tsutomu_Event(chr, 4);
        Tsutomu_Event(chr, 0x65);
        Tsutomu_Event(chr, 0xC9);
        break;
    case 1:
    case 2:
    case 0x514: {
        int k = code == 1 ? 18 : code == 2 ? 22 : 26;
        ATTACH(n, 17) = NODE(n, k);
        chr[0x7F8] = k;
        g_TsutomuHandA = k;
        if (code == 2)
            ATTACH(n, 22) = 0;
        break;
    }
    case 4:
    case 5:
    case 0x515: {
        int k = code == 4 ? 21 : code == 5 ? 23 : 27;
        ATTACH(n, 20) = NODE(n, k);
        chr[0x7F6] = k;
        g_TsutomuHandB = k;
        if (code == 5)
            ATTACH(n, 23) = 0;
        break;
    }
    case 0x516:
        Tsutomu_Event(chr, 2);
        ATTACH(n, 22) = NODE(n, 24);
        break;
    case 0x517:
        Tsutomu_Event(chr, 5);
        ATTACH(n, 23) = NODE(n, 25);
        break;
    case 0x65:
        if (g_TsutomuFace[0] == 0)
            break;
        face_move(chr, 0, 0, 14, 0x60, 2, 8);
        g_TsutomuFace[0] = 0;
        break;
    case 0x66:
        if (g_TsutomuFace[0] == 1)
            break;
        face_move(chr, 14, 0, 14, 0x60, 2, 8);
        g_TsutomuFace[0] = 1;
        break;
    case 0x67:
        if (g_TsutomuFace[0] == 2)
            break;
        face_move(chr, 0x1C, 0, 14, 0x60, 2, 8);
        g_TsutomuFace[0] = 2;
        break;
    case 0xC9:
        if (g_TsutomuFace[1] == 0)
            break;
        face_move(chr, 0x2A, 0, 0x12, 0x40, 0x12, 0);
        g_TsutomuFace[1] = 0;
        break;
    case 0xCA:
        if (g_TsutomuFace[1] == 1)
            break;
        face_move(chr, 0x2A, 0x40, 0x12, 0x40, 0x12, 0);
        g_TsutomuFace[1] = 1;
        break;
    case 0x385:
        if (chr[7] == 0 && (unsigned)(g_GameType - 1) < 2)
            Dancer_StartVibration(chr);
        break;
    case 0x386:
        if (chr[7] == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76D4(chr);
        break;
    case 0x387:
        if (chr[7] == 0 && (unsigned)(g_GameType - 1) < 2)
            GameFlow_Empty76DC(chr);
        break;
    case 0x51E:
        r = rand();
        Tsutomu_Ovl2A28(r % 8 + 1);
        break;
    case 0x51F:
        Tsutomu_Ovl2A28(-1);
        break;
    }
}
