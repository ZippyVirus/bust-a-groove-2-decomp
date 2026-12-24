/* Hiro's overlay Setup (CharOverlay_Setup[side][8], ovl+0x40C0; P1 801D05D0, P2 801D7C24), USA BAG2. Run on every
 * overlay load and RETRY (Match_ReplayReset). What it does: copies node transforms inside the actor's node list
 * (the 0x28-byte block at +0x00 and the word at +0x28): nodes 19, 21, 23 from 15; nodes 20, 22, 24 from 18; node 25
 * from 12. Then the overlay's own init routines, the last two with the actor. */

typedef unsigned char u8;
typedef unsigned int u32;

typedef struct { u32 w[10]; } NodePose;   /* +0x00 node transform block, copied as a whole (0x28 bytes) */

typedef struct ModelNode {
    NodePose pose;                         /* +0x00 */
    u32 pose_28;                           /* +0x28 copied with the block */
    u8 opaque2C[0x84];
} ModelNode;

typedef struct Actor {
    u8 opaque000[0x28];
    ModelNode *nodes;                      /* +0x028 node list */
} Actor;

void Hiro_Event(Actor *actor, int flag);     /* ovl+0x3654 (shape as Columbo_Event) */
void Hiro_InitProps(Actor *actor, int which);   /* ovl+0x3D50 (calls ovl+0x3654 twice) */
void Hiro_Init10B4(Actor *actor);               /* ovl+0x10B4 */
void Hiro_Init58(Actor *actor);                 /* ovl+0x58 */

#define COPY_POSE(n, d, s) do { (n)[d].pose_28 = (n)[s].pose_28; (n)[d].pose = (n)[s].pose; } while (0)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 174 words, 8 bytes shorter. */
void Hiro_Setup(Actor *actor)
{
    ModelNode *n;
    n = actor->nodes;
    COPY_POSE(n, 19, 15);
    COPY_POSE(n, 20, 18);
    COPY_POSE(n, 21, 15);
    COPY_POSE(n, 22, 18);
    COPY_POSE(n, 23, 15);
    COPY_POSE(n, 24, 18);
    COPY_POSE(n, 25, 12);
    Hiro_Event(actor, 0);
    Hiro_InitProps(actor, -1);
    Hiro_Init10B4(actor);
    Hiro_Init58(actor);
}
