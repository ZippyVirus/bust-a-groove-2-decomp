/* Pander's overlay Setup (CharOverlay_Setup[side][6], ovl+0x3604; P1 801CFB14, P2 801D7168), USA BAG2. DECOMPILED
 * 2026-11-26 from the retail bytes, every instruction (42 words; P1 and P2, costume 1 and 2: the same code
 * relocated). Run by the executable on every overlay load and RETRY (Match_ReplayReset 80031E70). */

typedef struct { unsigned int w[10]; } NodeXform;  /* node +0x00: the 40-byte transform of the model file */
typedef struct ModelNode {                        /* 0xB0 bytes (animation_request.c) */
    NodeXform xf;                                 /* +0x00 */
    void *matrix;                                 /* +0x28 copied with the transform */
    unsigned char opaque2C[0x84];
} ModelNode;
typedef struct Actor {
    unsigned char opaque0[0x28];
    ModelNode *nodes;                             /* +0x28 node list */
} Actor;

void Pander_Event(Actor *actor, int arg);      /* ovl+0x3244 */
void Pander_Ovl33F0(Actor *actor, int arg);      /* ovl+0x33F0 */
void Pander_Ovl00A4(Actor *actor);               /* ovl+0xA4 (a0 = actor is set in the call's delay slot) */
void Pander_Ovl2F90(void);                       /* ovl+0x2F90 */
void Pander_Ovl1E90(Actor *actor);               /* ovl+0x1E90 */

void Pander_Setup(Actor *actor)
{
    ModelNode *n;
    n = actor->nodes;
    n[19].matrix = n[18].matrix;                 /* the word first, then the transform */
    n[19].xf = n[18].xf;
    Pander_Event(actor, 0);
    Pander_Ovl33F0(actor, -1);
    Pander_Ovl00A4(actor);
    Pander_Ovl2F90();
    Pander_Ovl1E90(actor);
}
