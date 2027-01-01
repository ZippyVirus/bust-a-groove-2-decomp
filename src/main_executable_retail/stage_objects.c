/*
 * stage_objects.c -- the stage's objects back to their start, and the calls into the stage's own code (Main Executable
 * 8002F0BC..8002F1EB, 800316EC, 80031C1C..80031E4F).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/stage_objects.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * Every stage kind (0..12) has its own overlay with an INIT and an UPDATE routine, found through two tables by the kind byte.
 * Stage_RunInit runs INIT once after a load: INIT takes working memory from the cursor it is given and returns where it stopped, and
 * the caller moves the arena on by the difference. Example: cursor 80140000, INIT takes 0x1200 bytes, result 0x1200.
 */

typedef unsigned char  u8;
typedef signed char    s8;
typedef short          s16;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    SVECTOR rot;                        /* +0x00 */
    VECTOR scale;                       /* +0x08 */
    s32 trans[4];                       /* +0x18 */
    MATRIX *matrix;                     /* +0x28 */
    u8 rest[0x84];
} Node;

typedef struct { u32 offset; u16 length; } Clip;

typedef struct StageRecord {
    u8 kind;                            /* +0x00 */
    u8 objects;                         /* +0x01 root objects */
    u8 nodes;                           /* +0x02 model nodes */
    u8 pad_03;
    u16 scale;                          /* +0x04 */
    u8 *object_nodes;                   /* +0x08 */
    u8 *visible;                        /* +0x0C */
    s16 *node_a;                        /* +0x10 per node */
    u8 *node_b;                         /* +0x14 per node: 1 = drawn (stage_visibility.c) */
    u32 *model;                         /* +0x18 */
    u32 clip_end;                       /* +0x1C */
    Node *node;                         /* +0x20 */
    MATRIX *node_matrix;                /* +0x24 */
    MATRIX *object_matrix;              /* +0x28 */
    VECTOR *object_pos;                 /* +0x2C */
    u8 *object_record;                  /* +0x30 */
    MATRIX rig;                         /* +0x34 the whole stage's matrix */
    s16 rig_angle[3];                   /* +0x54 Likely */
    u8 unk_5A[0x46];
    s32 cameras;                        /* +0xA0 */
    u32 *camera_list;                   /* +0xA4 */
    u32 clips;                          /* +0xA8 */
    Clip **clip_list;                   /* +0xAC */
    s16 *clip_length;                   /* +0xB0 */
} StageRecord;

extern const MATRIX g_IdentityMatrix;   /* 80052000 */
extern void (*g_StageUpdateTable[])(StageRecord *stage);        /* 80052F10 by stage kind */
extern u8 *(*g_StageInitTable[])(u8 *cursor);   /* 80055F98 by stage kind */
extern s32 g_DrawClearBackground;       /* 8005E6B4 */
extern u8  g_8005FB70;                  /* 8005FB70 Unknown: cleared here */
extern s8  g_SectionNoRow;              /* 8005FB72 (Speculative) */
extern StageRecord *g_StageObject;      /* 8008A2C8 */
extern u8 *g_StageWorkBase;             /* 8008A300 */

void Copy32Bytes(void *dst, const void *src);   /* 8001F0C8 */
void RotMatrixZYX(SVECTOR *r, MATRIX *m);       /* 8001EEF8 */
void SetFarColor(s32 r, s32 g, s32 b);          /* 8004605C */
void SetFogNearFar(s32 near, s32 far, s32 h);   /* 8004513C */
void StageEvent_Reset(void);                    /* 8002F528 */

/* ------------------------------------------------------------------------ */
/* 8002F0BC  Stage_SetRigMatrix                          Confirmed           */
void Stage_SetRigMatrix(MATRIX *m)
{
    Copy32Bytes(&g_StageObject->rig, m);
}

/* ------------------------------------------------------------------------ */
/* 8002F0E8  Stage_ResetObjectMatrices                   Confirmed           */
/* Every root object: not turned, at the place its file gives.               */
void Stage_ResetObjectMatrices(StageRecord *stage)
{
    s32 i;

    for (i = 0; i < stage->objects; i++) {
        Copy32Bytes(&stage->object_matrix[i], &g_IdentityMatrix);
        stage->object_matrix[i].t[0] = stage->object_pos[i].vx;
        stage->object_matrix[i].t[1] = stage->object_pos[i].vy;
        stage->object_matrix[i].t[2] = stage->object_pos[i].vz;
    }
}

/* ------------------------------------------------------------------------ */
/* 8002F1A8  Stage_RunUpdate                             Confirmed           */
void Stage_RunUpdate(void)
{
    g_StageUpdateTable[g_StageObject->kind](g_StageObject);
}

/* ------------------------------------------------------------------------ */
/* 800316EC  Stage_CopyClipLengths                       Confirmed           */
void Stage_CopyClipLengths(StageRecord *stage)
{
    u32 i;

    for (i = 0; i < stage->clips; i++)
        stage->clip_length[i] = stage->clip_list[i]->length;
}

/* ------------------------------------------------------------------------ */
/* 80031C1C  Stage_ResetObjects                          Confirmed           */
void Stage_ResetObjects(void)
{
    Node *node;
    s32 i;

    g_DrawClearBackground = 1;
    SetFarColor(0, 0, 0);
    SetFogNearFar(0xC48, 0x1060, 0x60);
    for (i = 0; i < g_StageObject->nodes; i++)
        g_StageObject->node_a[i] = 0;
    for (i = 0; i < g_StageObject->nodes; i++) {
        node = &g_StageObject->node[i];
        RotMatrixZYX(&node->rot, node->matrix);
        node->matrix->t[0] = node->trans[0];
        node->matrix->t[1] = node->trans[1];
        node->matrix->t[2] = node->trans[2];
    }
    for (i = 0; i < g_StageObject->nodes; i++)
        g_StageObject->node_b[i] = 1;
    Copy32Bytes(&g_StageObject->rig, &g_IdentityMatrix);
    g_StageObject->rig_angle[0] = g_StageObject->rig_angle[1] = g_StageObject->rig_angle[2] = 0;
    g_8005FB70 = 0;
    g_SectionNoRow = 0;
    StageEvent_Reset();
}

/* ------------------------------------------------------------------------ */
/* 80031DE0  Stage_RunInit                               Confirmed           */
/* Returns the number of bytes the stage's INIT took from the cursor.        */
s32 Stage_RunInit(u8 *cursor)
{
    g_StageWorkBase = cursor;
    Stage_ResetObjects();
    Stage_ResetObjectMatrices(g_StageObject);
    return g_StageInitTable[g_StageObject->kind](cursor) - cursor;
}
