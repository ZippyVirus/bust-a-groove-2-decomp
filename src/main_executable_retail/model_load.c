/*
 * model_load.c -- a model file in memory becomes a usable node tree (Main Executable 80021E24, 80022290).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/model_load.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * The file holds no addresses, only sizes: a mesh is a header followed by its arrays, one behind the other. Mesh_Fixup walks along
 * them once and writes each array's address into the header, so that the draw code can go straight to a list.
 * Example: 100 vertices of 8 bytes behind the 0x120-byte header put the normals at +0x120 + 800 = +0x440.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct NormalGroup { u32 colour; u32 count; u8 normals[1][8]; } NormalGroup;
typedef struct Mesh {                   /* types 0..2; the header is 0x120 bytes */
    u32 type;                           /* +0x00 */
    u8 *verts;                          /* +0x04 8 bytes each */
    u8 *normal_groups;                  /* +0x08 */
    u8 *copy_out;                       /* +0x0C 4 bytes each */
    u8 *copy_in;                        /* +0x10 4 bytes each */
    u8 *prims[32];                      /* +0x14 one list per primitive type */
    s32 nverts;                         /* +0x94 */
    s32 normal_base;                    /* +0x98 */
    s32 groups_a, groups_b;             /* +0x9C, +0xA0 */
    s32 ncopy_out, ncopy_in;            /* +0xA4, +0xA8 */
    s16 count[32];                      /* +0xAC primitives per type */
    void *texture;                      /* +0xEC */
    u8 boxes[0x30];                     /* +0xF0 */
} Mesh;
typedef struct { u32 type; u8 *list; s32 count; } ListMesh;             /* type 3: 8 bytes per entry */
typedef struct {                        /* type 4, the flat shadow mesh; the header is 0x4C bytes */
    u32 type;
    u8 *points, *tris, *quads;          /* +0x04, +0x08, +0x0C; 8 bytes per entry */
    s32 npoints;                        /* +0x10 */
    s16 ntris, nquads;                  /* +0x14, +0x16 */
    u8 unk_18[0x34];
} FlatMesh;

typedef struct { u32 words[10]; } NodeTransform;        /* angles, scale, translation: 0x28 bytes in the file */
typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    NodeTransform transform;            /* +0x00 */
    void *matrix;                       /* +0x28 */
    u8 matrices[0x60];                  /* +0x2C */
    void *mesh;                         /* +0x8C type 1, 3, 4: the mesh; type 2: the Node that owns the mesh */
    struct Node *parent;                /* +0x90 */
    struct Node *sibling;               /* +0x94 */
    struct Node *child;                 /* +0x98 */
    struct Node *next_root;             /* +0x9C */
    u32 type;                           /* +0xA0 */
    u32 packet_bytes;                   /* +0xA4 */
    u8 *packets[2];                     /* +0xA8 */
} Node;

void SystemError(s32 c, s32 code);      /* 8004B64C */
u8  *Mesh_Fixup(u8 *file);              /* 80021E24 */

/* ------------------------------------------------------------------------ */
/* 80021E24  Mesh_Fixup                                  Confirmed           */
/* Returns the end of the mesh. For a type above 4, which no file has, the
 * result is whatever the register held.                                     */
#define PRIMS(type, bytes) mesh->prims[type] = p; p += mesh->count[type] * (bytes)

u8 *Mesh_Fixup(u8 *file)
{
    Mesh *mesh = (Mesh *)file;
    u8 *p;
    s32 i;

    switch (mesh->type) {
    case 0:
    case 1:
    case 2:
        p = file + 0x120;
        mesh->verts = p;
        p += mesh->nverts * 8;
        mesh->normal_groups = p;
        for (i = 0; i < mesh->groups_a + mesh->groups_b; i++)
            p += ((NormalGroup *)p)->count * 8 + 8;
        mesh->copy_out = p;
        p += mesh->ncopy_out * 4;
        mesh->copy_in = p;
        p += mesh->ncopy_in * 4;
        PRIMS(0, 8);
        PRIMS(1, 8);
        PRIMS(2, 16);
        PRIMS(3, 16);
        PRIMS(4, 20);
        PRIMS(5, 24);
        PRIMS(6, 12);
        PRIMS(7, 12);
        PRIMS(8, 24);
        PRIMS(9, 32);
        PRIMS(10, 16);
        PRIMS(11, 20);
        PRIMS(12, 20);
        PRIMS(13, 24);
        PRIMS(14, 16);
        PRIMS(15, 20);
        PRIMS(16, 8);
        PRIMS(17, 8);
        PRIMS(18, 8);
        PRIMS(19, 8);
        PRIMS(20, 12);
        PRIMS(21, 16);
        PRIMS(22, 8);
        PRIMS(23, 8);
        PRIMS(24, 16);
        PRIMS(25, 20);
        PRIMS(26, 24);
        PRIMS(27, 32);
        PRIMS(28, 24);
        PRIMS(29, 32);
        PRIMS(30, 16);
        PRIMS(31, 20);
        break;
    case 3:
        p = file + sizeof(ListMesh);
        ((ListMesh *)file)->list = p;
        p += ((ListMesh *)file)->count * 8;
        break;
    case 4:
        p = file + sizeof(FlatMesh);
        ((FlatMesh *)file)->points = p;
        p += ((FlatMesh *)file)->npoints * 8;
        ((FlatMesh *)file)->tris = p;
        p += ((FlatMesh *)file)->ntris * 8;
        ((FlatMesh *)file)->quads = p;
        p += ((FlatMesh *)file)->nquads * 8;
        break;
    }
    return p;
}

/* ------------------------------------------------------------------------ */
/* 80022290  Model_LoadNode                              Confirmed           */
/* One node's record in the file: its type, its mesh, its transform. Then
 * the sibling's subtree and the child's. Returns the end.                   */
u8 *Model_LoadNode(Node *node, u8 *file, void *texture)
{
    if (node != 0) {
        node->type = *(u32 *)file;
        switch (node->type) {
        case 1:
            node->mesh = file;
            ((Mesh *)file)->texture = texture;
            file = Mesh_Fixup(file);
            break;
        case 0:
            node->mesh = 0;
            file += 4;
            break;
        case 2:
            node->mesh = node + ((s32 *)file)[1];       /* the mesh of the node that many places away */
            file += 8;
            break;
        case 3:
        case 4:
            node->mesh = file;
            file = Mesh_Fixup(file);
            break;
        default:
            SystemError('H', 0x36F);
            break;
        }
        node->transform = *(NodeTransform *)file;
        file += sizeof(NodeTransform);
        file = Model_LoadNode(node->sibling, file, texture);
        file = Model_LoadNode(node->child, file, texture);
    }
    return file;
}
