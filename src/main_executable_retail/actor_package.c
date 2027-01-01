/*
 * actor_package.c -- the dancer loader of the Main Executable: Actor_LoadCompanion 80030704, Actor_LoadModelPackage 80030A4C.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/actor_package.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * A dancer's package holds, in this order: the model, the clips, the companion's model (pair characters only) and the props'
 * model (characters that hold or ride something). There is no allocator. The caller names one address, everything is laid out
 * behind it, and the result is the number of bytes used:
 *
 *     Actor (0x1728) | nodes (0xB0 each) | clip table | clip lengths | event table | packets | companion |
 *     props: nodes, matrices, packets | two shadow chains
 *
 * Each part starts where the one before it ended, rounded up to 4 bytes. `p` is that running end.
 * The model file's node count is its first word, so 24 nodes take 24 * 0xB0 = 0x1080 bytes.
 */
#include "dancer.h"

#define CHARACTERS 19
typedef void (*ActorFn)(Actor *actor);
typedef struct { void *slot[12]; } TexRows;             /* one group of a character's texture records */

extern TexRows *CharTexSlots[2][CHARACTERS];            /* 800548CC [side][id] texture records */
extern ActorFn g_CharSetup[2][CHARACTERS];              /* 80054964 [side][id] the overlay names the actor's nodes */
extern ActorFn g_CharInit[2][CHARACTERS];               /* 800549FC [side][id] the overlay starts the actor */
extern Actor *g_DancerObjects[2][2];                    /* 80060E30 [side][0 dancer, 1 companion] */
extern s16 g_GameType;                                  /* 8005E6A4 5 = ending */
extern Node *g_PropNodesP1;                             /* 80060E20 the props' nodes, 0 = none */
extern Node *g_PropNodesP2;                             /* 80060E28 */
extern TexRows g_EndingTexRows[5];                      /* 800547AC */

u32  Archive_GetChild(void *package, int index, s32 **child);   /* 8001F8CC returns the size */
u32  ClipList_Append(void *clips, u8 **list);           /* 800123E8 (clip_list.c): returns the number of clips */
void ClipList_BuildLengths(Actor *actor);               /* 80012418 (clip_list.c) */
void ClipList_BuildEvents(u8 **list, ClipDesc **events, u32 count);     /* 80012490 (clip_list.c) */
u8  *Model_LinkNodes(s32 *model, Node *nodes);          /* 80022170 (model_tree.c): returns the first node's record */
u8  *Model_LoadNode(Node *node, u8 *record, int prop);  /* 80022290 (model_load.c): returns the next record */
MATRIX *ModelNode_InitMatrices(Node *node, MATRIX *m);  /* 80022578 (model_tree.c): returns the next free matrix */
u8  *Model_BuildPackets(Node *node, void *textures, u8 *p, int buffer);         /* 8002254C (model_tree.c) */
u8  *Shadow_BuildPrims(u8 *p, u32 **tail);              /* 80022674 (shadow_prims.c) */
/* a companion is set up by its own character's overlay code, which is part of this overlay too */
void Pander_CompanionInit_P1(Actor *actor);             /* 801CF6B0 */
void Pander_CompanionInit_P2(Actor *actor);             /* 801D6D04 */
void Columbo_CompanionInit_P1(Actor *actor);            /* 801CED3C */
void Columbo_CompanionInit_P2(Actor *actor);            /* 801D6390 */

#define ALIGN4(p) (((u32)(p) + 3) & ~3)

/* ------------------------------------------------------------------------ */
/* 80030704  Actor_LoadCompanion                         Confirmed           */
/* The second actor of a pair, built at `mem` from the package's next child. */
/* It uses the dancer's clips and stays inactive until the overlay shows it. */
u32 Actor_LoadCompanion(void *textures, int side, u32 mem, Actor **pair, u32 packed, void *package, int *child)
{
    s32 *data;
    s32 *model;
    Actor *actor;
    Node *node;
    MATRIX *m;
    u8 *record;
    u8 *cur;
    u32 p;
    u32 i;
    u32 count;
    u32 n;
    void *clips;

    Archive_GetChild(package, (*child)++, &data);
    i = 0;
    p = ALIGN4(mem);
    model = data;
    clips = pair[0]->clips;
    actor = (Actor *)p;
    actor->kind = packed & 31;
    actor->costume = packed >> 5;
    p = ALIGN4(actor + 1);
    actor->side = side + 2;
    actor->model = model;
    n = *model;
    actor->nodes = (Node *)p;
    p += n * sizeof(Node);
    p = ALIGN4(p);
    actor->clips = clips;
    actor->clip_data = (u8 **)p;
    count = ClipList_Append(clips, (u8 **)p);
    p += count * 4;
    actor->clip_len = (u16 *)p;
    p += count * 2;
    p = ALIGN4(p);
    actor->clip_desc = (ClipDesc **)p;
    p += count * 4;
    actor->clip_count = count;
    ClipList_BuildLengths(actor);
    ClipList_BuildEvents(actor->clip_data, actor->clip_desc, actor->clip_count);

    m = actor->pose;
    record = Model_LinkNodes(model, actor->nodes);
    for (node = actor->nodes; node != 0; node = node->next) {
        record = Model_LoadNode(node, record, 0);
        if (i < 2)
            m = ModelNode_InitMatrices(node, m);
        i++;
    }
    for (i = 0; i < 30; i++)
        actor->channel[i] = 0xFF;

    switch (actor->kind) {
    case 12:
        if (side == 0)
            Columbo_CompanionInit_P1(actor);
        else
            Columbo_CompanionInit_P2(actor);
        break;
    case 6:
        if (side == 0)
            Pander_CompanionInit_P1(actor);
        else
            Pander_CompanionInit_P2(actor);
        break;
    default:
        g_CharSetup[side][actor->kind](actor);
        break;
    }

    actor->packets = (u8 *)p;
    cur = (u8 *)p;
    for (node = actor->nodes; node != 0; node = node->next)
        cur = Model_BuildPackets(node, textures, cur, 0);
    for (node = actor->nodes; node != 0; node = node->next)
        cur = Model_BuildPackets(node, textures, cur, 1);
    p = (u32)cur;

    actor->active = 0;
    actor->shown_a = 1;
    actor->shown_b = 1;
    actor->posed = 0;
    *(u32 *)actor->sampler = 0;
    actor->key_clip[1] = 0;
    actor->key_clip[0] = 0;
    actor->squash = 0x1000;
    actor->unk_154A[0] = 0;
    actor->unk_154A[1] = 0;
    pair[1] = actor;
    actor->shadow_packets[0] = (u8 *)p;
    p = (u32)Shadow_BuildPrims((u8 *)p, &actor->shadow[0]);
    actor->shadow_packets[1] = (u8 *)p;
    p = (u32)Shadow_BuildPrims((u8 *)p, &actor->shadow[1]);
    return p - mem;
}

/* ------------------------------------------------------------------------ */
/* 80030A4C  Actor_LoadModelPackage                      Confirmed           */
/* packed = character id + (costume << 5); child = the package's first child */
/* to use. Returns the bytes used from the actor's address on.               */
/* NONMATCHING 511/616: same size and instructions; the matrix pointer, the node and the counter sit in s0, s2, s4 in   */
/* retail and in s4, s0, s2 here, and two stack slots are swapped. 10,600 source variants did not change that.            */
u32 Actor_LoadModelPackage(u32 packed, int side, Actor *actor, Actor **pair, void *package, int child)
{
    s32 *data;
    s32 *model;
    TexRows *textures;
    Node *node, *next;
    MATRIX *m;
    u8 *cur;
    u32 p;
    u32 i;
    u32 count;
    int props;

    Archive_GetChild(package, child++, &data);
    model = data;
    Archive_GetChild(package, child++, &data);
    actor->kind = packed & 31;
    actor->costume = packed >> 5;
    actor->model = model;
    actor->side = side;
    i = *model;
    p = ALIGN4(actor + 1);
    actor->nodes = (Node *)p;
    p += i * sizeof(Node);
    p = ALIGN4(p);
    actor->clip_data = (u8 **)p;
    actor->clips = data;
    count = ClipList_Append(actor->clips, (u8 **)p);
    p += count * 4;
    actor->clip_len = (u16 *)p;
    p += count * 2;
    p = ALIGN4(p);
    actor->clip_desc = (ClipDesc **)p;
    p += count * 4;
    actor->clip_count = count;
    ClipList_BuildLengths(actor);
    i = 0;
    ClipList_BuildEvents(actor->clip_data, actor->clip_desc, actor->clip_count);

    cur = Model_LinkNodes(model, actor->nodes);
    m = actor->pose;
    for (node = actor->nodes; node != 0; node = node->next) {
        cur = Model_LoadNode(node, cur, 0);
        if (i < 2)
            m = ModelNode_InitMatrices(node, m);
        i++;
    }
    for (i = 0; i < 30; i++)
        actor->channel[i] = 0xFF;

    g_CharSetup[side][actor->kind](actor);
    actor->packets = (u8 *)p;
    cur = (u8 *)p;
    textures = CharTexSlots[side][actor->kind];
    if (actor->kind == 18 && g_DancerObjects[0][0]->kind == 0) {
        /* id 18 as Heat's host: two more groups of texture curs than the table has */
        TexRows *rows = textures;
        textures = g_EndingTexRows;
        textures[0] = rows[0];
        textures[1] = rows[1];
        textures[2] = rows[2];
        textures[3] = rows[0];
        textures[4] = rows[1];
    }
    for (node = actor->nodes; node != 0; node = node->next)
        cur = Model_BuildPackets(node, textures, cur, 0);
    for (node = actor->nodes; node != 0; node = node->next)
        cur = Model_BuildPackets(node, textures, cur, 1);
    p = (u32)cur;
    if (actor->kind == 18) {                            /* the third tree: a chain of parts, drawn one by one */
        for (node = actor->nodes->next->next; node != 0; node = next) {
            next = node->child;
            node->child = 0;
        }
    }

    actor->active = 1;
    actor->shown_a = 1;
    actor->shown_b = 1;
    actor->posed = 0;
    *(u32 *)actor->sampler = 0;
    actor->key_clip[1] = 0;
    actor->key_clip[0] = 0;
    actor->squash = 0x1000;
    actor->unk_154A[0] = 0;
    actor->unk_154A[1] = 0;
    pair[0] = actor;

    switch (actor->kind) {                              /* the pairs */
    case 5:                                             /* Shorty and Columbo */
        p += Actor_LoadCompanion(textures, side, p, pair, actor->costume << 5 | 12, package, &child);
        break;
    case 6:                                             /* Pander */
        p += Actor_LoadCompanion(textures, side, p, pair, actor->costume << 5 | 6, package, &child);
        break;
    case 10:                                            /* Capoeira */
        p += Actor_LoadCompanion(textures, side, p, pair, actor->costume << 5 | 10, package, &child);
        g_CharInit[side][10](pair[1]);
        for (node = pair[1]->nodes->next; node != 0; node = next) {
            next = node->child;
            node->child = 0;
        }
        pair[1]->active = 1;
        break;
    case 14:                                            /* Chichi and Sally */
        p += Actor_LoadCompanion(textures, side, p, pair, actor->costume << 5 | 14, package, &child);
        g_CharInit[side][14](pair[1]);
        for (node = pair[1]->nodes->next; node != 0; node = next) {
            next = node->child;
            node->child = 0;
        }
        pair[1]->active = 1;
        break;
    default:
        pair[1] = 0;
        break;
    }
    for (node = actor->nodes->next; node != 0; node = next) {
        next = node->child;
        node->child = 0;
    }

    props = 0;
    if (g_GameType == 5) {
        props = actor->kind == 18;
    } else {
        if (actor->kind == 3 || actor->kind == 5 || actor->kind == 4 || actor->kind == 12 || actor->kind == 11
            || actor->kind == 10 || actor->kind == 8 || actor->kind == 9 || actor->kind == 16 || actor->kind == 14)
            props = 1;
        else if (actor->kind == 7 || actor->kind == 15)
            props = 2;
    }
    if (props > 0) {
        Node *nodes, *second;

        Archive_GetChild(package, child++, &data);
        model = data;
        i = *model * props;
        nodes = (Node *)p;
        p += i * sizeof(Node);
        m = (MATRIX *)p;
        p += i * sizeof(MATRIX);
        cur = Model_LinkNodes(model, nodes);
        for (node = nodes; node != 0; node = node->next) {
            cur = Model_LoadNode(node, cur, 1);
            m = ModelNode_InitMatrices(node, m);
        }
        if (props >= 2) {                               /* the same model again, behind the first */
            second = nodes + i / props;
            cur = Model_LinkNodes(model, second);
            for (node = second; node != 0; node = node->next) {
                cur = Model_LoadNode(node, cur, 1);
                m = ModelNode_InitMatrices(node, m);
            }
            nodes->next = second;
        }
        cur = (u8 *)p;
        for (node = nodes; node != 0; node = node->next)
            cur = Model_BuildPackets(node, textures, cur, 0);
        for (node = nodes; node != 0; node = node->next)
            cur = Model_BuildPackets(node, textures, cur, 1);
        p = (u32)cur;
        if (side == 0)
            g_PropNodesP1 = nodes;
        else
            g_PropNodesP2 = nodes;
    } else {
        if (side == 0)
            g_PropNodesP1 = 0;
        else
            g_PropNodesP2 = 0;
    }

    actor->shadow_packets[0] = (u8 *)p;
    p = (u32)Shadow_BuildPrims((u8 *)p, &actor->shadow[0]);
    actor->shadow_packets[1] = (u8 *)p;
    p = (u32)Shadow_BuildPrims((u8 *)p, &actor->shadow[1]);
    g_CharInit[side][actor->kind](actor);
    return p - (u32)actor;
}
