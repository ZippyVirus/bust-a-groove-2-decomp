/* Kelly's overlay Setup (CharOverlay_Setup[side][4], ovl+0x4E1C; P1 801D132C, P2 801D8980), USA BAG2. DECOMPILED
 * 2026-11-27 from the retail bytes (every instruction of 801D132C..801D19FF; the P1 and P2 copies, costume 1 and 2,
 * are the same code relocated). Run by the executable on every overlay load and RETRY (Match_ReplayReset). What it
 * does (Confirmed by the proof; names Likely): fills the overlay's 20-byte node index map for the actor's costume
 * (+6: 0 is one model layout, any other value the second; the two maps differ by an offset of 4 or 1 for most
 * entries), then, through that map, copies the shape of node map[1] into map[2], map[3], map[8] and map[9], and of
 * map[5] into map[6] and map[7]; then the overlay's own init: pose event 0, prop state reset (-1), vector reset,
 * flag reset. The other map entries are read by the overlay's other routines (the hair spring / pose code, not
 * traced). QUIRK kept: every copy re-reads both map bytes from the overlay (the C does too: they are separate
 * statements). */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodeShape;   /* +0x00: the 40 bytes Model_LoadNode 80022350 copies from the model file */
typedef struct Node {                        /* 0xB0 bytes (Actor +0x28 node list) */
    NodeShape shape;                         /* +0x00 */
    u32 word28;                              /* +0x28 (not loaded by Model_LoadNode; copied with the shape here) */
    u8 opaque2C[0x84];
} Node;

typedef struct Actor {
    u8 opaque00[6];
    u8 costume;                              /* +0x06 (template_branches.c) */
    u8 opaque07[0x21];
    Node *nodes;                             /* +0x28 */
} Actor;

/* Retail order: the +0x28 word first, then the 40-byte shape (an inline 16-byte block move plus an 8-byte tail). */
#define NODE_COPY(n, dst, src) do { (n)[dst].word28 = (n)[src].word28; (n)[dst].shape = (n)[src].shape; } while (0)

extern u8 Kelly_NodeMap[20];                 /* ovl+0x6276: node indices for the loaded costume's model */
void Kelly_Event(Actor *actor, int event);   /* ovl+0x3FE4: switch on the event (0, 5, 0x6A, ...) */
void Kelly_PropState(Actor *actor, int cmd);     /* ovl+0x4A98: -1 resets, 1 / 2 start */
void Kelly_ResetVectors(void);                   /* ovl+0x284: clears a block of halfword vectors */
void Kelly_ResetFlag(Actor *actor);              /* ovl+0x27F8: clears one state byte when a test passes (a0 passed) */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 437 words, 220 bytes shorter. */
void Kelly_Setup(Actor *actor)
{
    u8 *m = Kelly_NodeMap;
    Node *n;

    if (actor->costume == 0) {
        m[0] = 0x16; m[1] = 0x17; m[2] = 0x1B; m[3] = 0x1D; m[4] = 0x19;
        m[5] = 0x1A; m[6] = 0x1C; m[7] = 0x1E; m[8] = 0x1F; m[9] = 0x20;
        m[10] = 0x0E; m[11] = 0x08; m[12] = 0x01; m[13] = 0x00; m[14] = 0x0F;
        m[15] = 0x10; m[16] = 0x11; m[17] = 0x21; m[18] = 0x2E; m[19] = 0x30;
    } else {
        m[0] = 0x12; m[1] = 0x13; m[2] = 0x17; m[3] = 0x19; m[4] = 0x15;
        m[5] = 0x16; m[6] = 0x18; m[7] = 0x1A; m[8] = 0x1B; m[9] = 0x1C;
        m[10] = 0x0D; m[11] = 0x08; m[12] = 0x01; m[13] = 0x00; m[14] = 0x0E;
        m[15] = 0x0F; m[16] = 0x10; m[17] = 0x1D; m[18] = 0x2A; m[19] = 0x2C;
    }
    n = actor->nodes;                        /* loaded once, after the map stores */
    NODE_COPY(n, m[2], m[1]);
    NODE_COPY(n, m[6], m[5]);
    NODE_COPY(n, m[3], m[1]);
    NODE_COPY(n, m[7], m[5]);
    NODE_COPY(n, m[8], m[1]);
    NODE_COPY(n, m[9], m[1]);
    Kelly_Event(actor, 0);
    Kelly_PropState(actor, -1);
    Kelly_ResetVectors();
    Kelly_ResetFlag(actor);
}
