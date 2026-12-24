/* Kitty-N's overlay Setup (CharOverlay_Setup[side][7]), USA BAG2. P1 copies: ovl+0x3984 (801CFE94); callees
 * ovl+0x2ED4, +0x3608, +0x1518. P2 copies: ovl+0x314C (801D6CB0); callees ovl+0x269C, +0x2DD0, +0xCE0. Kitty-N's P2
 * overlay is a different, smaller build (0x3FD4 bytes against P1's 0x63D4): Setup's body is the same instruction
 * for instruction, only the three call targets differ (OVL_BASE selects them below). Costumes 1 and 2 are identical
 * per side. DECOMPILED 2026-11-27 from the retail bytes. Run on every overlay load and RETRY (Match_ReplayReset).
 * What it does: copies node transforms inside the actor's node list (the 0x28-byte block at +0x00 and the word at
 * +0x28): nodes 26 and 28 from 22, nodes 27 and 29 from 25; then the overlay's own init routines. */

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

void KittyN_Event(Actor *actor, int flag);      /* ovl+0x2ED4 (P1 build) */
void KittyN_InitProps(Actor *actor, int which);    /* ovl+0x3608 (P1 build; calls the pose routine twice) */
void KittyN_Init1518(void);                        /* ovl+0x1518 (P1 build) */
void KittyN_P2_Event(Actor *actor, int flag);   /* ovl+0x269C (P2 build) */
void KittyN_P2_InitProps(Actor *actor, int which); /* ovl+0x2DD0 (P2 build) */
void KittyN_P2_Init1518(void);                     /* ovl+0xCE0 (P2 build: the P1 build's ovl+0x1518) */

#if defined(OVL_BASE) && OVL_BASE == 0x801D3B64u
#define KittyN_Event KittyN_P2_Event
#define KittyN_InitProps KittyN_P2_InitProps
#define KittyN_Init1518 KittyN_P2_Init1518
#endif

#define COPY_POSE(n, d, s) do { (n)[d].pose_28 = (n)[s].pose_28; (n)[d].pose = (n)[s].pose; } while (0)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 103 words, 4 bytes shorter. */
void KittyN_Setup(Actor *actor)
{
    ModelNode *n;
    n = actor->nodes;
    COPY_POSE(n, 26, 22);
    COPY_POSE(n, 27, 25);
    COPY_POSE(n, 28, 22);
    COPY_POSE(n, 29, 25);
    KittyN_Event(actor, 0);
    KittyN_InitProps(actor, -1);
    KittyN_Init1518();
}
