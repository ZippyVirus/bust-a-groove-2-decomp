/* Hiro_PropEvent: Hiro's overlay, ovl+0x124 (P1 801CC634, P2 801D3C88; costumes 1 and 2 alike), 936 bytes, USA
 * BAG2. DECOMPILED 2026-11-27 from the retail bytes (capstone listing of all four copies). The P1 and P2 copies are
 * the same code relocated, except that each reads its own side's prop object (80060E20 in P1, 80060E28 in P2:
 * OVL_SIDE below). Only caller: Hiro_Event (ovl+0x3654, hiro_3654.c) for events 0x712, 0x713, 0x71C, 0x71D and
 * (from event 0x708) 0x726. Events 0x715..0x71B, 0x71E, 0x720..0x725 do nothing. */

typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct { s16 m[3][3]; s16 pad; int t[3]; } MATRIX;          /* PsyQ libgte */
typedef struct { int vx, vy, vz, pad; } VECTOR;
typedef struct { s16 x, y, w, h; } RECT;

typedef struct Pose { u32 w[5]; } Pose;   /* a node's pose record (what the words hold: Unknown) */

typedef struct ModelNode {
    u32 pose0[2];                   /* +0x00 */
    int scale[3];                   /* +0x08 node scale (4.12) */
    int pose14;                     /* +0x14 */
    int trans[3];                   /* +0x18 node translation */
    int pose24;                     /* +0x24 */
    Pose *pose_src;                 /* +0x28 a record the pose block is copied from (5 words read here) */
    MATRIX world;                   /* +0x2C world matrix (t = world position) */
    u8 opaque4C[0x4C];
    struct ModelNode *sibling;      /* +0x98 the node drawn next (the hand variants are switched through it) */
    u8 opaque9C[0x14];
} ModelNode;

typedef struct Actor {
    u8 opaque000[5];
    u8 side;                        /* +0x005 0 = P1, 1 = P2 */
    u8 costume;                     /* +0x006 nonzero for costume 2 (the Setup units' costume flag) */
    u8 opaque007[0x21];
    ModelNode *nodes;               /* +0x028 node list */
} Actor;

typedef struct CharTexSlot {        /* 0x90-byte records the CharTexSlots table points at (executable data): VRAM spots */
    u8 opaque00[0x20];
    s16 dst20_x, dst20_y;           /* +0x20 */
    u8 opaque24[4];
    s16 dst28_x, dst28_y;           /* +0x28 */
    u8 opaque2C[0x54];
    s16 src80_x, src80_y;           /* +0x80 */
    u8 opaque84[4];
    s16 src88_x, src88_y;           /* +0x88 */
} CharTexSlot;

typedef struct PropHold {           /* ovl+0x50C8: the prop as it was put away (event 0x713) */
    Pose pose;                      /* +0x00 from the prop node's pose source */
    int pos[3];                     /* +0x14 the prop node's world position */
    u16 h20;                        /* +0x20 = low half of pos[1] */
    u16 h22;                        /* +0x22 */
    u8 held;                        /* +0x24 1 = put away (0x713), 0 = 0x712 / 0x714 */
} PropHold;

typedef struct PropFlight {         /* ovl+0x50F8: the prop thrown from node 25 (events 0x71C / 0x71D) */
    Pose pose;                      /* +0x00 from node 25's pose source */
    int pos[3];                     /* +0x14 start position: node 25's matrix x offset vector, + its translation */
    u16 h20, h22, h24, pad26;       /* +0x20 cleared */
    u16 h28;                        /* +0x28 = low half of pos[1] */
    u16 h2A;                        /* +0x2A cleared */
    s16 event;                      /* +0x2C the event that started it (0x71C / 0x71D) */
    u8 active;                      /* +0x2E 1 = flying; 0x71F clears it */
    u8 started;                     /* +0x2F 1 once thrown; gates 0x71C/0x71D and enables 0x726 */
} PropFlight;

#define CHAR_ROWS 19
extern CharTexSlot *CharTexSlots[2][CHAR_ROWS];   /* 800548CC [side][character] */
extern ModelNode *g_PropObjects[2][2];            /* 80060E20 [side][object] (Actor_LoadModelPackage) */
extern s16 g_GameType;                            /* 8005E6A4 4 = Dance View */

extern VECTOR Hiro_FlightOffset;                  /* ovl+0x5070 data: offset applied by node 25's matrix */
extern PropHold Hiro_PropHold;                    /* ovl+0x50C8 */
extern PropFlight Hiro_PropFlight;                /* ovl+0x50F8 */

void Hiro_Event(Actor *actor, u32 event);         /* ovl+0x3654 (hiro_3654.c) */
void Copy32Bytes(void *dst, void *src);           /* 8001F0C8 */
void ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *out);  /* 8004588C PsyQ libgte */
int MoveImage(RECT *rect, int x, int y);          /* 800482F4 PsyQ libgpu */

#define HIRO 8
#if defined(OVL_BASE) && OVL_BASE == 0x801D3B64u
#define OVL_SIDE 1
#else
#define OVL_SIDE 0
#endif

/* NONMATCHING (CC1PSX 2.95.2 -O2): 57 differing rows, 28 bytes longer. One cause: retail copies the 5-word poses with
 * a fixed instruction block (lw $t0-$t3, sw $t0-$t3, lw $t0, sw $t0) that no C assignment or memcpy gives, so the
 * original had an assembler macro there. With that block in place of the two pose assignments, every other
 * instruction of this source matches retail (checked in a scratch build). */
void Hiro_PropEvent(Actor *actor, s16 event)
{
    ModelNode *n = actor->nodes;
    ModelNode *prop;
    CharTexSlot *tex;
    PropFlight *f;
    u16 *o;
    union {                                     /* one stack slot serves both */
        VECTOR v;
        RECT r;
    } u;

    switch (event) {
    case 0x712:                                   /* +0x184: take the prop out (drawn as node 18's sibling) */
        if (g_GameType == 4)
            return;
        Hiro_PropHold.held = 0;
        Hiro_Event(actor, 4);
        n[18].sibling = g_PropObjects[OVL_SIDE][0];
        return;
    case 0x713:                                   /* +0x1B8: put it away: keep its pose, shrink it 16x */
        prop = g_PropObjects[OVL_SIDE][0];
        if (g_GameType == 4)
            return;
        Hiro_PropHold.pose = *prop->pose_src;
        Hiro_PropHold.pos[0] = prop->world.t[0];
        Hiro_PropHold.pos[1] = prop->world.t[1];
        Hiro_PropHold.pos[2] = prop->world.t[2];
        prop->scale[0] >>= 4;
        prop->scale[1] >>= 4;
        prop->scale[2] >>= 4;
        n[18].sibling = 0;
        Hiro_PropHold.held = 1;
        Hiro_PropHold.h22 = 0;
        Hiro_PropHold.h20 = Hiro_PropHold.pos[1];
        return;
    case 0x714:                                   /* +0x26C: back to full size at a fixed offset */
        prop = g_PropObjects[OVL_SIDE][0];
        Hiro_PropHold.held = 0;
        prop->trans[0] = -0x320;
        prop->trans[1] = -0xFA0;
        prop->trans[2] = 0;
        prop->scale[0] <<= 4;
        prop->scale[1] <<= 4;
        prop->scale[2] <<= 4;
        return;
    case 0x71C:
    case 0x71D:                                   /* +0x2B8: throw it from node 25 (costume 2 only) */
        if (g_GameType == 4)
            return;
        if (actor->costume == 0)
            return;
        f = &Hiro_PropFlight;
        if (f->started != 0)
            return;
        Hiro_Event(actor, 0x70B);
        prop = &g_PropObjects[OVL_SIDE][0][1];      /* the prop's node 1 */
        Copy32Bytes(&n[25].world, &n[12].world);
        f->pose = *n[25].pose_src;
        ApplyMatrixLV(&n[25].world, &Hiro_FlightOffset, &u.v);
        u.v.vx += n[25].world.t[0];
        u.v.vy += n[25].world.t[1];
        u.v.vz += n[25].world.t[2];
        f->pos[0] = u.v.vx;
        f->pos[1] = u.v.vy;
        f->pos[2] = u.v.vz;
        f->active = 1;
        f->started = 1;
        f->event = event;
        f->h2A = 0;
        o = &f->h20;                            /* the three are one vector */
        o[0] = 0;
        o[1] = 0;
        o[2] = 0;
        f->h28 = f->pos[1];
        prop->scale[0] = 0x400;
        prop->scale[1] = 0x400;
        prop->scale[2] = 0x400;
        return;
    case 0x71F:                                   /* +0x3D8: the thrown prop lands */
        Hiro_Event(actor, 0x70A);
        Hiro_PropFlight.active = 0;
        return;
    case 0x726:                                   /* +0x3F0: copy two texture areas in VRAM (costume 2, once thrown) */
        if (actor->costume == 0)
            return;
        if (Hiro_PropFlight.started == 0)
            return;
        tex = CharTexSlots[actor->side][HIRO];
        u.r.x = tex->src88_x + 0x18;
        u.r.y = tex->src88_y + 0x40;
        u.r.w = 0x40;
        u.r.h = 0x40;
        MoveImage(&u.r, tex->dst28_x + 0x30, tex->dst28_y + 0xC0);
        u.r.x = tex->src80_x;
        u.r.y = tex->src80_y + 2;
        u.r.w = 0x10;
        u.r.h = 1;
        MoveImage(&u.r, tex->dst20_x, tex->dst20_y + 0xB);
        return;
    }
}
