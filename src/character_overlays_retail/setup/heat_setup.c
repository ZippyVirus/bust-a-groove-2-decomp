/* Heat's overlay Setup (CharOverlay_Setup[side][0], ovl+0x3C80; P1 801D0190, P2 801D77E4), USA BAG2. DECOMPILED
 * 2026-11-26 from the retail bytes, every instruction (283 words; P1 and P2, costume 1 and 2: the same code
 * relocated). Run by the executable on every overlay load and RETRY (Match_ReplayReset 80031E70). */

typedef struct { unsigned int w[10]; } NodeXform;  /* node +0x00: the 40-byte transform of the model file */
typedef struct ModelNode {                        /* 0xB0 bytes (animation_request.c) */
    NodeXform xf;                                 /* +0x00 */
    void *matrix;                                 /* +0x28 copied with the transform (Tsutomu: RotMatrix's MATRIX *) */
    unsigned char opaque2C[0x84];
} ModelNode;
typedef struct Actor {
    unsigned char opaque0[6];
    unsigned char costume;                        /* +0x06 0 = first costume, else second (lbu) */
    unsigned char opaque7[0x21];
    ModelNode *nodes;                             /* +0x28 node list */
} Actor;

/* an alternate hand sits exactly where the default hand sits: the word at +0x28 first, then the transform; both
 * node numbers are read again for the second copy (retail reloads them after the word store) */
#define COPY_HAND(n, dst, src) ((n)[dst].matrix = (n)[src].matrix, (n)[dst].xf = (n)[src].xf)

/* node numbers (BSS past the payload). Read here: [1]/[5] = default hands, [2],[3] / [6],[7] = their alternates;
 * [0], [4], [8]..[10] are only set here (used by the overlay's event code). */
extern unsigned char Heat_HandNode0;        /* ovl+0x4E49 */
extern unsigned char Heat_HandNode1;        /* ovl+0x4E4A */
extern unsigned char Heat_HandNode2;        /* ovl+0x4E4B */
extern unsigned char Heat_HandNode3;        /* ovl+0x4E4C */
extern unsigned char Heat_HandNode4;        /* ovl+0x4E4D */
extern unsigned char Heat_HandNode5;        /* ovl+0x4E4E */
extern unsigned char Heat_HandNode6;        /* ovl+0x4E4F */
extern unsigned char Heat_HandNode7;        /* ovl+0x4E50 */
extern unsigned char Heat_HandNode8;        /* ovl+0x4E51 */
extern unsigned char Heat_HandNode9;        /* ovl+0x4E52 */
extern unsigned char Heat_HandNode10;       /* ovl+0x4E53 */

void Heat_Event(Actor *actor, int arg);        /* ovl+0x2FDC writes the hand state bytes ovl+0x4E40.. */
void Heat_Ovl38FC(Actor *actor, int arg);        /* ovl+0x38FC */
void Heat_Ovl00A4(void);                         /* ovl+0xA4 (the same slot Columbo's Setup calls) */
void Heat_Ovl2778(Actor *actor);                 /* ovl+0x2778 */

void Heat_Setup(Actor *actor)
{
    ModelNode *n;
    if (actor->costume == 0) {
        Heat_HandNode0 = 0x0F; Heat_HandNode1 = 0x10; Heat_HandNode2 = 0x14; Heat_HandNode3 = 0x15;
        Heat_HandNode4 = 0x12; Heat_HandNode5 = 0x13; Heat_HandNode6 = 0x16; Heat_HandNode7 = 0x17;
        Heat_HandNode8 = 0x18; Heat_HandNode9 = 0x21; Heat_HandNode10 = 0x23;
    } else {
        Heat_HandNode0 = 0x0E; Heat_HandNode1 = 0x0F; Heat_HandNode2 = 0x13; Heat_HandNode3 = 0x14;
        Heat_HandNode4 = 0x11; Heat_HandNode5 = 0x12; Heat_HandNode6 = 0x15; Heat_HandNode7 = 0x16;
        Heat_HandNode8 = 0x17; Heat_HandNode9 = 0x20; Heat_HandNode10 = 0x22;
    }
    n = actor->nodes;                            /* loaded once */
    COPY_HAND(n, Heat_HandNode2, Heat_HandNode1);
    COPY_HAND(n, Heat_HandNode6, Heat_HandNode5);
    COPY_HAND(n, Heat_HandNode3, Heat_HandNode1);
    COPY_HAND(n, Heat_HandNode7, Heat_HandNode5);
    Heat_Event(actor, 0);
    Heat_Ovl38FC(actor, -1);
    Heat_Ovl00A4();
    Heat_Ovl2778(actor);
}
