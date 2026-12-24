/* Capoeira's overlay Setup (CharOverlay_Setup[side][10], ovl+0x2BBC; P1 801CF0CC, P2 801D6720), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes (every instruction of 801CF0CC..801CF26F; the P1 and P2 copies,
 * costume 1 and 2, are the same code relocated). Run by the executable on every overlay load and RETRY
 * (Match_ReplayReset). What it does (Confirmed by the proof; names Likely): sets actor bytes +0, +1, +2 to 1 (+0 =
 * active); nodes 19 and 21 become copies of node 15's shape, nodes 20 and 22 copies of node 18's; then the
 * overlay's own init: pose event 0, vector reset, flag reset. */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodeShape;   /* +0x00: the 40 bytes Model_LoadNode 80022350 copies from the model file */
typedef struct Node {                        /* 0xB0 bytes (Actor +0x28 node list) */
    NodeShape shape;                         /* +0x00 */
    u32 word28;                              /* +0x28 (not loaded by Model_LoadNode; copied with the shape here) */
    u8 opaque2C[0x84];
} Node;

typedef struct Actor {
    u8 active;                               /* +0x00 nonzero = drawn / updated */
    u8 flag01;                               /* +0x01 (use not traced) */
    u8 flag02;                               /* +0x02 (use not traced) */
    u8 opaque03[0x25];
    Node *nodes;                             /* +0x28 */
} Actor;

/* Retail order: the +0x28 word first, then the 40-byte shape (an inline 16-byte block move plus an 8-byte tail). */
#define NODE_COPY(n, dst, src) do { (n)[dst].word28 = (n)[src].word28; (n)[dst].shape = (n)[src].shape; } while (0)

void Capoeira_Event(Actor *actor, int event);  /* ovl+0x294C: switch on the event (0, 2, 5, ...) */
void Capoeira_ResetVectors(void);                  /* ovl+0x104: clears a block of words and halfwords */
void Capoeira_ResetFlag(Actor *actor);             /* ovl+0x25CC: clears one state byte (a0 passed, unused there) */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 105 words, 4 bytes shorter. */
void Capoeira_Setup(Actor *actor)
{
    Node *n;

    n = actor->nodes;                        /* loaded before the byte stores; not reloaded */
    actor->active = 1;
    actor->flag01 = 1;
    actor->flag02 = 1;
    NODE_COPY(n, 19, 15);
    NODE_COPY(n, 20, 18);
    NODE_COPY(n, 21, 15);
    NODE_COPY(n, 22, 18);
    Capoeira_Event(actor, 0);
    Capoeira_ResetVectors();
    Capoeira_ResetFlag(actor);
}
