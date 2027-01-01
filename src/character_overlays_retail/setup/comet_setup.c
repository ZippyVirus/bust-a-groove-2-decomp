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

extern unsigned char comet_joint_zero;      /* ovl+0x60BD node numbers of the loaded layout (BSS) */
extern unsigned char comet_joint_one;       /* ovl+0x60BE */
extern unsigned char comet_joint_two;       /* ovl+0x60BF */
extern unsigned char comet_joint_three;     /* ovl+0x60C0 */
extern unsigned char comet_joint_four;      /* ovl+0x60C1 */
extern unsigned char comet_joint_five;      /* ovl+0x60C2 */
extern unsigned char comet_joint_six;       /* ovl+0x60C3 */
extern unsigned char comet_joint_seven;     /* ovl+0x60C4 */
extern unsigned char comet_joint_eight;     /* ovl+0x60C5 */
extern unsigned char comet_joint_nine;      /* ovl+0x60C6 */
extern unsigned char comet_joint_ten;       /* ovl+0x60C7 */
extern unsigned char comet_joint_eleven;    /* ovl+0x60C8 */
extern unsigned char comet_joint_twelve;    /* ovl+0x60C9 */
void Comet_Event(Actor *actor, int flag);    /* ovl+0x3D50 (shape as Columbo_Event) */
void Comet_InitProps(Actor *actor, int which);  /* ovl+0x47EC (calls ovl+0x3D50 twice) */
void Comet_InitA4(Actor *actor);                /* ovl+0xA4 */

#define COPY_POSE(n, d, s) ((n)[d].pose_28 = (n)[s].pose_28, (n)[d].pose = (n)[s].pose)

/* The names of the node numbers matter: the compiler orders the addresses by a hash of them, and with others $t8 and $t9 have
 * each other's. These fit; whether they are the original's is Unknown. */
void Comet_Setup(Actor *actor)
{
    ModelNode *n;
    if (actor->layout == 0) {
        comet_joint_zero = 0x10; comet_joint_one = 0x11; comet_joint_two = 0x15; comet_joint_three = 0x16;
        comet_joint_four = 0x13; comet_joint_five = 0x14; comet_joint_six = 0x17;
        comet_joint_seven = 0x18; comet_joint_eight = 0x1A; comet_joint_nine = 0x19; comet_joint_ten = 0x1B;
        comet_joint_eleven = 0x26; comet_joint_twelve = 0x28;
    } else {
        comet_joint_zero = 0x10; comet_joint_one = 0x12; comet_joint_two = 0x19; comet_joint_three = 0x1A;
        comet_joint_four = 0x15; comet_joint_five = 0x17; comet_joint_six = 0x1B;
        comet_joint_seven = 0x1C; comet_joint_eight = 0x1E; comet_joint_nine = 0x1D; comet_joint_ten = 0x1F;
        comet_joint_eleven = 0x2A; comet_joint_twelve = 0x2C;
    }
    n = actor->nodes;
    COPY_POSE(n, comet_joint_two, comet_joint_one);
    COPY_POSE(n, comet_joint_six, comet_joint_five);
    COPY_POSE(n, comet_joint_three, comet_joint_one);
    COPY_POSE(n, comet_joint_seven, comet_joint_five);
    COPY_POSE(n, comet_joint_eight, comet_joint_one);
    COPY_POSE(n, comet_joint_nine, comet_joint_five);
    n[comet_joint_two].link_94 = n[comet_joint_one].link_94;
    n[comet_joint_three].link_94 = n[comet_joint_one].link_94;
    n[comet_joint_eight].link_94 = n[comet_joint_one].link_94;
    n[comet_joint_six].link_94 = n[comet_joint_five].link_94;
    n[comet_joint_seven].link_94 = n[comet_joint_five].link_94;
    n[comet_joint_nine].link_94 = n[comet_joint_five].link_94;
    Comet_Event(actor, 0);
    Comet_InitProps(actor, -1);
    Comet_InitA4(actor);
}
