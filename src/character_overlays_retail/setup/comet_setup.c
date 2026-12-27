/* Comet's overlay Setup (CharOverlay_Setup[side][2], ovl+0x4B68; P1 801D1078, P2 801D86CC), USA BAG2. Run by the
 * executable on every overlay load and RETRY (Match_ReplayReset). What it does: fills the overlay's 13-byte node
 * map (ovl+0x60BD, in the copy's BSS: past the retail file's 0x60B4 bytes) with one of two sets of node indices,
 * chosen by actor byte +6 (zero / nonzero: two model layouts, Likely the costume's node set), then copies node
 * transforms inside the actor's node list: the 0x28-byte block at +0x00 and the word at +0x28 of nodes map[2],
 * map[3], map[8] from map[1] and of map[6], map[7], map[9] from map[5], then the +0x94 link word of the same six
 * nodes (from map[1] / map[5]). map[0], [4], [10..12] are written for the overlay's later code, not read here. Then
 * the overlay's own init routines. Retail quirk kept: the map is rebuilt on every call even though it is constant
 * per actor byte. */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodePose;   /* +0x00 node transform block, copied as a whole (0x28 bytes) */

typedef struct ModelNode {
    NodePose pose;                         /* +0x00 */
    u32 pose_28;                           /* +0x28 copied with the block (second member of the transform) */
    u8 opaque2C[0x68];
    u32 link_94;                           /* +0x94 node link (child / sibling: the two readable sources differ) */
    u8 opaque98[0x18];
} ModelNode;

typedef struct Actor {
    u8 opaque000[6];
    u8 layout;                             /* +0x006 node layout selector (lbu; zero / nonzero) */
    u8 opaque007[0x21];
    ModelNode *nodes;                      /* +0x028 node list */
} Actor;

extern unsigned char Comet_Node0;           /* ovl+0x60BD node numbers of the loaded layout (BSS) */
extern unsigned char Comet_Node1;           /* ovl+0x60BE */
extern unsigned char Comet_Node2;           /* ovl+0x60BF */
extern unsigned char Comet_Node3;           /* ovl+0x60C0 */
extern unsigned char Comet_Node4;           /* ovl+0x60C1 */
extern unsigned char Comet_Node5;           /* ovl+0x60C2 */
extern unsigned char Comet_Node6;           /* ovl+0x60C3 */
extern unsigned char Comet_Node7;           /* ovl+0x60C4 */
extern unsigned char Comet_Node8;           /* ovl+0x60C5 */
extern unsigned char Comet_Node9;           /* ovl+0x60C6 */
extern unsigned char Comet_Node10;          /* ovl+0x60C7 */
extern unsigned char Comet_Node11;          /* ovl+0x60C8 */
extern unsigned char Comet_Node12;          /* ovl+0x60C9 */
void Comet_Event(Actor *actor, int flag);    /* ovl+0x3D50 (shape as Columbo_Event) */
void Comet_InitProps(Actor *actor, int which);  /* ovl+0x47EC (calls ovl+0x3D50 twice) */
void Comet_InitA4(Actor *actor);                /* ovl+0xA4 */

#define COPY_POSE(n, d, s) ((n)[d].pose_28 = (n)[s].pose_28, (n)[d].pose = (n)[s].pose)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 481 of 491 words, equal size. The only difference is one swapped register pair:
 * retail holds Comet_Node3 in $t9 and Comet_Node8 in $t8. About 230 orders of the stores, copies and links did not
 * change it. */
void Comet_Setup(Actor *actor)
{
    ModelNode *n;
    if (actor->layout == 0) {
        Comet_Node0 = 0x10; Comet_Node1 = 0x11; Comet_Node2 = 0x15; Comet_Node3 = 0x16; Comet_Node4 = 0x13; Comet_Node5 = 0x14; Comet_Node6 = 0x17;
        Comet_Node7 = 0x18; Comet_Node8 = 0x1A; Comet_Node9 = 0x19; Comet_Node10 = 0x1B; Comet_Node11 = 0x26; Comet_Node12 = 0x28;
    } else {
        Comet_Node0 = 0x10; Comet_Node1 = 0x12; Comet_Node2 = 0x19; Comet_Node3 = 0x1A; Comet_Node4 = 0x15; Comet_Node5 = 0x17; Comet_Node6 = 0x1B;
        Comet_Node7 = 0x1C; Comet_Node8 = 0x1E; Comet_Node9 = 0x1D; Comet_Node10 = 0x1F; Comet_Node11 = 0x2A; Comet_Node12 = 0x2C;
    }
    n = actor->nodes;
    COPY_POSE(n, Comet_Node2, Comet_Node1);
    COPY_POSE(n, Comet_Node6, Comet_Node5);
    COPY_POSE(n, Comet_Node3, Comet_Node1);
    COPY_POSE(n, Comet_Node7, Comet_Node5);
    COPY_POSE(n, Comet_Node8, Comet_Node1);
    COPY_POSE(n, Comet_Node9, Comet_Node5);
    n[Comet_Node2].link_94 = n[Comet_Node1].link_94;
    n[Comet_Node3].link_94 = n[Comet_Node1].link_94;
    n[Comet_Node8].link_94 = n[Comet_Node1].link_94;
    n[Comet_Node6].link_94 = n[Comet_Node5].link_94;
    n[Comet_Node7].link_94 = n[Comet_Node5].link_94;
    n[Comet_Node9].link_94 = n[Comet_Node5].link_94;
    Comet_Event(actor, 0);
    Comet_InitProps(actor, -1);
    Comet_InitA4(actor);
}
