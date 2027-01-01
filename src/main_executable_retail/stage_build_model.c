/*
 * stage_build_model.c -- Stage_BuildModel (Main Executable 80031740..80031C1B, Ghidra FUN_80031740; name Likely).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/stage_build_model.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The stage install 800326F8 calls it as g_ArenaEnd = arena + Stage_BuildModel(kind, arena,
 * &g_StageObject, package, first child); overlay_loader.c). It copies the stage package's model (child
 * `child`), its camera records (child + 1) and, for stage kinds 1 and 2, a clip list (child + 2) into the arena, then
 * builds the stage object after them and every table it owns, each 4-byte aligned:
 *   +0x00 u8 kind, +0x01 u8 root objects, +0x02 u8 model nodes, +0x04 u16 scale (StageScale[kind]),
 *   +0x08 per-object node counts, +0x0C per-object visibility, +0x10 s16[nodes], +0x14 u8[nodes], +0x18 the model,
 *   +0x1C end of the clip tables, +0x20 node array (0xB0 each), +0x24 node matrices (0x20 each), +0x28 object
 *   matrices, +0x2C object positions, +0x30 object records, +0xA0/+0xA4 camera count / list, +0xA8.. clip count,
 *   list, lengths, events (kinds 1 and 2).
 * Each root object's position (+0x18..+0x20) is scaled by its record (StageObjectRecord, 1.0 = 0x1000), moved into its
 * matrix and the position table, and cleared. Returns the bytes used from `dest`.
 */
typedef unsigned char  u8;
typedef short          s16;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 m[3][3]; s32 t[3]; } MATRIX;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct Node {
    u8 unk_00[0x18];
    VECTOR place;                       /* +18 */
    u8 unk_28[0x74];
    struct Node *next;                  /* +9C the next root object */
    u8 unk_A0[0x10];
} Node;                                 /* 0xB0 */

typedef struct {
    u8 kind, objects, nodes, unk_03;    /* objects: how many root objects, nodes: of the whole model */
    u16 scale, unk_06;
    u8 *node_counts;                    /* +08 per object */
    u8 *visible;                        /* +0C per object */
    s16 *unk_10;                        /* per node */
    u8 *unk_14;                         /* per node */
    u32 *model;                         /* +18 its first word: the node count */
    u8 *clip_end;                       /* +1C */
    Node *node;                         /* +20 */
    MATRIX *node_matrices;              /* +24 */
    MATRIX *matrices;                   /* +28 per object */
    VECTOR *places;                     /* +2C per object */
    VECTOR *records;                    /* +30 per object: its scale, 0x1000 = 1 */
    u8 unk_34[0x6C];
    u32 camera_count, *cameras;         /* +A0 */
    u32 clip_count, *clips;             /* +A8 */
    s16 *clip_lengths;                  /* +B0 */
    u32 *clip_events;                   /* +B4 */
} StageObject;                          /* 0xB8 */

extern u8  *g_StageTims[];             /* 80055F64 [kind] */
extern VECTOR StageObjectRecord;       /* 8005674C: the initial object record {0x1000, 0x1000, 0x1000, ...} */
extern u16  StageScale[];              /* 8005675C [kind] */
extern MATRIX IdentityMatrix;          /* 80052000 */

u32  Archive_GetChild(void *package, int child, void **out);   /* 8001F8CC: returns the child's size */
void *Memcpy_Fast(void *d, const void *s, u32 n);              /* 8001F038 */
void Copy32Bytes(void *d, const void *s);                      /* 8001F0C8 */
u8  *Model_LinkNodes(u32 *model, Node *nodes);                /* 80022170 Confirmed (model_tree.c): returns a cursor */
u8  *Model_LoadNode(Node *node, u8 *cursor, int prop);         /* 80022290 */
int  Model_CountNodes(Node *object);                           /* 80029FE4 Confirmed (pose_matrices.c) */
MATRIX *ModelNode_InitMatrices(Node *node, MATRIX *cursor);    /* 80022578 Confirmed (model_tree.c) */
u32  Records_IndexPointers(void *records, u32 *list);          /* 800140EC */
u32  ClipList_Append(void *clips, u32 *list);                  /* 800123E8 (Likely role) */
void Stage_CopyClipLengths(StageObject *stage);               /* 800316EC Confirmed (stage_objects.c) */
void ClipList_BuildEvents(u32 *list, u32 *events, u32 count);  /* 80012490 (Likely role) */
u8  *Model_BuildPackets(Node *node, u8 *tex, u8 *cursor, int pass);   /* 8002254C Confirmed (model_tree.c) */

#define ALIGN4(p)  ((u8 *)(((u32)(p) + 3) & ~3))

u32 Stage_BuildModel(int kind, u8 *dest, StageObject **out, void *package, int child)
{
    void *data;                         /* sp+0x10 */
    u8 *cameras, *clips = 0;            /* sp+0x14, sp+0x18 */
    u8 *p, *cur, *end, *tex;
    StageObject *st;
    Node *o;
    MATRIX *m;
    VECTOR *pos, *rec;
    u32 size, n, i, count;

    size = Archive_GetChild(package, child++, &data);
    Memcpy_Fast(dest, data, size);
    p = dest + size;
    p = ALIGN4(p);
    size = Archive_GetChild(package, child++, &data);
    cameras = p;
    Memcpy_Fast(p, data, size);
    p += size;
    p = ALIGN4(p);
    if (kind == 1 || kind == 2) {
        clips = p;
        size = Archive_GetChild(package, child, &data);
        Memcpy_Fast(p, data, size);
        p += size;
    p = ALIGN4(p);
    }

    st = (StageObject *)p;
    st->kind = kind;
    st->model = (u32 *)dest;
    n = *st->model;
    p += sizeof(StageObject);
    p = ALIGN4(p);
    st->unk_10 = (s16 *)p;
    p += n * 2;
    p = ALIGN4(p);
    st->unk_14 = p;
    p += n;
    p = ALIGN4(p);
    st->node = (Node *)p;
    st->nodes = n;
    p += n * sizeof(Node);
    st->node_matrices = (MATRIX *)p;
    p += n * sizeof(MATRIX);
    cur = Model_LinkNodes((u32 *)dest, st->node);

    st->objects = 0;                    /* count the root objects, then lay out their tables */
    for (o = st->node; o != 0; o = o->next)
        st->objects++;
    st->node_counts = p;
    p += (st->objects + 3) & ~3;
    st->visible = p;
    p += (st->objects + 3) & ~3;
    st->matrices = (MATRIX *)p;
    p += st->objects * sizeof(MATRIX);
    st->places = (VECTOR *)p;
    p += st->objects * sizeof(VECTOR);
    st->records = (VECTOR *)p;
    p += st->objects * sizeof(VECTOR);

    for (i = 0, o = st->node; o != 0; o = o->next, i++) {
        cur = Model_LoadNode(o, cur, 0);
        st->node_counts[i] = Model_CountNodes(o);
    }

    /* each object: its place, scaled, goes into its matrix and the table of places */
    m = st->matrices;
    rec = st->records;
    pos = st->places;
    for (o = st->node; o != 0; o = o->next) {
        rec->vx = StageObjectRecord.vx;
        rec->vy = StageObjectRecord.vy;
        rec->vz = StageObjectRecord.vz;
        rec->pad = StageObjectRecord.pad;
        Copy32Bytes(m, &IdentityMatrix);
        pos->vx = m->t[0] = o->place.vx * rec->vx / 4096;
        pos->vy = m->t[1] = o->place.vy * rec->vy / 4096;
        pos->vz = m->t[2] = o->place.vz * rec->vz / 4096;
        o->place.vx = 0;
        o->place.vy = 0;
        o->place.vz = 0;
        m++;
        rec++;
        pos++;
    }

    m = st->node_matrices;
    for (o = st->node; o != 0; o = o->next)
        m = ModelNode_InitMatrices(o, m);

    st->cameras = (u32 *)p;
    st->camera_count = Records_IndexPointers(cameras, (u32 *)p);
    p += st->camera_count * 4;
    if (clips != 0) {
        st->clips = (u32 *)p;
        count = ClipList_Append(clips, (u32 *)p);
        p += count * 4;
        st->clip_lengths = (s16 *)p;
        p += count * 2;
        p = ALIGN4(p);
        st->clip_events = (u32 *)p;
        p += count * 4;
        st->clip_count = count;
        Stage_CopyClipLengths(st);
        ClipList_BuildEvents(st->clips, st->clip_events, st->clip_count);
    } else {
        st->clip_count = 0;
    }
    st->clip_end = p;
    end = p;
    tex = g_StageTims[kind];
    for (o = st->node; o != 0; o = o->next)
        end = Model_BuildPackets(o, tex, end, 0);
    for (o = st->node; o != 0; o = o->next)
        end = Model_BuildPackets(o, tex, end, 1);
    *out = st;
    st->scale = StageScale[st->kind];
    return end - dest;
}
