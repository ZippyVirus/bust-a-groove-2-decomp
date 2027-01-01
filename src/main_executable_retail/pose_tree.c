/*
 * pose_tree.c -- actor and stage model trees, parent to child (Main Executable 80012E7C..800135AB, 8002BB14).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/pose_tree.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Every node of a model (0xB0 bytes, layout in model_tree.c) owns four matrices:
 *   +0x28 -> local   its own rotation and translation (ModelNode_InitMatrices, then the animation)
 *   +0x2C    world   parent world x local, then scaled
 *   +0x4C    light   g_LightSource x world (before scaling)
 *   +0x6C    screen  g_CameraView x world (what the GTE draws with)
 * and a scale (s32 x, y, z at +0x08, +0x0C, +0x10; 4096 = 1.0).
 *
 * ModelTree_ComposeWorld walks the tree depth-first and builds all of them from the local matrices.
 * Scale is handled apart from rotation: each child receives its parent's world matrix BEFORE the
 * parent's scale is applied, plus the accumulated scale vector. A scaled parent therefore moves its
 * children (their translations are multiplied by the scale) without skewing them.
 * ModelTree_FinishWorld does the same from world matrices that are already set (no local step).
 * Object_BuildMatrices takes the stage path: local matrices stay untouched.
 * ModelTree_ScaleY squashes or stretches a whole tree vertically about the floor (y = 0).
 * Callers: Actor_PoseAndDraw 8002C0EC (and the generic pose 80012F84).
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct Node {
    u8 rot[8];              /* +0x00 */
    s32 scale[3];           /* +0x08 4096 = 1.0 */
    u8 pad14[4];            /* +0x14 */
    s32 trans[3];           /* +0x18 */
    u8 pad24[4];            /* +0x24 */
    MATRIX *local;          /* +0x28 */
    MATRIX world;           /* +0x2C */
    MATRIX light;           /* +0x4C */
    MATRIX screen;          /* +0x6C */
    void *mesh;             /* +0x8C */
    struct Node *parent;    /* +0x90 */
    struct Node *sibling;   /* +0x94 */
    struct Node *child;     /* +0x98 */
    u8 rest[0x14];          /* +0x9C .. +0xAF (model_tree.c) */
} Node;

extern MATRIX  g_CameraView;            /* 8005E4D0 */
extern MATRIX *g_LightSource;           /* 80060CB8 */

void    Copy32Bytes(void *dst, const void *src);                /* 8001F0C8 */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004561C  m2 = m0 x m1 (rotation only) */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C  m2 = m0 x m1 with translation */
void    Matrix_ScaleByVector(MATRIX *m, s32 *scale);            /* 8001337C */

/* the scale a node passes to its children: parent scale x own scale (4096 = 1.0) */
#define child_scale(out, parent, node) \
    out[0] = (parent[0] * node->scale[0]) >> 12; \
    out[1] = (parent[1] * node->scale[1]) >> 12; \
    out[2] = (parent[2] * node->scale[2]) >> 12

/* ------------------------------------------------------------------------ */
/* 80013208  ModelTree_ComposeWorld                      Confirmed           */
void ModelTree_ComposeWorld(Node *node, MATRIX *parent_world, s32 *parent_scale)
{
    s32 scale[3];
    MATRIX world;                       /* unscaled, handed to the children */

    if (node == 0)
        return;
    child_scale(scale, parent_scale, node);
    node->local->t[0] = (node->trans[0] * parent_scale[0]) >> 12;
    node->local->t[1] = (node->trans[1] * parent_scale[1]) >> 12;
    node->local->t[2] = (node->trans[2] * parent_scale[2]) >> 12;
    CompMatrix(parent_world, node->local, &world);
    Copy32Bytes(&node->world, &world);
    MulMatrix0(g_LightSource, &world, &node->light);
    Matrix_ScaleByVector(&node->world, scale);
    CompMatrix(&g_CameraView, &node->world, &node->screen);
    ModelTree_ComposeWorld(node->sibling, parent_world, parent_scale);
    ModelTree_ComposeWorld(node->child, &world, scale);
}

/* ------------------------------------------------------------------------ */
/* 80012F84  ModelTree_ComposeRoot                       Confirmed           */
/* The root node of a pose (Actor_PoseAndDraw: root = actor +0x7AC, blend =
 * actor +0x1546, pos = actor +0x810). With blend < 4096 the root matrix and
 * the actor position move only blend/4096 of the way to the new pose each
 * call, which smooths a jump between two clips; 4096 takes the new pose.
 * The local translation is scaled with >> 7 here (>> 12 below the root).    */
void LoadAverage12(s32 *v0, s32 *v1, s32 p0, s32 p1, s32 *out);              /* 800479DC  out = (v0 p0 + v1 p1) >> 12 */
void Pose_BlendMatrix(MATRIX *a, MATRIX *b, MATRIX *out, s32 t, s32 count);  /* 80012140 (pose_blend.c) */

void ModelTree_ComposeRoot(Node *node, MATRIX *parent_world, s32 *parent_scale, MATRIX *root, s32 blend,
                           s32 *pos)
{
    s32 scale[3];
    MATRIX world;
    s32 target[3];

    child_scale(scale, parent_scale, node);
    node->local->t[0] = (node->local->t[0] * parent_scale[0]) >> 7;
    node->local->t[1] = (node->local->t[1] * parent_scale[1]) >> 7;
    node->local->t[2] = (node->local->t[2] * parent_scale[2]) >> 7;
    if (blend < 0x1000) {
        target[0] = parent_world->t[0] + node->local->t[0];
        target[1] = parent_world->t[1] + node->local->t[1];
        target[2] = parent_world->t[2] + node->local->t[2];
        LoadAverage12(target, pos, blend, 0x1000 - blend, pos);
    } else {
        pos[0] = parent_world->t[0] + node->local->t[0];
        pos[1] = parent_world->t[1] + node->local->t[1];
        pos[2] = parent_world->t[2] + node->local->t[2];
    }
    CompMatrix(parent_world, node->local, &world);
    if (blend < 0x1000) {
        Pose_BlendMatrix(&world, root, root, blend, 1);
        LoadAverage12(world.t, root->t, blend, 0x1000 - blend, root->t);
    } else {
        Copy32Bytes(root, &world);
    }
    Copy32Bytes(&node->world, root);
    MulMatrix0(g_LightSource, root, &node->light);
    Matrix_ScaleByVector(&node->world, scale);
    CompMatrix(&g_CameraView, &node->world, &node->screen);
    ModelTree_ComposeWorld(node->sibling, parent_world, parent_scale);
    ModelTree_ComposeWorld(node->child, root, scale);
}

/* ------------------------------------------------------------------------ */
/* 80012E7C  ModelTree_FinishWorld                       Confirmed           */
/* As above for world matrices that are already in place. parent_world is
 * not read here; it is only passed on to the siblings.                     */
void ModelTree_FinishWorld(Node *node, MATRIX *parent_world, s32 *parent_scale)
{
    s32 scale[3];
    MATRIX world;

    if (node == 0)
        return;
    child_scale(scale, parent_scale, node);
    Copy32Bytes(&world, &node->world);
    MulMatrix0(g_LightSource, &world, &node->light);
    Matrix_ScaleByVector(&node->world, scale);
    CompMatrix(&g_CameraView, &node->world, &node->screen);
    ModelTree_FinishWorld(node->sibling, parent_world, parent_scale);
    ModelTree_FinishWorld(node->child, &world, scale);
}

/* ------------------------------------------------------------------------ */
/* 8002BB14  ModelTree_ScaleY                            Confirmed           */
/* Multiplies row 1 of every world matrix and its y translation by k / 4096.
 * Row 1 produces the output y, so the whole model is squashed toward y = 0.
 * Quirk: the shift is logical (srl), so a negative y translation becomes a
 * large positive one; the matrix entries keep their low 16 bits either way. */
void ModelTree_ScaleY(Node *node, s32 k)
{
    if (node == 0)
        return;
    node->world.m[1][0] = (u32)(node->world.m[1][0] * k) >> 12;
    node->world.m[1][1] = (u32)(node->world.m[1][1] * k) >> 12;
    node->world.m[1][2] = (u32)(node->world.m[1][2] * k) >> 12;
    node->world.t[1]    = (u32)(node->world.t[1] * k) >> 12;
    ModelTree_ScaleY(node->sibling, k);
    ModelTree_ScaleY(node->child, k);
}

/* 80013430 Object_BuildMatrices: the stage path leaves the local matrix
 * untouched and scales its translation in the node's world copy. */
void Object_BuildMatrices(Node *node, MATRIX *parent_world, s32 *parent_scale)
{
    s32 scale[3];
    MATRIX world;

    if (node == 0)
        return;
    child_scale(scale, parent_scale, node);
    Copy32Bytes(&node->world, node->local);
    node->world.t[0] = (node->local->t[0] * parent_scale[0]) >> 12;
    node->world.t[1] = (node->local->t[1] * parent_scale[1]) >> 12;
    node->world.t[2] = (node->local->t[2] * parent_scale[2]) >> 12;
    CompMatrix(parent_world, &node->world, &world);
    Copy32Bytes(&node->world, &world);
    MulMatrix0(g_LightSource, &world, &node->light);
    Matrix_ScaleByVector(&node->world, scale);
    CompMatrix(&g_CameraView, &node->world, &node->screen);
    Object_BuildMatrices(node->sibling, parent_world, parent_scale);
    Object_BuildMatrices(node->child, &world, scale);
}

/* ------------------------------------------------------------------------ */
/* The pose-only walk: world matrices alone, for a pose that is sampled but not drawn (Actor_PoseAndDraw 8002C0EC). */
extern u8 g_PoseNodeCount;              /* 8005E330 nodes walked below the root */

void Pose_NodeTree(Node *node, MATRIX *parent_world, s32 *parent_scale);

/* 80012AE0  Pose_RootTree                               Confirmed           */
/* ModelTree_ComposeRoot without the light and screen matrices. Starts the node count at 0. */
void Pose_RootTree(Node *node, MATRIX *parent_world, s32 *parent_scale, MATRIX *root, s32 blend, s32 *pos)
{
    s32 scale[3];
    MATRIX world;
    s32 target[3];

    g_PoseNodeCount = 0;
    child_scale(scale, parent_scale, node);
    node->local->t[0] = (node->local->t[0] * parent_scale[0]) >> 7;
    node->local->t[1] = (node->local->t[1] * parent_scale[1]) >> 7;
    node->local->t[2] = (node->local->t[2] * parent_scale[2]) >> 7;
    if (blend < 0x1000) {
        target[0] = parent_world->t[0] + node->local->t[0];
        target[1] = parent_world->t[1] + node->local->t[1];
        target[2] = parent_world->t[2] + node->local->t[2];
        LoadAverage12(target, pos, blend, 0x1000 - blend, pos);
    } else {
        pos[0] = parent_world->t[0] + node->local->t[0];
        pos[1] = parent_world->t[1] + node->local->t[1];
        pos[2] = parent_world->t[2] + node->local->t[2];
    }
    CompMatrix(parent_world, node->local, &world);
    if (blend < 0x1000) {
        Pose_BlendMatrix(&world, root, root, blend, 1);
        LoadAverage12(world.t, root->t, blend, 0x1000 - blend, root->t);
    } else {
        Copy32Bytes(root, &world);
    }
    Copy32Bytes(&node->world, root);
    Pose_NodeTree(node->sibling, parent_world, parent_scale);
    Pose_NodeTree(node->child, root, scale);
}

/* 80012D34  Pose_NodeTree                               Confirmed           */
/* ModelTree_ComposeWorld without the light and screen matrices; the world matrix stays unscaled. Counts its nodes. */
void Pose_NodeTree(Node *node, MATRIX *parent_world, s32 *parent_scale)
{
    s32 scale[3];
    MATRIX world;

    if (node == 0)
        return;
    g_PoseNodeCount++;
    child_scale(scale, parent_scale, node);
    node->local->t[0] = (node->trans[0] * parent_scale[0]) >> 12;
    node->local->t[1] = (node->trans[1] * parent_scale[1]) >> 12;
    node->local->t[2] = (node->trans[2] * parent_scale[2]) >> 12;
    CompMatrix(parent_world, node->local, &world);
    Copy32Bytes(&node->world, &world);
    Pose_NodeTree(node->sibling, parent_world, parent_scale);
    Pose_NodeTree(node->child, &world, scale);
}
