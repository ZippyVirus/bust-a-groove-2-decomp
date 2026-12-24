/* Tsutomu's overlay Setup (CharOverlay_Setup[side][3]), USA BAG2. DECOMPILED 2026-11-26 from the retail bytes,
 * every instruction (157 words). Unlike most characters, the P1 and P2 copies differ in layout: P1 has 0x408 more
 * bytes before Setup, so Setup sits at ovl+0x32BC in P1 (801CF7CC) and at ovl+0x2EB4 in P2 (801D6A18), and the
 * overlay callees move by the same amount. The code is otherwise identical (costume 1 and 2 copies alike); the
 * callee names below select the copy by OVL_BASE (the proof runner's define). Run by the executable on every
 * overlay load and RETRY (Match_ReplayReset 80031E70). RotMatrix(node, node->matrix), then a half turn about Y
 * (RotMatrixY(0x800, ...)); then runs four overlay routines. */

typedef struct { int v[4]; } Vec4;
typedef struct {                                  /* node +0x00: the 40-byte transform of the model file */
    unsigned int head[6];                         /* +0x00 (rotation first: RotMatrix reads it) */
    Vec4 v18;                                     /* +0x18 reset from 80052020 here (Likely the translation) */
} NodeXform;
typedef struct ModelNode {                        /* 0xB0 bytes (animation_request.c) */
    NodeXform xf;                                 /* +0x00 */
    void *matrix;                                 /* +0x28 copied with the transform; RotMatrix's MATRIX * here */
    unsigned char opaque2C[0x84];
} ModelNode;
typedef struct Actor {
    unsigned char opaque0[0x28];
    ModelNode *nodes;                             /* +0x28 node list */
} Actor;

#define COPY_HAND(n, dst, src) ((n)[dst].matrix = (n)[src].matrix, (n)[dst].xf = (n)[src].xf)

extern Vec4 g_Vec4_80052020;                     /* 80052020 executable data: { 0, 0, 0, 0 } in retail */
void RotMatrix(void *r, void *m);                /* 8001EEF8 the game's Rz*Ry*Rx (shorty_panel.c) */
void RotMatrixY(int r, void *m);                 /* 80046C8C PsyQ LIBGTE */

/* the same four overlay routines in both copies, 0x408 apart */
void Tsutomu_Event(Actor *actor, int arg);     /* ovl+0x2B44 (P1) */
void Tsutomu_Ovl30B4(Actor *actor, int arg);     /* ovl+0x30B4 (P1) */
void Tsutomu_Ovl2A28(int arg);                   /* ovl+0x2A28 (P1) */
void Tsutomu_Ovl04BC(void);                      /* ovl+0x4BC (P1) */
void Tsutomu_Event_P2(Actor *actor, int arg);  /* ovl+0x273C (P2) */
void Tsutomu_Ovl30B4_P2(Actor *actor, int arg);  /* ovl+0x2CAC (P2) */
void Tsutomu_Ovl2A28_P2(int arg);                /* ovl+0x2620 (P2) */
void Tsutomu_Ovl04BC_P2(void);                   /* ovl+0xB4 (P2) */
#if OVL_BASE == 0x801D3B64u
#define OVL(f) f##_P2
#else
#define OVL(f) f
#endif

void Tsutomu_Setup(Actor *actor)
{
    ModelNode *n;
    n = actor->nodes;
    COPY_HAND(n, 22, 18);
    COPY_HAND(n, 23, 21);
    n[24].xf.v18 = g_Vec4_80052020;              /* read again for node 25 (retail reloads after the stores) */
    n[25].xf.v18 = g_Vec4_80052020;
    RotMatrix(&n[24], n[24].matrix);
    RotMatrixY(0x800, n[24].matrix);
    RotMatrix(&n[25], n[25].matrix);
    RotMatrixY(0x800, n[25].matrix);
    COPY_HAND(n, 26, 18);
    COPY_HAND(n, 27, 21);
    OVL(Tsutomu_Event)(actor, 0);
    OVL(Tsutomu_Ovl30B4)(actor, -1);
    OVL(Tsutomu_Ovl2A28)(-1);
    OVL(Tsutomu_Ovl04BC)();
}
