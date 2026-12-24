/* Sushi Boy's overlay Setup (CharOverlay_Setup[side][13], ovl+0x452C; P1 801D0A3C, P2 801D8090), USA BAG2.
 * DECOMPILED 2026-11-27 from the retail bytes (every instruction of 801D0A3C..801D0B3F; the P1 and P2 copies,
 * costume 1 and 2, are the same code relocated). Run by the executable on every overlay load and RETRY
 * (Match_ReplayReset). What it does (Confirmed by the proof; names Likely): node 18 becomes a copy of node 17's
 * shape and node 18's +0x98 link points at node 19; node 20 copies node 14's shape; then the overlay's own init
 * routines run in this order: pose event 0, prop state reset (-1), a state byte to 0xFF, effect init, prop
 * placement. */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodeShape;   /* +0x00: the 40 bytes Model_LoadNode 80022350 copies from the model file */
typedef struct Node {                        /* 0xB0 bytes (Actor +0x28 node list) */
    NodeShape shape;                         /* +0x00 */
    u32 word28;                              /* +0x28 (not loaded by Model_LoadNode; copied with the shape here) */
    u8 opaque2C[0x6C];
    struct Node *link98;                     /* +0x98 second tree link (model_nodes.c: child; animation_request.c:
                                                sibling; Model_LoadNode recurses it after +0x94) */
    u8 opaque9C[0x14];
} Node;

typedef struct Actor {
    u8 opaque00[0x28];
    Node *nodes;                             /* +0x28 */
} Actor;

/* Retail order: the +0x28 word first, then the 40-byte shape (an inline 16-byte block move plus an 8-byte tail). */
#define NODE_COPY(n, dst, src) do { (n)[dst].word28 = (n)[src].word28; (n)[dst].shape = (n)[src].shape; } while (0)

void Sushi_Event(Actor *actor, int event);   /* ovl+0x3E64: switch on the event (0, 1, 4, 0x65..0x67, 0xC9, ...) */
void Sushi_PropState(Actor *actor, int cmd);     /* ovl+0x4314: -1 clears its three state bytes, 1 starts */
void Sushi_InitEffects(Actor *actor);            /* ovl+0x4FC: clears the effect tables (memset 0x30 bytes) */
void Sushi_PlaceProps(Actor *actor);             /* ovl+0x4: reads node 0's world matrix (+0x2C) */
extern u8 Sushi_StateByte;                       /* ovl+0x5472: set to 0xFF here (use not traced) */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 67 words, 8 bytes longer. */
void SushiBoy_Setup(Actor *actor)
{
    Node *n;

    n = actor->nodes;                        /* loaded once */
    NODE_COPY(n, 18, 17);
    n[18].link98 = &n[19];
    NODE_COPY(n, 20, 14);
    Sushi_Event(actor, 0);
    Sushi_PropState(actor, -1);
    Sushi_StateByte = 0xFF;                /* in the delay slot of the next call */
    Sushi_InitEffects(actor);
    Sushi_PlaceProps(actor);
}
