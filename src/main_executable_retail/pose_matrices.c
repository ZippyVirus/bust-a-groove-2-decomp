/*
 * pose_matrices.c -- small node-tree and joint-matrix helpers (Main Executable 800129DC, 800135AC, 80027AB0,
 * 80029F88/80029FE4).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/pose_matrices.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Joint matrices: a pose sample fills 30 MATRIX slots, one per joint. A slot with no data is marked by
 * t[0] = 0x80000000 (the most negative int, never a real position), and Pose_CopyValidMatrices copies
 * only the marked-valid slots, so joints a clip does not animate keep their previous matrix.
 *
 * Two of the tree walkers are GNU C nested functions in retail (v0 = static chain, as in
 * model_tree.c): Model_CountNodes's walker increments the parent's local counter through it, and
 * Model_ScreenMatrices receives one it never reads (its parent function is not reconstructed here).
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    u8 head[0x2C];
    MATRIX world;                       /* +0x2C */
    MATRIX light;                       /* +0x4C */
    MATRIX screen;                      /* +0x6C */
    void *mesh;                         /* +0x8C */
    struct Node *parent;                /* +0x90 */
    struct Node *sibling;               /* +0x94 */
    struct Node *child;                 /* +0x98 */
    u8 rest[0x14];
} Node;

extern MATRIX g_CameraView;             /* 8005E4D0 */

void    RotMatrixZYX(void *angles, MATRIX *m);                  /* 8001EEF8 */
void    Copy32Bytes(void *dst, const void *src);                /* 8001F0C8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */

#define POSE_JOINTS   30
#define JOINT_UNSET   ((s32)0x80000000)
#define NO_CHANNEL    0xFF

/* ------------------------------------------------------------------------ */
/* 800129DC  Pose_SampleMatrices                         Confirmed           */
/* sample: the clip-sampling state (root position s16 x3 at +0x3EC, per
 * channel angles 8 bytes each from +0x3F4, channel-present words every 12
 * bytes from +0x18C). map: 30 channel numbers, one per joint, 0xFF = none.
 * Joint 0 keeps the root position, halved; other joints get t[0] = 0.       */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 13 of 65 words, same size. */
typedef struct { s32 data[3]; } ChannelStreams;
typedef struct { u8 head[0x180]; ChannelStreams streams[51]; } PoseSample;
void Pose_SampleMatrices(u8 *sample, MATRIX *out, const u8 *map)
{
        u32 i;

    out->t[0] = *(s16 *)(sample + 0x3EC) >> 1;
    out->t[1] = *(s16 *)(sample + 0x3EE) >> 1;
    out->t[2] = *(s16 *)(sample + 0x3F0) >> 1;
    for (i = 0; i < POSE_JOINTS; i++, out++) {
        if (map[i] != NO_CHANNEL && ((PoseSample *)sample)->streams[map[i] + 1].data[0] != 0) {
            RotMatrixZYX(sample + (map[i] * 8 + 0x3F4), out);
            if (i != 0)
                out->t[0] = 0;
        } else {
            out->t[0] = JOINT_UNSET;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 800135AC  Pose_CopyValidMatrices                      Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 17 of 28 words, same size. */
void Pose_CopyValidMatrices(MATRIX *src, MATRIX *dst)
{
    u32 i;

    for (i = 0; i < POSE_JOINTS; i++)
        if (src[i].t[0] != JOINT_UNSET)
            Copy32Bytes(&dst[i], &src[i]);
}

/* ------------------------------------------------------------------------ */
/* 80027AB0  Model_ScreenMatrices                        Confirmed           */
/* screen = camera x world for every node of the subtree (after the camera
 * moved). Retail: a nested function; its static chain (v0) is unused.        */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 24 words, 16 bytes shorter. */
void Model_ScreenMatrices(Node *node)
{
    if (node == 0)
        return;
    CompMatrix(&g_CameraView, &node->world, &node->screen);
    Model_ScreenMatrices(node->sibling);
    Model_ScreenMatrices(node->child);
}

/* ------------------------------------------------------------------------ */
/* 80029FE4  Model_CountNodes  (nested walker 80029F88)  Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 9 of 10 words, same size. */
s32 Model_CountNodes(Node *root)
{
    s32 count = 0;
    void walk(Node *node)               /* 80029F88 */
    {
        if (node == 0)
            return;
        count++;
        walk(node->sibling);
        walk(node->child);
    }
    walk(root);
    return count;
}
