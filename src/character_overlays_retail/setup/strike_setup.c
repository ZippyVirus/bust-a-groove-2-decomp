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
extern unsigned char Strike_HandSel[2];          /* ovl+0x3E18 */
extern unsigned char Strike_HandNode[16];        /* ovl+0x3E22 */

void Strike_Event(Actor *actor, int arg);      /* ovl+0x1EA0 */
void Strike_Ovl00B0(Actor *actor);               /* ovl+0xB0 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 477 words, 232 bytes shorter. */
void Strike_Setup(Actor *actor)
{
    ModelNode *n;
    if (actor->costume == 0) {
        Strike_HandNode[0] = 0x11;  Strike_HandNode[1] = 0x15;  Strike_HandNode[2] = 0x0F;  Strike_HandNode[3] = 0x10;
        Strike_HandNode[4] = 0x16;  Strike_HandNode[5] = 0x18;  Strike_HandNode[6] = 0x13;  Strike_HandNode[7] = 0x14;
        Strike_HandNode[8] = 0x17;  Strike_HandNode[9] = 0x19;  Strike_HandNode[10] = 0x1A; Strike_HandNode[11] = 0x1B;
        Strike_HandNode[12] = 0x1C; Strike_HandNode[13] = 0x1D; Strike_HandNode[14] = 0x29; Strike_HandNode[15] = 0x2B;
    } else {
        Strike_HandNode[0] = 0x10;  Strike_HandNode[1] = 0x14;  Strike_HandNode[2] = 0x0E;  Strike_HandNode[3] = 0x0F;
        Strike_HandNode[4] = 0x15;  Strike_HandNode[5] = 0x17;  Strike_HandNode[6] = 0x12;  Strike_HandNode[7] = 0x13;
        Strike_HandNode[8] = 0x16;  Strike_HandNode[9] = 0x18;  Strike_HandNode[10] = 0x19; Strike_HandNode[11] = 0x1A;
        Strike_HandNode[12] = 0x1B; Strike_HandNode[13] = 0x1C; Strike_HandNode[14] = 0x27; Strike_HandNode[15] = 0x29;
    }
    n = actor->nodes;                            /* loaded once, before the selection bytes */
    Strike_HandSel[0] = 0xFF;
    Strike_HandSel[1] = 0xFF;
    COPY_HAND(n, Strike_HandNode[4], Strike_HandNode[3]);
    COPY_HAND(n, Strike_HandNode[8], Strike_HandNode[7]);
    COPY_HAND(n, Strike_HandNode[5], Strike_HandNode[3]);
    COPY_HAND(n, Strike_HandNode[9], Strike_HandNode[7]);
    COPY_HAND(n, Strike_HandNode[10], Strike_HandNode[0]);
    COPY_HAND(n, Strike_HandNode[11], Strike_HandNode[1]);
    COPY_HAND(n, Strike_HandNode[12], Strike_HandNode[1]);
    Strike_Event(actor, 0);
    Strike_Ovl00B0(actor);
}
