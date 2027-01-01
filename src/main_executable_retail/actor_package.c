/*
 * actor_package.c -- the dancer loader (Main Executable):
 *     80030A4C  Actor_LoadModelPackage  (616 instructions)
 *     80030704  Actor_LoadCompanion     (210 instructions)
 * The per-frame pose and drawing of a dancer is in dancer_draw.c.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/actor_package.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Actor record (0x1728 bytes, then its node array; animation_request.c has the typed layout): +0 active, +1/+2 drawn
 * flags, +3 posed-once, +4 character id, +5 side (2/3 = the P1/P2 companion), +6 costume, +8 visible this frame,
 * +0xC model (child data: node count first), +0x10 clip data, +0x14..+0x1C allocation marks, +0x28 node array,
 * +0x2C / +0x3EC pose matrices, +0x7AC root matrix, +0x7CC 30 track->node bytes, +0x7EA, +0x810 position,
 * +0x820 clip count, +0x824 / +0x828 / +0x82C clip tables, +0x14A4 root, +0x14C4 draw matrix, +0x14E4 / +0x14F4 /
 * +0x1504 scale rows, +0x1544 / +0x1546 blend weights, +0x155C draw matrix slot, +0x157C colour matrix,
 * +0x159C back colour. Node (0xB0 bytes): +0x98 sibling, +0x9C next in the array order.
 *
 * Confidence: control flow and arithmetic Confirmed (differential proof). Names of callees without an annotation are
 * Speculative (from the arguments they take here); field names Likely.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;

typedef void (*ActorFn)(u8 *actor);

#define B(a, o) (*(u8 *)((u8 *)(a) + (o)))
#define H(a, o) (*(u16 *)((u8 *)(a) + (o)))
#define W(a, o) (*(u32 *)((u8 *)(a) + (o)))
#define P(a, o) (*(u8 **)((u8 *)(a) + (o)))
#define NEXT(n) P(n, 0x9C)                       /* node array order */
#define SIBL(n) P(n, 0x98)                       /* sibling link */
#define ALIGN4(p) ((u8 *)(((u32)(p) + 3) & ~3u))

/* ---- character tables [side][id] ---------------------------------------------------------------------------- */
#define CHAR_ROWS 19
extern u8     *CharTexSlots[2][CHAR_ROWS];           /* 800548CC texture-slot record of the character */
extern ActorFn CharOverlay_Init[2][CHAR_ROWS];       /* 80054964 node map of a new actor */
extern ActorFn CharOverlay_Setup[2][CHAR_ROWS];      /* 800549FC after the model package is loaded */

#define BRANCH(id) (id)

extern u8 *g_DancerObjects[2][2];                    /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern s16 g_GameType;                               /* 8005E6A4 5 = ending */
extern u8 *g_PropNodesP1;                            /* 80060E20 prop object node array of P1 (0: none) */
extern u8 *g_PropNodesP2;                            /* 80060E28 */
extern u32 g_EndingTexRows[60];                      /* 800547AC id 0x12 with Heat as P1: a private copy (5 rows) */

/* ---- callees ------------------------------------------------------------------------------------------------ */
u32  Archive_GetChild(void *package, int index, u32 **data);   /* 8001F8CC: data = package + offset[i], v0 = size */
u32  Clip_IndexTable(void *clips, u8 *out);          /* 800123E8: pointers to each clip block, returns the count */
void Clip_InitState(u8 *actor);                      /* 80012418 (Speculative) */
void Clip_InitTables(u8 *index, u8 *desc, u32 count);/* 80012490 (Speculative) */
u32  Model_LinkNodes(u32 *model, u8 *nodes);        /* 80022170 builds the node array Confirmed (model_tree.c) */
u32  Model_BindNode(u8 *node, u32 cursor, int prop); /* 80022290 (Speculative) */
u8  *ModelNode_InitMatrices(u8 *node, u8 *cursor);         /* 80022578 Confirmed (model_tree.c) */
u32  Model_BuildPackets(u8 *node, u8 *tex, u32 cursor, int pass);   /* 8002254C Confirmed (model_tree.c) */
u32  Shadow_BuildPrims(u32 cursor, u8 *slot);        /* 80022674 Confirmed (shadow_prims.c): shadow chain, tail to slot */
/* the companion node maps that live in another character's overlay (P1 copy / P2 copy) */
void Pander_CompanionInit_P1(u8 *actor);             /* 801CF6B0 id 6 (Pander) */
void Pander_CompanionInit_P2(u8 *actor);             /* 801D6D04 */
void Columbo_CompanionInit_P1(u8 *actor);            /* 801CED3C id 12 (Columbo, in BAG2 Shorty's overlay) */
void Columbo_CompanionInit_P2(u8 *actor);            /* 801D6390 */

/* ======================================================================================================== */
/* 80030704  Actor_LoadCompanion(tex, side, mem, slots, packed, package, &child): builds the second actor of a
 * pair character in `mem` from the package's next child (it shares the main actor's clips), stores it in slots[1]
 * inactive, and returns the bytes used from mem.                                                    Confirmed  */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 211 words, 4 bytes longer;
 * open: no exact form found yet. */
u32 Actor_LoadCompanion(u8 *tex, int side, u8 *mem, u8 **slots, u32 packed, void *package, int *child)
{
    u32 *model;
    u8 *a, *p, *node, *q;
    u32 n, cur;
    int k;

    Archive_GetChild(package, (*child)++, &model);
    a = ALIGN4(mem);
    B(a, 4) = packed & 0x1F;
    B(a, 5) = side + 2;
    B(a, 6) = packed >> 5;
    P(a, 0xC) = (u8 *)model;
    p = (u8 *)((u32)(a + 0x172B) & ~3u);     /* = ALIGN4(a + 0x1728) */
    P(a, 0x28) = p;
    p = ALIGN4(p + model[0] * 0xB0);
    P(a, 0x10) = P(slots[0], 0x10);
    P(a, 0x824) = p;
    n = Clip_IndexTable(P(a, 0x10), p);
    p += n * 4;
    P(a, 0x828) = p;
    p = ALIGN4(p + n * 2);
    P(a, 0x82C) = p;
    p += n * 4;
    W(a, 0x820) = n;
    Clip_InitState(a);
    Clip_InitTables(P(a, 0x824), P(a, 0x82C), W(a, 0x820));
    q = a + 0x2C;
    cur = Model_LinkNodes(model, P(a, 0x28));
    for (k = 0, node = P(a, 0x28); node; node = NEXT(node), k++) {
        cur = Model_BindNode(node, cur, 0);
        if ((u32)k < 2)
            q = ModelNode_InitMatrices(node, q);
    }
    for (k = 0; k < 30; k++)
        B(a, 0x7CC + k) = 0xFF;
    if (B(a, 4) == 6) {
        if (side) Pander_CompanionInit_P2(a); else Pander_CompanionInit_P1(a);
    } else if (B(a, 4) == 12) {
        if (side) Columbo_CompanionInit_P2(a); else Columbo_CompanionInit_P1(a);
    } else {
        CharOverlay_Init[side][B(a, 4)](a);
    }
    P(a, 0x14) = p;
    cur = (u32)p;
    for (node = P(a, 0x28); node; node = NEXT(node))
        cur = Model_BuildPackets(node, tex, cur, 0);
    for (node = P(a, 0x28); node; node = NEXT(node))
        cur = Model_BuildPackets(node, tex, cur, 1);
    B(a, 1) = 1;
    B(a, 2) = 1;
    B(a, 0) = 0;                                     /* inactive until the character's overlay shows it */
    B(a, 3) = 0;
    W(a, 0x830) = 0;
    W(a, 0x1498) = 0;
    W(a, 0x1494) = 0;
    H(a, 0x1544) = 0x1000;
    B(a, 0x154A) = 0;
    B(a, 0x154B) = 0;
    slots[1] = a;
    W(a, 0x18) = cur;
    cur = Shadow_BuildPrims(cur, a + 0x20);
    W(a, 0x1C) = cur;
    cur = Shadow_BuildPrims(cur, a + 0x24);
    return cur - (u32)mem;
}

/* The pair characters' second actor (80030F64 / 8003100C): companion `id`, then Setup[side][id] on it, then its
 * node array from the second node on loses its sibling links, and it is active at once. */
static u32 make_pair(u8 *tex, int side, u8 *mem, u8 **slots, u8 *a, int id, void *package, int *child)
{
    u32 used = Actor_LoadCompanion(tex, side, mem, slots, B(a, 6) << 5 | id, package, child);
    u8 *n, *next;

    CharOverlay_Setup[side][id](slots[1]);
    for (n = NEXT(P(slots[1], 0x28)); n; n = next) {
        next = SIBL(n);
        SIBL(n) = 0;
    }
    B(slots[1], 0) = 1;
    return used;
}

/* The prop-object class (80031104..80031174): objects loaded from the package's next child.            Confirmed */
static int prop_objects(u8 *a)
{
    u32 key;

    key = B(a, 4);
    switch (key) {
    case 3: case 5: case 4: case 12: case 11: case 10: case 8: case 9: case 16: case 14:
        return 1;
    case 7: case 15:
        return 2;
    default:
        return 0;
    }
}

/* ======================================================================================================== */
/* 80030A4C  Actor_LoadModelPackage(packed, side, actor, slots, package, child): builds a dancer from its model
 * package (child: model, clips; then a companion's model and the prop objects' model as the character needs), runs
 * the character overlay's Init (node map) and Setup, stores it in slots[0] (and the companion in slots[1]), and
 * returns the bytes used from the actor's address.                                                  Confirmed  */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 493 words, 840 bytes longer;
 * open: no exact form found yet. */
u32 Actor_LoadModelPackage(u32 packed, int side, u8 *a, u8 **slots, void *package, int child)
{
    u32 *model, *data;
    u8 *p, *node, *q, *tex, *props;
    u32 n, cur, i;
    int k, nprops;

    Archive_GetChild(package, child++, &data);
    model = data;
    Archive_GetChild(package, child++, &data);       /* the clips */
    B(a, 4) = packed & 0x1F;
    B(a, 6) = packed >> 5;
    P(a, 0xC) = (u8 *)model;
    B(a, 5) = side;
    p = (u8 *)((u32)(a + 0x172B) & ~3u);     /* = ALIGN4(a + 0x1728) */
    P(a, 0x28) = p;
    p = ALIGN4(p + model[0] * 0xB0);
    P(a, 0x824) = p;
    P(a, 0x10) = (u8 *)data;
    n = Clip_IndexTable(data, p);
    p += n * 4;
    P(a, 0x828) = p;
    p = ALIGN4(p + n * 2);
    P(a, 0x82C) = p;
    p += n * 4;
    W(a, 0x820) = n;
    Clip_InitState(a);
    Clip_InitTables(P(a, 0x824), P(a, 0x82C), W(a, 0x820));
    cur = Model_LinkNodes(model, P(a, 0x28));
    q = a + 0x2C;
    for (k = 0, node = P(a, 0x28); node; node = NEXT(node), k++) {
        cur = Model_BindNode(node, cur, 0);
        if ((u32)k < 2)
            q = ModelNode_InitMatrices(node, q);
    }
    for (k = 0; k < 30; k++)
        B(a, 0x7CC + k) = 0xFF;

    CharOverlay_Init[side][B(a, 4)](a);
    tex = CharTexSlots[side][B(a, 4)];
    P(a, 0x14) = p;
    cur = (u32)p;
    if (B(a, 4) == 0x12 && B(g_DancerObjects[0][0], 4) == 0) {
        /* id 0x12 opposite Heat: five 0x30-byte rows into a private copy, rows 0, 1, 2, 0, 1 (80030CA0) */
        u32 *s = (u32 *)tex, *d = g_EndingTexRows;
        for (i = 0; i < 12; i++) d[i] = s[i];
        for (i = 12; i < 24; i++) d[i] = s[i];
        for (i = 24; i < 36; i++) d[i] = s[i];
        for (i = 0; i < 12; i++) d[36 + i] = s[i];
        for (i = 12; i < 24; i++) d[36 + i] = s[i];
        tex = (u8 *)g_EndingTexRows;
    }
    for (node = P(a, 0x28); node; node = NEXT(node))
        cur = Model_BuildPackets(node, tex, cur, 0);
    for (node = P(a, 0x28); node; node = NEXT(node))
        cur = Model_BuildPackets(node, tex, cur, 1);
    p = (u8 *)cur;
    if (B(a, 4) == 0x12) {                           /* from the third node on: no sibling links */
        u8 *n2 = NEXT(NEXT(P(a, 0x28))), *next;
        for (; n2; n2 = next) {
            next = SIBL(n2);
            SIBL(n2) = 0;
        }
    }
    B(a, 0) = 1;
    B(a, 1) = 1;
    B(a, 2) = 1;
    B(a, 3) = 0;
    W(a, 0x830) = 0;
    W(a, 0x1498) = 0;
    W(a, 0x1494) = 0;
    H(a, 0x1544) = 0x1000;
    B(a, 0x154A) = 0;
    B(a, 0x154B) = 0;
    slots[0] = a;

    /* 80030EB8 ActorLoad_CompanionSelect: the pair characters make their second actor */
    switch (BRANCH(B(a, 4))) {
    case 6:                                           /* Pander: companion id 6 */
        p = (u8 *)cur + Actor_LoadCompanion(tex, side, (u8 *)cur, slots, B(a, 6) << 5 | 6, package, &child);
        break;
    case 5:                                           /* Shorty: Columbo, companion id 12 */
        p = (u8 *)cur + Actor_LoadCompanion(tex, side, (u8 *)cur, slots, B(a, 6) << 5 | 12, package, &child);
        break;
    case 10:                                          /* Capoeira: the second alien */
        p = (u8 *)cur + make_pair(tex, side, (u8 *)cur, slots, a, 10, package, &child);
        break;
    case 14:                                          /* Chichi and Sally */
        p = (u8 *)cur + make_pair(tex, side, (u8 *)cur, slots, a, 14, package, &child);
        break;
    default:
        slots[1] = 0;
        break;
    }
    for (node = NEXT(P(a, 0x28)); node; node = q) {  /* from the second node on: no sibling links */
        q = SIBL(node);
        SIBL(node) = 0;
    }

    nprops = g_GameType == 5 ? B(a, 4) == 0x12 : prop_objects(a);
    if (nprops > 0) {
        u32 count, per;
        u8 *mats;

        Archive_GetChild(package, child++, &data);
        count = data[0] * nprops;
        props = p;
        mats = p + count * 0xB0;
        p = mats + count * 32;
        cur = Model_LinkNodes(data, props);
        if (props)
            for (node = props; node; node = NEXT(node)) {
                cur = Model_BindNode(node, cur, 1);
                mats = ModelNode_InitMatrices(node, mats);
            }
        if (nprops >= 2) {                            /* the second object's nodes follow the first's */
            u8 *second;
            per = count / nprops;
            second = props + per * 0xB0;
            cur = Model_LinkNodes(data, second);
            for (node = second; node; node = NEXT(node)) {
                cur = Model_BindNode(node, cur, 1);
                mats = ModelNode_InitMatrices(node, mats);
            }
            NEXT(props) = second;
        }
        cur = (u32)p;
        if (props) {
            for (node = props; node; node = NEXT(node))
                cur = Model_BuildPackets(node, tex, cur, 0);
            for (node = props; node; node = NEXT(node))
                cur = Model_BuildPackets(node, tex, cur, 1);
        }
        p = (u8 *)cur;
        if (side == 0) g_PropNodesP1 = props; else g_PropNodesP2 = props;
    } else {
        if (side == 0) g_PropNodesP1 = 0; else g_PropNodesP2 = 0;
    }
    W(a, 0x18) = (u32)p;
    p = (u8 *)Shadow_BuildPrims((u32)p, a + 0x20);
    W(a, 0x1C) = (u32)p;
    p = (u8 *)Shadow_BuildPrims((u32)p, a + 0x24);
    CharOverlay_Setup[side][B(a, 4)](a);
    return p - a;
}
