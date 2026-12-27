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
#define NODE_COPY(n, dst, src) ((n)[dst].word28 = (n)[src].word28, (n)[dst].shape = (n)[src].shape)

extern unsigned char Kelly_Node0;           /* ovl+0x6276: node indices for the loaded costume's model */
extern unsigned char Kelly_Node1;           /* ovl+0x6277 */
extern unsigned char Kelly_Node2;           /* ovl+0x6278 */
extern unsigned char Kelly_Node3;           /* ovl+0x6279 */
extern unsigned char Kelly_Node4;           /* ovl+0x627A */
extern unsigned char Kelly_Node5;           /* ovl+0x627B */
extern unsigned char Kelly_Node6;           /* ovl+0x627C */
extern unsigned char Kelly_Node7;           /* ovl+0x627D */
extern unsigned char Kelly_Node8;           /* ovl+0x627E */
extern unsigned char Kelly_Node9;           /* ovl+0x627F */
extern unsigned char Kelly_Node10;          /* ovl+0x6280 */
extern unsigned char Kelly_Node11;          /* ovl+0x6281 */
extern unsigned char Kelly_Node12;          /* ovl+0x6282 */
extern unsigned char Kelly_Node13;          /* ovl+0x6283 */
extern unsigned char Kelly_Node14;          /* ovl+0x6284 */
extern unsigned char Kelly_Node15;          /* ovl+0x6285 */
extern unsigned char Kelly_Node16;          /* ovl+0x6286 */
extern unsigned char Kelly_Node17;          /* ovl+0x6287 */
extern unsigned char Kelly_Node18;          /* ovl+0x6288 */
extern unsigned char Kelly_Node19;          /* ovl+0x6289 */
void Kelly_Event(Actor *actor, int event);   /* ovl+0x3FE4: switch on the event (0, 5, 0x6A, ...) */
void Kelly_PropState(Actor *actor, int cmd);     /* ovl+0x4A98: -1 resets, 1 / 2 start */
void Kelly_ResetVectors(void);                   /* ovl+0x284: clears a block of halfword vectors */
void Kelly_ResetFlag(Actor *actor);              /* ovl+0x27F8: clears one state byte when a test passes (a0 passed) */

void Kelly_Setup(Actor *actor)
{
    Node *n;

    if (actor->costume == 0) {
        Kelly_Node0 = 0x16; Kelly_Node1 = 0x17; Kelly_Node2 = 0x1B; Kelly_Node3 = 0x1D; Kelly_Node4 = 0x19;
        Kelly_Node5 = 0x1A; Kelly_Node6 = 0x1C; Kelly_Node7 = 0x1E; Kelly_Node8 = 0x1F; Kelly_Node9 = 0x20;
        Kelly_Node10 = 0x0E; Kelly_Node11 = 0x08; Kelly_Node12 = 0x01; Kelly_Node13 = 0x00; Kelly_Node14 = 0x0F;
        Kelly_Node15 = 0x10; Kelly_Node16 = 0x11; Kelly_Node17 = 0x21; Kelly_Node18 = 0x2E; Kelly_Node19 = 0x30;
    } else {
        Kelly_Node0 = 0x12; Kelly_Node1 = 0x13; Kelly_Node2 = 0x17; Kelly_Node3 = 0x19; Kelly_Node4 = 0x15;
        Kelly_Node5 = 0x16; Kelly_Node6 = 0x18; Kelly_Node7 = 0x1A; Kelly_Node8 = 0x1B; Kelly_Node9 = 0x1C;
        Kelly_Node10 = 0x0D; Kelly_Node11 = 0x08; Kelly_Node12 = 0x01; Kelly_Node13 = 0x00; Kelly_Node14 = 0x0E;
        Kelly_Node15 = 0x0F; Kelly_Node16 = 0x10; Kelly_Node17 = 0x1D; Kelly_Node18 = 0x2A; Kelly_Node19 = 0x2C;
    }
    n = actor->nodes;                        /* loaded once, after the map stores */
    NODE_COPY(n, Kelly_Node2, Kelly_Node1);
    NODE_COPY(n, Kelly_Node6, Kelly_Node5);
    NODE_COPY(n, Kelly_Node3, Kelly_Node1);
    NODE_COPY(n, Kelly_Node7, Kelly_Node5);
    NODE_COPY(n, Kelly_Node8, Kelly_Node1);
    NODE_COPY(n, Kelly_Node9, Kelly_Node1);
    Kelly_Event(actor, 0);
    Kelly_PropState(actor, -1);
    Kelly_ResetVectors();
    Kelly_ResetFlag(actor);
}
