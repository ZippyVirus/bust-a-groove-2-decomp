/* Hiro_SmokeFrame: Hiro's overlay, ovl+0xF30 (P1 801CD440, P2 801D4A94; costumes 1 and 2 alike), 228 bytes, USA
 * BAG2. DECOMPILED 2026-11-27 from the retail bytes (capstone listing of all four copies; P1 and P2 are the same
 * code relocated). What it does (Confirmed from the bytes): when `which` differs from the last value it was called
 * with, copies one 16x1 VRAM row (a CLUT row: Likely) from row 10 + which (costume 1) or 9 + which (costume 2)
 * below the slot's +0x20 spot to 2 (costume 1) or 8 (costume 2) rows below it, and remembers `which`. */

typedef unsigned char u8;
typedef short s16;

typedef struct { s16 x, y, w, h; } RECT;

typedef struct Actor {
    u8 opaque000[5];
    u8 side;                        /* +0x005 0 = P1, 1 = P2 */
    u8 costume;                     /* +0x006 nonzero for costume 2 */
} Actor;

typedef struct CharTexSlot {        /* 0x90-byte records the CharTexSlots table points at (executable data) */
    u8 opaque00[0x20];
    s16 dst20_x, dst20_y;           /* +0x20 */
    u8 opaque24[0x6C];
} CharTexSlot;

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern u8 Hiro_SmokeFrameShown;                   /* ovl+0x5138 the last `which` */

int MoveImage(RECT *rect, int x, int y);          /* 800482F4 PsyQ libgpu */

#define HIRO 8

void Hiro_SmokeFrame(Actor *actor, int which)
{
    CharTexSlot *tex;
    RECT r;

    if (Hiro_SmokeFrameShown == which)
        return;
    tex = CharTexSlots[actor->side][HIRO];
    if (actor->costume == 0) {
        r.x = tex->dst20_x;
        r.y = (s16)(tex->dst20_y + 0xA) + which;
        r.w = 0x10;
        r.h = 1;
        MoveImage(&r, tex->dst20_x, tex->dst20_y + 2);
        Hiro_SmokeFrameShown = which;
    } else {
        r.x = tex->dst20_x;
        r.y = (s16)(tex->dst20_y + 9) + which;
        r.w = 0x10;
        r.h = 1;
        MoveImage(&r, tex->dst20_x, tex->dst20_y + 8);
        Hiro_SmokeFrameShown = which;
    }
}
