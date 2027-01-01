/*
 * cast_shadow.c -- a dancer's shadow cast along the light onto the floor (Main Executable 8002A2E4, 8002A374,
 * 8002A46C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/cast_shadow.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * The second kind of dancer shadow (the first is the oval in shadow_prims.c; the caller picks by stage):
 * the model's type-4 nodes, simplified flat grey meshes built by FlatMesh_BuildPrims, are drawn through a
 * matrix that flattens every point onto the floor (y = 0) along the light direction L:
 *
 *       | 1  -Lx/Ly  0 |        x' = x - y * Lx/Ly
 *   P = | 0     0    0 |        y' = 0
 *       | 0  -Lz/Ly  1 |        z' = z - y * Lz/Ly
 *
 * A point at height y slides y * (Lx/Ly) sideways, which is where a ray from the light through it meets the
 * floor. Example: L = (1024, 4096, 0) (light leaning 14 degrees): a hand 400 units up lands 100 units over.
 * No shadow when Ly <= 0 (light from below the floor).
 *
 * Packets, all in ordering-table bucket 0xFE7 (far back, so after the floor and before the dancers):
 *   added first:  DR_PRIO(0, 0)         drawn last:  mask bit off again
 *   then:         the shadow polygons   (FlatMesh_Draw, per type-4 node)
 *   then:         DR_PRIO(1, 1)         drawn second: set the mask bit on every pixel written, skip
 *                                                     pixels whose mask bit is already set
 *   added last:   DR_TPAGE subtract     drawn first:  blend mode 2 (subtract)
 * The mask bit makes the overlapping grey polygons darken each floor pixel only once, like a stencil test.
 *
 * Model_DrawReflection's walker (8002A374) is a GNU C nested function in retail: v0 carries a pointer to
 * the parent's locals (the shadow matrix, a work matrix, the parent's argument area, the packet cursor).
 */

#include "gte_asm.h"

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct { u32 addr : 24, len : 8; } P_TAG;
typedef struct { u32 tag, code; } DR_TPAGE;
typedef struct { u32 tag, code[2]; } DR_PRIO;

typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    u8 head[0x2C];
    MATRIX world;                       /* +0x2C */
    u8 light_screen[0x40];              /* +0x4C, +0x6C */
    void *mesh;                         /* +0x8C */
    struct Node *parent;                /* +0x90 */
    struct Node *sibling;               /* +0x94 */
    struct Node *child;                 /* +0x98 */
    struct Node *next_root;             /* +0x9C */
    u32 type;                           /* +0xA0 */
    u32 packet_bytes;                   /* +0xA4 */
    u8 *packets[2];                     /* +0xA8 */
} Node;

typedef struct FlatMesh {               /* type-4 mesh header (after Mesh_Fixup) */
    u32 pad0;
    void *points;                       /* +0x04 SVECTOR[] */
    void *tris;                         /* +0x08 */
    void *quads;                        /* +0x0C */
    u32 npoints;                        /* +0x10 */
    s16 ntris, nquads;                  /* +0x14, +0x16 */
} FlatMesh;

extern MATRIX   g_CameraView;           /* 8005E4D0 */
extern SVECTOR *g_LightSource;          /* 80060CB8  the light direction */
extern u8      *g_PrimNext;             /* 80052E10 */
extern u32     *g_OrderingTable;        /* 8006EE88 */
extern int      g_DisplayBuffer;        /* 8006EE90 */

void    PointList_Project(const void *p, u32 *xy, s32 *z, u32 n);                    /* 8001F278 */
u8     *FlatMesh_LinkTris(int n, u8 *p, const void *tris, const u32 *xy, u32 *ot);     /* 8003811C */
u8     *FlatMesh_LinkQuads(int n, u8 *p, const void *quads, const u32 *xy, u32 *ot);   /* 800381BC */
void    Copy32Bytes(void *dst, const void *src);                                     /* 8001F0C8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);                              /* 8004572C */
void    SetRotMatrix(MATRIX *m);                                                     /* 80045F4C */
void    SetTransMatrix(MATRIX *m);                                                   /* 80045FDC */
void    SetPriority(void *p, int pbc, int pbw);                                      /* 8004AFFC */
int     GetTPage(int tp, int abr, int x, int y);                                     /* 8004ACFC */
void    SetDrawTPage(void *p, int dfe, int dtd, int tpage);                          /* 8004AF6C */

#define SHADOW_BUCKET   0xFE7
#define SCRATCH_Z       ((s32 *)0x1F800000)
#define SCRATCH_XY      ((u32 *)0x1F800200)

/* puts packet p in front of the bucket's list */
#define LINK_PRIM(ot, p) \
    ((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr; \
    ((P_TAG *)(ot))->addr = (u32)(p)

/* ------------------------------------------------------------------------ */
/* 8002A2E4  FlatMesh_Draw                               Confirmed           */
/* Projects the mesh's points into the scratchpad and fills/links its
 * prebuilt triangles and quads into the shadow bucket. Returns what the
 * quad linker returns (the next packet).                                    */
u8 *FlatMesh_Draw(FlatMesh *mesh, u8 *p)
{
    PointList_Project(mesh->points, SCRATCH_XY, SCRATCH_Z, mesh->npoints);
    p = FlatMesh_LinkTris(mesh->ntris, p, mesh->tris, SCRATCH_XY, g_OrderingTable + SHADOW_BUCKET);
    return FlatMesh_LinkQuads(mesh->nquads, p, mesh->quads, SCRATCH_XY, g_OrderingTable + SHADOW_BUCKET);
}

/* ------------------------------------------------------------------------ */
/* 8002A46C  Model_DrawReflection  (nested walker 8002A374)  Confirmed       */
/* root: the model's node tree; nodes: the posed node array whose world
 * matrices the shadow follows; map: one byte per node of the tree in walk
 * order, the index into nodes; m: the actor's draw matrix.                  */
void Model_DrawReflection(Node *root, Node *nodes, const u8 *map, MATRIX *m)
{
    MATRIX shadow, work, both;
    SVECTOR *light = g_LightSource;
    u8 *packets;
    DR_PRIO *prio;
    DR_TPAGE *tp;
    u8 *prim;

    void Model_DrawReflection_Walk(Node *node)          /* 8002A374 */
    {
        if (node == 0)
            return;
        map++;
        packets = node->packets[g_DisplayBuffer];
        if (node->type == 4) {
            void *mesh = node->mesh;

            CompMatrix(&shadow, &nodes[*map].world, &work);
            SetRotMatrix(&work);
            SetTransMatrix(&work);
            FlatMesh_Draw(mesh, packets);
        }
        Model_DrawReflection_Walk(node->sibling);
        Model_DrawReflection_Walk(node->child);
    }

    if (light->vy <= 0)
        return;
    work.m[0][0] = 0x1000;
    work.m[0][1] = (-light->vx << 12) / light->vy;
    *(s32 *)&work.m[0][2] = 0;          /* two elements at a time */
    *(s32 *)&work.m[1][1] = 0;
    work.m[2][0] = 0;
    work.m[2][1] = (-light->vz << 12) / light->vy;
    work.m[2][2] = 0x1000;
    work.t[0] = work.t[1] = work.t[2] = 0;
    CompMatrix(&g_CameraView, &work, &shadow);     /* camera x flatten */
    CompMatrix(&shadow, m, &both);                 /* ... x actor */
    Copy32Bytes(&shadow, &both);

    prio = (*(DR_PRIO **)&g_PrimNext)++;           /* drawn last: mask bit off */
    SetPriority(prio, 0, 0);
    LINK_PRIM(&g_OrderingTable[SHADOW_BUCKET], prio);

    map--;                                         /* the walker pre-increments */
    Model_DrawReflection_Walk(root);

    prio = (*(DR_PRIO **)&g_PrimNext)++;           /* drawn second: set and test the mask bit */
    SetPriority(prio, 1, 1);
    prim = g_PrimNext;                             /* drawn first: subtractive blending */
    tp = (DR_TPAGE *)prim;
    LINK_PRIM(&g_OrderingTable[SHADOW_BUCKET], prio);
    prim += 8;
    g_PrimNext = prim;
    SetDrawTPage(tp, 1, 1, GetTPage(0, 2, 0, 0));
    LINK_PRIM(&g_OrderingTable[SHADOW_BUCKET], tp);
}

/* ------------------------------------------------------------------------ */
/* 8003811C  FlatMesh_LinkTris                           Likely              */
/* Hand-written. The packets exist already, colour and all; each frame only
 * needs the corners' new places. A triangle takes three points from `xy` by
 * the upper bytes of its first word. NCLIP gives twice the triangle's area on
 * the screen, negative or 0 when its back shows: then the packet is not
 * linked. It is still stepped over, so the next packet stays with its own
 * triangle. Returns the address behind the last packet.                     */
typedef struct { u8 d, a, b, c; u32 rest; } FlatFace;       /* point numbers; d: quads only */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 49 words, 36 bytes longer;
 * hand-written assembly: loads and GTE instructions are interleaved, and swl writes three bytes at once. */
u8 *FlatMesh_LinkTris(int n, u8 *p, const void *tris, const u32 *xy, u32 *ot)
{
    const FlatFace *face = tris;
    int i;

    if (n == 0)
        return p;
    i = 0;
    do {
        gte_lwc2(12, &xy[face->a]);
        gte_lwc2(13, &xy[face->b]);
        gte_lwc2(14, &xy[face->c]);
        gte_cmd(GTE_NCLIP);
        if ((int)gte_mfc2(24) > 0) {
            gte_swc2(12, p + 8);
            gte_swc2(13, p + 12);
            gte_swc2(14, p + 16);
            *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);
            *ot = (u32)p & 0xFFFFFF;
        }
        face++;
        p += 0x14;                      /* POLY_F3 */
    } while (++i != n);
    return p;
}

/* ------------------------------------------------------------------------ */
/* 800381BC  FlatMesh_LinkQuads                          Likely              */
/* The same with four corners; only the first three decide which side shows. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 56 words, 52 bytes longer;
 * hand-written assembly, as FlatMesh_LinkTris. */
u8 *FlatMesh_LinkQuads(int n, u8 *p, const void *quads, const u32 *xy, u32 *ot)
{
    const FlatFace *face = quads;
    int i;

    if (n == 0)
        return p;
    i = 0;
    do {
        gte_lwc2(12, &xy[face->a]);
        gte_lwc2(13, &xy[face->b]);
        gte_lwc2(14, &xy[face->c]);
        gte_cmd(GTE_NCLIP);
        if ((int)gte_mfc2(24) > 0) {
            gte_swc2(12, p + 20);
            gte_swc2(13, p + 16);
            gte_swc2(14, p + 8);
            *(u32 *)(p + 12) = xy[face->d];
            *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);
            *ot = (u32)p & 0xFFFFFF;
        }
        face++;
        p += 0x18;                      /* POLY_F4 */
    } while (++i != n);
    return p;
}
