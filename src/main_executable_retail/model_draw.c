/*
 * model_draw.c -- drawing a whole node tree (Main Executable 80029C6C, 80029D4C, 8002A00C, 8002A2AC).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/model_draw.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * Two ways to draw a model. Model_DrawTreeEntry uses matrices that are already there. Model_DrawTreeTypedEntry works them out on the way down:
 * a node turns and moves with its parent, so its matrix is the parent's times its own.
 *
 * Both put a work area of 0x15060 bytes on the stack: the seam vertices that meshes share, and the lit colours. The walkers are GNU C nested
 * functions: they reach that area through a pointer the compiler passes in v0 (see model_tree.c). It is not cleared, as in
 * Stage_DrawNodeList (mesh_draw.c).
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    SVECTOR rot;                        /* +0x00 */
    VECTOR scale;                       /* +0x08 0x1000 = 1.0 */
    s32 trans[4];                       /* +0x18 */
    MATRIX *matrix;                     /* +0x28 local matrix */
    MATRIX world;                       /* +0x2C */
    MATRIX light;                       /* +0x4C */
    MATRIX screen;                      /* +0x6C */
    void *mesh;                         /* +0x8C type 1: the mesh; type 2: the Node that owns the mesh */
    struct Node *parent;                /* +0x90 */
    struct Node *sibling;               /* +0x94 */
    struct Node *child;                 /* +0x98 */
    struct Node *next_root;             /* +0x9C */
    u32 type;                           /* +0xA0 */
    u32 packet_bytes;                   /* +0xA4 */
    u8 *packets[2];                     /* +0xA8 per display buffer */
} Node;

extern MATRIX  g_CameraView;            /* 8005E4D0 */
extern MATRIX *g_LightSource;           /* 80060CB8 */
extern s32     g_DisplayBuffer;         /* 8006EE90 */

void    SetLightMatrix(MATRIX *m);      /* 80045F7C */
void    SetRotMatrix(MATRIX *m);        /* 80045F4C */
void    SetTransMatrix(MATRIX *m);      /* 80045FDC */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004561C */
void    RotMatrixZYX(SVECTOR *r, MATRIX *m);                    /* 8001EEF8 */
void    Copy32Bytes(void *dst, const void *src);                /* 8001F0C8 */
void    Matrix_ScaleColumns(MATRIX *m, VECTOR *scale);          /* 8001F110 */
u8     *Mesh_Draw(void *mesh, u8 *packets, MATRIX *m, u32 *shared_xy, u16 *shared_z, u32 *lit);        /* 80029588 */

/* ------------------------------------------------------------------------ */
/* 80029D4C  Model_DrawTreeEntry  (nested walker 80029C6C)  Confirmed        */
void Model_DrawTreeEntry(Node *root)
{
    u32 shared_xy[0x1E00];
    u16 shared_z[0x1E00];
    u32 lit[10000];
    u8 *packets;

    void Model_DrawTree(Node *node)                         /* 80029C6C */
    {
        void *mesh;

        if (node == 0)
            return;
        packets = node->packets[g_DisplayBuffer];
        if (node->type == 1) {
            mesh = node->mesh;
            SetLightMatrix(&node->light);
            SetRotMatrix(&node->screen);
            SetTransMatrix(&node->screen);
            packets = Mesh_Draw(mesh, packets, &node->world, shared_xy, shared_z, lit);
        }
        Model_DrawTree(node->sibling);
        Model_DrawTree(node->child);
    }

    Model_DrawTree(root);
}

/* ------------------------------------------------------------------------ */
/* 8002A2AC  Model_DrawTreeTypedEntry  (nested walker 8002A00C)  Confirmed          */
/* parent, scale: the matrix and the scale the root hangs on. A scale is kept
 * out of the matrix that goes to the children and passed on by itself: in the
 * matrix it would also skew a child that is turned.                         */
void Model_DrawTreeTypedEntry(Node *root, MATRIX *parent, VECTOR *scale)
{
    u32 shared_xy[0x1E00];
    u16 shared_z[0x1E00];
    u32 lit[10000];
    u8 *packets;

    void Model_DrawTreeTyped(Node *node, MATRIX *parent, VECTOR *scale)  /* 8002A00C */
    {
        VECTOR own;
        MATRIX m;
        void *mesh;

        if (node == 0)
            return;
        packets = node->packets[g_DisplayBuffer];
        RotMatrixZYX(&node->rot, node->matrix);
        node->matrix->t[0] = node->trans[0];
        node->matrix->t[1] = node->trans[1];
        node->matrix->t[2] = node->trans[2];
        own.vx = (scale->vx * node->scale.vx) >> 12;
        own.vy = (scale->vy * node->scale.vy) >> 12;
        own.vz = (scale->vz * node->scale.vz) >> 12;
        Copy32Bytes(&node->world, node->matrix);
        node->world.t[0] = (node->matrix->t[0] * scale->vx) >> 12;
        node->world.t[1] = (node->matrix->t[1] * scale->vy) >> 12;
        node->world.t[2] = (node->matrix->t[2] * scale->vz) >> 12;
        CompMatrix(parent, &node->world, &m);
        Copy32Bytes(&node->world, &m);
        MulMatrix0(g_LightSource, &m, &node->light);
        Matrix_ScaleColumns(&node->world, &own);
        CompMatrix(&g_CameraView, &node->world, &node->screen);
        if (node->type == 1 || node->type == 2) {
            if (node->type == 2)
                mesh = ((Node *)node->mesh)->mesh;
            else
                mesh = node->mesh;
            SetLightMatrix(&node->light);
            SetRotMatrix(&node->screen);
            SetTransMatrix(&node->screen);
            packets = Mesh_Draw(mesh, packets, &node->world, shared_xy, shared_z, lit);
        }
        Model_DrawTreeTyped(node->sibling, parent, scale);
        Model_DrawTreeTyped(node->child, &m, &own);
    }

    Model_DrawTreeTyped(root, parent, scale);
}
