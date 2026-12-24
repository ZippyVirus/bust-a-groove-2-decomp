/* Michael Doi's overlay Setup (CharOverlay_Setup[side][15], ovl+0x2154; P1 801CE664, P2 801D5CB8), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes (every instruction of 801CE664..801CE7FF; the P1 and P2 copies,
 * costume 1 and 2, are the same code relocated). Run by the executable on every overlay load and RETRY
 * (Match_ReplayReset). What it does (Confirmed by the proof; names Likely): nodes 22 and 24 become copies of node
 * 18's shape, nodes 23 and 25 copies of node 21's; then the overlay's own init: pose event 0, prop state reset
 * (-1), vector reset. */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodeShape;   /* +0x00: the 40 bytes Model_LoadNode 80022350 copies from the model file */
typedef struct Node {                        /* 0xB0 bytes (Actor +0x28 node list) */
    NodeShape shape;                         /* +0x00 */
    u32 word28;                              /* +0x28 (not loaded by Model_LoadNode; copied with the shape here) */
    u8 opaque2C[0x84];
} Node;

typedef struct Actor {
    u8 opaque00[0x28];
    Node *nodes;                             /* +0x28 */
} Actor;

/* Retail order: the +0x28 word first, then the 40-byte shape (an inline 16-byte block move plus an 8-byte tail). */
#define NODE_COPY(n, dst, src) do { (n)[dst].word28 = (n)[src].word28; (n)[dst].shape = (n)[src].shape; } while (0)

void Doi_Event(Actor *actor, int event);     /* ovl+0x1A8C: switch on the event (0, 3, 0x65, ...) */
void Doi_PropState(Actor *actor, int cmd);       /* ovl+0x1F34: -1 clears its state bytes, 1 starts */
void Doi_ResetVectors(void);                     /* ovl+0xE8: clears a block of halfword vectors */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 103 words, 4 bytes shorter. */
void MichaelDoi_Setup(Actor *actor)
{
    Node *n;

    n = actor->nodes;                        /* loaded once */
    NODE_COPY(n, 22, 18);
    NODE_COPY(n, 23, 21);
    NODE_COPY(n, 24, 18);
    NODE_COPY(n, 25, 21);
    Doi_Event(actor, 0);
    Doi_PropState(actor, -1);
    Doi_ResetVectors();
}
