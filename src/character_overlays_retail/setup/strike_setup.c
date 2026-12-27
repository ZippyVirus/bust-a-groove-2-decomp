/* Strike's overlay Setup (CharOverlay_Setup[side][1], ovl+0x2958; P1 801CEE68, P2 801D64BC), USA BAG2. DECOMPILED
 * 2026-11-26 from the retail bytes, every instruction (477 words; P1 and P2, costume 1 and 2: the same code
 * relocated). Run by the executable on every overlay load and RETRY (Match_ReplayReset 80031E70). */

typedef struct { unsigned int w[10]; } NodeXform;  /* node +0x00: the 40-byte transform of the model file */
typedef struct ModelNode {                        /* 0xB0 bytes (animation_request.c) */
    NodeXform xf;                                 /* +0x00 */
    void *matrix;                                 /* +0x28 copied with the transform */
    unsigned char opaque2C[0x84];
} ModelNode;
typedef struct Actor {
    unsigned char opaque0[6];
    unsigned char costume;                        /* +0x06 0 = first costume, else second (lbu) */
    unsigned char opaque7[0x21];
    ModelNode *nodes;                             /* +0x28 node list */
} Actor;

/* word at +0x28 first, then the transform; node numbers reloaded for the second copy (as retail) */
#define COPY_HAND(n, dst, src) ((n)[dst].matrix = (n)[src].matrix, (n)[dst].xf = (n)[src].xf)

/* BSS past the payload (ovl+0x3E16). Two selection bytes (0xFF = none; ovl+0x1EA0 writes the bytes after them),
 * then the node numbers: read here [0], [1], [3], [7] = default hands, [4], [5] / [8], [9] / [10] / [11], [12] =
 * their alternates; [2], [6], [13]..[15] are only set here. */
extern unsigned char Strike_HandSelA;            /* ovl+0x3E18 */
extern unsigned char Strike_HandSelB;            /* ovl+0x3E19 */
extern unsigned char Strike_HandNode0;      /* ovl+0x3E22 */
extern unsigned char Strike_HandNode1;      /* ovl+0x3E23 */
extern unsigned char Strike_HandNode2;      /* ovl+0x3E24 */
extern unsigned char Strike_HandNode3;      /* ovl+0x3E25 */
extern unsigned char Strike_HandNode4;      /* ovl+0x3E26 */
extern unsigned char Strike_HandNode5;      /* ovl+0x3E27 */
extern unsigned char Strike_HandNode6;      /* ovl+0x3E28 */
extern unsigned char Strike_HandNode7;      /* ovl+0x3E29 */
extern unsigned char Strike_HandNode8;      /* ovl+0x3E2A */
extern unsigned char Strike_HandNode9;      /* ovl+0x3E2B */
extern unsigned char Strike_HandNode10;     /* ovl+0x3E2C */
extern unsigned char Strike_HandNode11;     /* ovl+0x3E2D */
extern unsigned char Strike_HandNode12;     /* ovl+0x3E2E */
extern unsigned char Strike_HandNode13;     /* ovl+0x3E2F */
extern unsigned char Strike_HandNode14;     /* ovl+0x3E30 */
extern unsigned char Strike_HandNode15;     /* ovl+0x3E31 */

void Strike_Event(Actor *actor, int arg);      /* ovl+0x1EA0 */
void Strike_Ovl00B0(Actor *actor);               /* ovl+0xB0 */

void Strike_Setup(Actor *actor)
{
    ModelNode *n;
    if (actor->costume == 0) {
        Strike_HandNode0 = 0x11;  Strike_HandNode1 = 0x15;  Strike_HandNode2 = 0x0F;  Strike_HandNode3 = 0x10;
        Strike_HandNode4 = 0x16;  Strike_HandNode5 = 0x18;  Strike_HandNode6 = 0x13;  Strike_HandNode7 = 0x14;
        Strike_HandNode8 = 0x17;  Strike_HandNode9 = 0x19;  Strike_HandNode10 = 0x1A; Strike_HandNode11 = 0x1B;
        Strike_HandNode12 = 0x1C; Strike_HandNode13 = 0x1D; Strike_HandNode14 = 0x29; Strike_HandNode15 = 0x2B;
    } else {
        Strike_HandNode0 = 0x10;  Strike_HandNode1 = 0x14;  Strike_HandNode2 = 0x0E;  Strike_HandNode3 = 0x0F;
        Strike_HandNode4 = 0x15;  Strike_HandNode5 = 0x17;  Strike_HandNode6 = 0x12;  Strike_HandNode7 = 0x13;
        Strike_HandNode8 = 0x16;  Strike_HandNode9 = 0x18;  Strike_HandNode10 = 0x19; Strike_HandNode11 = 0x1A;
        Strike_HandNode12 = 0x1B; Strike_HandNode13 = 0x1C; Strike_HandNode14 = 0x27; Strike_HandNode15 = 0x29;
    }
    n = actor->nodes;                            /* loaded once, before the selection bytes */
    Strike_HandSelA = 0xFF;
    Strike_HandSelB = 0xFF;
    COPY_HAND(n, Strike_HandNode4, Strike_HandNode3);
    COPY_HAND(n, Strike_HandNode8, Strike_HandNode7);
    COPY_HAND(n, Strike_HandNode5, Strike_HandNode3);
    COPY_HAND(n, Strike_HandNode9, Strike_HandNode7);
    COPY_HAND(n, Strike_HandNode10, Strike_HandNode0);
    COPY_HAND(n, Strike_HandNode11, Strike_HandNode1);
    COPY_HAND(n, Strike_HandNode12, Strike_HandNode1);
    Strike_Event(actor, 0);
    Strike_Ovl00B0(actor);
}
