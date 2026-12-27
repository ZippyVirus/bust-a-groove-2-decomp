/*
 * model_tree.c -- setting up a loaded model's node tree (Main Executable 80021D5C, 80022170, 800223D8,
 * 8002254C, 80022578). Model_LoadNode 80022290 and Mesh_Fixup 80021E24 are in model_nodes.c / mesh_draw.c.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/model_tree.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Loading a model (Actor_LoadCompanion, Actor_LoadModelPackage, ActorLoad_CompanionSelect,
 * Stage_LoadItems) runs these steps on an array of 0xB0-byte nodes:
 *   1. Model_LinkNodes: the file's link table (4 indices per node, -1 = none) becomes pointers.
 *   2. Model_LoadNode (model_nodes.c): each node's type, mesh and transform.
 *   3. ModelNode_InitMatrices: hands each node a MATRIX from a buffer, in tree order.
 *   4. Model_BuildPackets, once per display buffer: each node's GPU packets, in tree order.
 * Steps 3 and 4 walk the tree depth-first: the node, then its sibling's subtree, then its child's.
 *
 * Model_BuildPackets is written as a GNU C nested function. Retail 8002254C stores a pointer to its own
 * argument area and calls 800223D8 with that pointer in register v0, which 800223D8 never sets
 * but reads to fetch the 4th argument (the display buffer) and passes on to its recursive calls.
 * That is how GCC implements a nested function's access to its parent's variables: v0 ($2) was the
 * MIPS "static chain" register. So the original source most likely had the recursive walker nested
 * inside the wrapper.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct Node {
    u8 transform[0x18];     /* +0x00 rotation and scale (read by RotMatrixZYX) */
    s32 trans[3];           /* +0x18 translation */
    u8 pad24[4];            /* +0x24 */
    MATRIX *matrix;         /* +0x28 local matrix (ModelNode_InitMatrices) */
    u8 world[0x20];         /* +0x2C */
    u8 light[0x20];         /* +0x4C */
    u8 screen[0x20];        /* +0x6C */
    void *mesh;             /* +0x8C type 1, 3, 4: the mesh; type 2: the Node that owns the mesh */
    struct Node *parent;    /* +0x90 */
    struct Node *sibling;   /* +0x94 */
    struct Node *child;     /* +0x98 */
    struct Node *next_root; /* +0x9C */
    u32 type;               /* +0xA0 */
    u32 packet_bytes;       /* +0xA4 size of this node's packets (0: none) */
    u8 *packets[2];         /* +0xA8 per display buffer */
} Node;                     /* 0xB0 bytes */

void RotMatrixZYX(Node *node, MATRIX *m);                     /* 8001EEF8 */
u8  *Mesh_BuildPackets(void *mesh, void *texture, u8 *p);     /* 8001FF34 (name ours; mesh_prims.c's builder) */
void SystemError(int c, int code);                            /* 8004B64C */
void SetPolyF3(void *p);                                      /* 8004ADCC */
void SetPolyF4(void *p);                                      /* 8004AE4C */
void SetSemiTrans(void *p, int on);                           /* 8004AD9C */

#define FLAT_GREY 0x00303030               /* r = g = b = 48, code byte 0 until SetPolyF3/F4 */

/* ------------------------------------------------------------------------ */
/* 80022170  Model_LinkNodes                             Confirmed           */
/* file: {count, then per node: parent, sibling, child, next_root} as
 * indices into `nodes` (negative = none). Returns the word after the table. */
static Node *node_at(Node *nodes, s32 index)
{
    return index < 0 ? 0 : &nodes[index];
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 72 words, 124 bytes shorter. */
s32 *Model_LinkNodes(s32 *file, Node *nodes)
{
    s32 count = *file++;
    s32 k;

    for (k = 0; k < count; k++) {
        nodes[k].parent = *file < 0 ? 0 : &nodes[*file];
        file++;
        nodes[k].sibling = *file < 0 ? 0 : &nodes[*file];
        file++;
        nodes[k].child = *file < 0 ? 0 : &nodes[*file];
        file++;
        nodes[k].next_root = *file < 0 ? 0 : &nodes[*file];
        file++;
    }
    return file;
}

/* ------------------------------------------------------------------------ */
/* 80022578  ModelNode_InitMatrices                      Confirmed           */
/* Gives every node of the subtree the next MATRIX of the buffer m, sets its
 * rotation from the node and its translation; returns the next free MATRIX. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 35 words, 4 bytes longer. */
MATRIX *ModelNode_InitMatrices(Node *node, MATRIX *m)
{
    if (node != 0) {
        node->matrix = m;
        RotMatrixZYX(node, m);
        node->matrix->t[0] = node->trans[0];
        node->matrix->t[1] = node->trans[1];
        node->matrix->t[2] = node->trans[2];
        m = ModelNode_InitMatrices(node->sibling, m + 1);
        m = ModelNode_InitMatrices(node->child, m);
    }
    return m;
}

/* ------------------------------------------------------------------------ */
/* 80021D5C  FlatMesh_BuildPrims                         Confirmed           */
/* Type-4 node meshes: per face one flat semi-transparent grey polygon
 * (count of triangles at +0x14, of quads at +0x16); returns the next byte.  */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 20 of 52 words, 8 bytes longer. */
u8 *FlatMesh_BuildPrims(u8 *mesh, u8 *p)
{
    s32 i;

    for (i = 0; i < *(s16 *)(mesh + 0x14); i++)  {
        *(u32 *)(p + 4) = FLAT_GREY;
        SetPolyF3(p);
        SetSemiTrans(p, 1);
        p += 0x14;
    }
    for (i = 0; i < *(s16 *)(mesh + 0x16); i++)  {
        *(u32 *)(p + 4) = FLAT_GREY;
        SetPolyF4(p);
        SetSemiTrans(p, 1);
        p += 0x18;
    }
    return p;
}

/* ------------------------------------------------------------------------ */
/* 8002254C  Model_BuildPackets  (with its nested walker 800223D8)  Confirmed */
/* Builds the packets of every node of the tree for one display buffer and
 * returns the next free byte. Per node type (jump table 80010398):
 *   0, 3  none (packet_bytes 0)      1  its own mesh      2  the mesh of the node it points at
 *   4     flat grey polygons         5+ SystemError('H', 0x3A2), then carries on with the children   */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 11 words, same size. */
u8 *Model_BuildPackets(Node *root, void *texture, u8 *cursor, int buffer)
{
    u8 *build(Node *node, void *texture, u8 *cursor)       /* 800223D8 */
    {
        if (node == 0)
            return cursor;
        switch (node->type) {
        case 0:
        case 3:
            node->packet_bytes = 0;
            break;
        case 1:
            node->packets[buffer] = cursor;
            node->packet_bytes = (u32)cursor;
            cursor = Mesh_BuildPackets(node->mesh, texture, cursor);
            node->packet_bytes = (u32)cursor - node->packet_bytes;
            break;
        case 2:
            node->packets[buffer] = cursor;
            node->packet_bytes = (u32)cursor;
            cursor = Mesh_BuildPackets(((Node *)node->mesh)->mesh, texture, cursor);
            node->packet_bytes = (u32)cursor - node->packet_bytes;
            break;
        case 4:
            node->packets[buffer] = cursor;
            node->packet_bytes = (u32)cursor;
            cursor = FlatMesh_BuildPrims(node->mesh, cursor);
            node->packet_bytes = (u32)cursor - node->packet_bytes;
            break;
        default:
            SystemError('H', 0x3A2);
            break;
        }
        cursor = build(node->sibling, texture, cursor);
        return build(node->child, texture, cursor);
    }
    return build(root, texture, cursor);
}
