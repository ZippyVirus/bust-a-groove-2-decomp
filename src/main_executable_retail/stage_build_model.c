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

extern u8  *StageTexTable[];           /* 80055F64 [kind] */
extern u32  StageObjectRecord[4];      /* 8005674C: the initial object record {0x1000, 0x1000, 0x1000, ...} */
extern u16  StageScale[];              /* 8005675C [kind] */
extern u8   IdentityMatrix[32];        /* 80052000 */

u32  Archive_GetChild(void *package, int child, void **out);   /* 8001F8CC: returns the child's size */
void Memcpy_Fast(void *d, const void *s, u32 n);               /* 8001F038 */
void Copy32Bytes(void *d, const void *s);                      /* 8001F0C8 */
u8  *Model_LinkNodes(u32 *model, u8 *nodes);                  /* 80022170 Confirmed (model_tree.c): returns a cursor */
u8  *Model_LoadNode(u8 *node, u8 *cursor, int prop);           /* 80022290 */
u8   Model_CountNodes(u8 *object);                             /* 80029FE4 Confirmed (pose_matrices.c) */
u8  *ModelNode_InitMatrices(u8 *node, u8 *cursor);                   /* 80022578 Confirmed (model_tree.c) */
u32  Records_IndexPointers(void *records, u32 *list);          /* 800140EC */
u32  ClipList_Append(void *clips, u32 *list);                  /* 800123E8 (Likely role) */
void Stage_CopyClipLengths(u8 *stage);                               /* 800316EC Confirmed (stage_objects.c) */
void ClipList_BuildEvents(u32 *list, u32 *events, u32 count);  /* 80012490 (Likely role) */
u8  *Model_BuildPackets(u8 *node, u8 *tex, u8 *cursor, int pass);   /* 8002254C Confirmed (model_tree.c) */

#define ALIGN4(p)  ((u8 *)(((u32)(p) + 3) & ~3u))
#define W(p, o)    (*(u32 *)((u8 *)(p) + (o)))
#define P(p, o)    (*(u8 **)((u8 *)(p) + (o)))
#define NEXT(o)    P(o, 0x9C)

/* NONMATCHING (CC1PSX 2.95.2 -O2): 20 of 317 words, 24 bytes longer;
 * open: no exact form found yet. */
u32 Stage_BuildModel(int kind, u8 *dest, u8 **out, void *package, int child)
{
    void *data;                        /* sp+0x10 */
    u8 *cameras, *clips = 0;           /* sp+0x14, sp+0x18 */
    u8 *p, *st, *o, *cur, *m, *pos, *tex;
    u32 *rec;
    u32 size, n, i, count;

    size = Archive_GetChild(package, child++, &data);
    Memcpy_Fast(dest, data, size);
    p = ALIGN4(dest + size);
    size = Archive_GetChild(package, child++, &data);
    cameras = p;
    Memcpy_Fast(p, data, size);
    p = ALIGN4(p + size);
    if ((u32)(kind - 1) < 2) {
        clips = p;
        size = Archive_GetChild(package, child, &data);
        Memcpy_Fast(p, data, size);
        p = ALIGN4(p + size);
    }

    st = p;
    st[0] = kind;
    P(st, 0x18) = dest;
    n = *(u32 *)dest;                  /* model nodes */
    p = ALIGN4(st + 0xB8);
    P(st, 0x10) = p;
    p = ALIGN4(p + n * 2);
    P(st, 0x14) = p;
    p = ALIGN4(p + n);
    P(st, 0x20) = p;
    st[2] = n;
    cur = Model_LinkNodes((u32 *)dest, p);
    p += n * 0xB0;
    P(st, 0x24) = p;
    p += n * 0x20;

    st[1] = 0;                         /* root objects */
    for (o = P(st, 0x20); o; o = NEXT(o))
        st[1]++;
    P(st, 0x08) = p;
    p += (st[1] + 3) & ~3u;
    P(st, 0x0C) = p;
    p += (st[1] + 3) & ~3u;
    P(st, 0x28) = p;
    p += st[1] * 0x20;
    P(st, 0x2C) = p;
    p += st[1] * 0x10;
    P(st, 0x30) = p;
    p += st[1] * 0x10;

    for (i = 0, o = P(st, 0x20); o; o = NEXT(o), i++) {
        cur = Model_LoadNode(o, cur, 0);
        P(st, 0x08)[i] = Model_CountNodes(o);
    }

    m = P(st, 0x28);
    rec = (u32 *)P(st, 0x30);
    pos = P(st, 0x2C);
    for (o = P(st, 0x20); o; o = NEXT(o)) {
        s32 v;
        rec[0] = StageObjectRecord[0];
        rec[1] = StageObjectRecord[1];
        rec[2] = StageObjectRecord[2];
        rec[3] = StageObjectRecord[3];
        Copy32Bytes(m, IdentityMatrix);
        v = (s32)(W(o, 0x18) * rec[0]); v = (v < 0 ? v + 0xFFF : v) >> 12;
        W(m, 0x14) = v; W(pos, 0) = v;
        v = (s32)(W(o, 0x1C) * rec[1]); v = (v < 0 ? v + 0xFFF : v) >> 12;
        W(m, 0x18) = v; W(pos, 4) = v;
        v = (s32)(W(o, 0x20) * rec[2]); v = (v < 0 ? v + 0xFFF : v) >> 12;
        W(m, 0x1C) = v;
        m += 0x20;
        rec += 4;
        W(pos, 8) = v;
        W(o, 0x18) = 0;
        W(o, 0x1C) = 0;
        W(o, 0x20) = 0;
        pos += 0x10;
    }

    cur = P(st, 0x24);
    for (o = P(st, 0x20); o; o = NEXT(o))
        cur = ModelNode_InitMatrices(o, cur);

    P(st, 0xA4) = p;
    count = Records_IndexPointers(cameras, (u32 *)p);
    W(st, 0xA0) = count;
    p += count * 4;
    if (clips) {
        P(st, 0xAC) = p;
        count = ClipList_Append(clips, (u32 *)p);
        p += count * 4;
        P(st, 0xB0) = p;
        p = ALIGN4(p + count * 2);
        P(st, 0xB4) = p;
        p += count * 4;
        W(st, 0xA8) = count;
        Stage_CopyClipLengths(st);
        ClipList_BuildEvents((u32 *)P(st, 0xAC), (u32 *)P(st, 0xB4), W(st, 0xA8));
    } else {
        W(st, 0xA8) = 0;
    }
    P(st, 0x1C) = p;
    tex = StageTexTable[kind];
    for (o = P(st, 0x20); o; o = NEXT(o))
        p = Model_BuildPackets(o, tex, p, 0);
    for (o = P(st, 0x20); o; o = NEXT(o))
        p = Model_BuildPackets(o, tex, p, 1);
    *out = st;
    *(u16 *)(st + 4) = StageScale[st[0]];
    return p - dest;
}
