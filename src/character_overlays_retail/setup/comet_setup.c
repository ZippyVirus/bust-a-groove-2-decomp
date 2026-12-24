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

extern u8 Comet_NodeMap[13];                    /* ovl+0x60BD (BSS) */
void Comet_Event(Actor *actor, int flag);    /* ovl+0x3D50 (shape as Columbo_Event) */
void Comet_InitProps(Actor *actor, int which);  /* ovl+0x47EC (calls ovl+0x3D50 twice) */
void Comet_InitA4(Actor *actor);                /* ovl+0xA4 */

#define COPY_POSE(n, d, s) do { (n)[d].pose_28 = (n)[s].pose_28; (n)[d].pose = (n)[s].pose; } while (0)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 491 words, 160 bytes shorter. */
void Comet_Setup(Actor *actor)
{
    u8 *m = Comet_NodeMap;
    ModelNode *n;
    if (actor->layout == 0) {
        m[0] = 0x10; m[1] = 0x11; m[2] = 0x15; m[3] = 0x16; m[4] = 0x13; m[5] = 0x14; m[6] = 0x17;
        m[7] = 0x18; m[8] = 0x1A; m[9] = 0x19; m[10] = 0x1B; m[11] = 0x26; m[12] = 0x28;
    } else {
        m[0] = 0x10; m[1] = 0x12; m[2] = 0x19; m[3] = 0x1A; m[4] = 0x15; m[5] = 0x17; m[6] = 0x1B;
        m[7] = 0x1C; m[8] = 0x1E; m[9] = 0x1D; m[10] = 0x1F; m[11] = 0x2A; m[12] = 0x2C;
    }
    n = actor->nodes;
    COPY_POSE(n, m[2], m[1]);
    COPY_POSE(n, m[6], m[5]);
    COPY_POSE(n, m[3], m[1]);
    COPY_POSE(n, m[7], m[5]);
    COPY_POSE(n, m[8], m[1]);
    COPY_POSE(n, m[9], m[5]);
    n[m[2]].link_94 = n[m[1]].link_94;
    n[m[3]].link_94 = n[m[1]].link_94;
    n[m[8]].link_94 = n[m[1]].link_94;
    n[m[6]].link_94 = n[m[5]].link_94;
    n[m[7]].link_94 = n[m[5]].link_94;
    n[m[9]].link_94 = n[m[5]].link_94;
    Comet_Event(actor, 0);
    Comet_InitProps(actor, -1);
    Comet_InitA4(actor);
}
