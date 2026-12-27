/* EndingHost_Event: the character endings' host module, ovl+0x180C (801D5370; P2 window, base 801D3B64), 2620
 * bytes, USA BAG2. DECOMPILED 2026-11-27 from the retail bytes, every instruction (655 words). The host is loaded
 * for a character ending, where Stage Play (not Game Flow) is the mode overlay; this routine is
 * CharOverlay_Event[1][18] (800565DC row 1, entry 18 = 801D5370: Confirmed), the event handler of the ending's
 * second performer. Its texture slot is CharTexSlots[side][18] (retail rows 0 and 1 both point at 800546EC). */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;

#define CHAR_ROWS 19
#define ENDING_ROW 18                  /* the host's texture-slot row */

typedef struct { s16 x, y, w, h; } RECT;
typedef struct TexSlot {               /* a character texture slot record (executable data); Likely */
    u8 opaque0[0x28];
    s16 page_x, page_y;                /* +0x28 / +0x2A VRAM page the face cells go to */
    u8 opaque2C[0x2C];
    u16 src_x, src_y;                  /* +0x58 / +0x5A VRAM home of the cell strip */
} TexSlot;
typedef struct ModelNode {
    u8 opaque0[0x98];
    struct ModelNode *child;
    u8 opaque9C[0x14];
} ModelNode;
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                           /* +0x05 */
    u8 opaque6[0x22];
    ModelNode *nodes;                  /* +0x28 */
} Actor;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];  /* 800548CC [side][character] */
int MoveImage(RECT *r, int x, int y);        /* 800482F4 PsyQ libgpu */
void Memcpy_Fast(void *d, const void *s, int n);   /* 8001F038 */
void EndingHost_Ovl2248(Actor *a, int arg);  /* ovl+0x2248 (801D5DAC) */

extern u8 g_EndingFaceA;               /* ovl+0x578C (801D92F0) frame shown, 0xFF = none */
extern u8 g_EndingFaceB;               /* ovl+0x578D */
extern u8 g_EndingFaceC;               /* ovl+0x578E */
extern u8 g_EndingHostFlag;            /* ovl+0x57DC codes 0x12D / 0x12E */
extern u8 g_EndingLeftHand;            /* ovl+0x57DD node linked under node 14 */
extern u8 g_EndingRightHand;           /* ovl+0x57DE node linked under node 17 */

void EndingHost_Event(Actor *a, unsigned code);

/* face A: copy the cell at (sx, sy) onto the displayed place, unless frame n is shown already */
#define FACE_A(n, sx, sy) \
    if (g_EndingFaceA != (n)) { \
        t = CharTexSlots[a->side][ENDING_ROW]; \
        r.x = t->sx; \
        r.y = t->sy; \
        r.w = 0x10; \
        r.h = 0x45; \
        MoveImage(&r, t->page_x, t->page_y + 8); \
        g_EndingFaceA = (n); \
    }

/* face B: copy the cell at (sx, sy) onto the displayed place, unless frame n is shown already */
#define FACE_B(n, sx, sy) \
    if (g_EndingFaceB != (n)) { \
        t = CharTexSlots[a->side][ENDING_ROW]; \
        r.x = t->sx; \
        r.y = t->sy; \
        r.w = 0x10; \
        r.h = 0x45; \
        MoveImage(&r, t->page_x, t->page_y + 0x50); \
        g_EndingFaceB = (n); \
    }

/* face C: copy the cell at (sx, sy) onto the displayed place, unless frame n is shown already */
#define FACE_C(n, sx, sy) \
    if (g_EndingFaceC != (n)) { \
        t = CharTexSlots[a->side][ENDING_ROW]; \
        r.x = t->sx; \
        r.y = t->sy; \
        r.w = 0x10; \
        r.h = 0x40; \
        MoveImage(&r, t->page_x + 0x30, t->page_y); \
        g_EndingFaceC = (n); \
    }

void EndingHost_Event(Actor *a, unsigned code)
{
    ModelNode *n = a->nodes;
    TexSlot *t;

    RECT r;

    switch (code) {
    case 1:
        n[14].child = &n[15];
        g_EndingLeftHand = 15;
        break;
    case 2:
        n[14].child = &n[19];
        g_EndingLeftHand = 19;
        break;
    case 3:
        n[14].child = &n[20];
        g_EndingLeftHand = 20;
        break;
    case 4:
        n[17].child = &n[18];
        g_EndingRightHand = 18;
        break;
    case 5:
        n[17].child = &n[21];
        g_EndingRightHand = 21;
        break;
    case 6:
        n[17].child = &n[22];
        g_EndingRightHand = 22;
        break;
    case 0x65:
        FACE_A(0, src_x, src_y)
        break;
    case 0x66:
        FACE_A(1, src_x + 0x10, src_y)
        break;
    case 0x67:
        FACE_A(2, src_x + 0x20, src_y)
        break;
    case 0x68:
        FACE_B(0, src_x, src_y)
        break;
    case 0x69:
        FACE_B(1, src_x + 0x10, src_y)
        break;
    case 0x6A:
        FACE_B(2, src_x + 0x20, src_y)
        break;
    case 0x712:
        FACE_A(3, src_x + 0x30, src_y)
        break;
    case 0x713:
        FACE_A(4, src_x, src_y + 0x48)
        break;
    case 0x714:
        FACE_B(3, src_x + 0x30, src_y)
        break;
    case 0x715:
        FACE_B(4, src_x, src_y + 0x48)
        break;
    case 0x716:
        FACE_A(5, src_x + 0x30, src_y + 0x88)
        break;
    case 0x717:
        FACE_B(5, src_x + 0x30, src_y + 0x88)
        break;
    case 0xC9:
        FACE_C(0, src_x + 0x10, src_y + 0x48)
        break;
    case 0xCA:
        FACE_C(1, src_x + 0x30, src_y + 0x48)
        break;
    case 0x71C:
        FACE_C(2, page_x + 0x30, page_y + 0x40)
        break;
    case 0x71D:
        FACE_C(3, src_x + 0x20, src_y + 0x48)
        break;
    case 0x71E:
        FACE_C(4, page_x + 0x20, page_y + 0x40)
        break;
    case 0x708:
        n[11].child = &n[23];
        break;
    case 0x709:
        Memcpy_Fast(&n[0], &n[23], sizeof(ModelNode));
        break;
    case 0x70A:
        n[11].child = &n[23];
        break;
    case 0x70B:
        n[11].child = &n[23];
        break;
    case 0x70C:
        n[11].child = &n[23];
        break;
    case 0x70D:
        n[11].child = &n[23];
        break;
    case 0x70E:
        n[11].child = &n[23];
        n[17].child = &n[24];
        g_EndingRightHand = 24;
        break;
    case 0x70F:
        n[11].child = &n[23];
        break;
    case 0x12D:
        g_EndingHostFlag = 0;
        break;
    case 0x12E:
        g_EndingHostFlag = 1;
        break;
    case 0x12F:
        EndingHost_Ovl2248(a, 2);
        break;
    case 0x130:
        EndingHost_Ovl2248(a, 3);
        break;
    case 0:
        g_EndingFaceA = 0xFF;
        g_EndingFaceB = 0xFF;
        EndingHost_Event(a, 1);
        EndingHost_Event(a, 4);
        EndingHost_Event(a, 0x65);
        EndingHost_Event(a, 0x68);
        EndingHost_Event(a, 0x12D);
        break;
    }
}
