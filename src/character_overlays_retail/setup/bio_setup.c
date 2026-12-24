/* Bi-O's overlay Setup (CharOverlay_Setup[side][9]: P1 ovl+0x30B4 = 801CF5C4, P2 ovl+0x252C = 801D6090), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes (every instruction of 801CF5C4..801CF7B7 and 801D6090..801D6283).
 * Bi-O's P2 overlay is a different, smaller build than P1 (13,480 vs 23,988 retail bytes): Setup is the same code,
 * but it sits at another offset and calls its three init routines at other offsets, so the callees are declared per
 * copy below and OVL_BASE (the runner's copy base) selects them. Costume 1 and 2 copies of each side are the same
 * bytes. Run by the executable on every overlay load and RETRY (Match_ReplayReset). What it does (Confirmed by the
 * proof; names Likely): nodes 23 and 24 become copies of node 19's shape, nodes 25, 26 and 27 copies of node 22's;
 * then the overlay's own init: pose event 0, vector reset, flag reset. */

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

/* P1 copy (801CC510) */
void BiO_Event_P1(Actor *actor, int event);  /* ovl+0x2DE0: switch on the event (0, 3, 0x386, ...) */
void BiO_ResetVectors_P1(void);                  /* ovl+0xF9C: clears a block of halfword vectors */
void BiO_ResetFlags_P1(Actor *actor);            /* ovl+0xBEC: clears two state bytes (a0 passed) */
/* P2 copy (801D3B64): the same three routines in the smaller P2 build */
void BiO_Event_P2(Actor *actor, int event);  /* ovl+0x2258 */
void BiO_ResetVectors_P2(void);                  /* ovl+0x414 */
void BiO_ResetFlags_P2(Actor *actor);            /* ovl+0x64 */

#if OVL_BASE == 0x801D3B64u
#define BiO_PoseEvent    BiO_Event_P2
#define BiO_ResetVectors BiO_ResetVectors_P2
#define BiO_ResetFlags   BiO_ResetFlags_P2
#else
#define BiO_PoseEvent    BiO_Event_P1
#define BiO_ResetVectors BiO_ResetVectors_P1
#define BiO_ResetFlags   BiO_ResetFlags_P1
#endif

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 125 words, 8 bytes shorter. */
void BiO_Setup(Actor *actor)
{
    Node *n;

    n = actor->nodes;                        /* loaded once */
    NODE_COPY(n, 23, 19);
    NODE_COPY(n, 25, 22);
    NODE_COPY(n, 24, 19);
    NODE_COPY(n, 26, 22);
    NODE_COPY(n, 27, 22);
    BiO_PoseEvent(actor, 0);
    BiO_ResetVectors();
    BiO_ResetFlags(actor);
}
