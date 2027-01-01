/*
 * replay_reset.c -- Match_ReplayReset (Main Executable 80031E70, 1036 B, and its nested Model_ResetRowScale 80031E50). RETRY calls it, and it is the second path
 * into every character overlay's Setup routine (CharOverlay_Setup[side][id], 800549FC).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/replay_reset.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Per side whose dancer exists (character byte != 0xFF): the dancer's pose state goes back to its loaded rest pose
 * (flags 1,1,1,0; timers 0; scale 0x1000; the rest translation and the identity rotation twice; the root position),
 * then Actor_ClearEffect (80019D18); the character's per-model scale rows go back to 0x1000 (three characters keep two
 * fixed rows, two one fixed row, the rest the row their +0x80A byte selects); the companion of the side named by the
 * dancer's +5 byte gets its row reset too; the side's own companion gets the same pose reset (without byte 0); then
 * the character overlay's Setup runs again. Finally the stage objects reset (80031C1C, 8002F0E8) and the stage's
 * INIT (g_StageInitTable[stage kind]) runs again at the current arena cursor.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct Node {                   /* 0xB0 bytes, model_tree.c */
    u8 rot[8];                          /* +0x00 */
    s32 scale[4];                       /* +0x08 0x1000 = 1.0 */
    u8 rest[0x98];
} Node;

typedef struct Actor {
    u8 flag_0, flag_1, flag_2, flag_3;  /* +0x0000 */
    u8 character;                       /* +0x0004 0xFF = no dancer */
    u8 side;                            /* +0x0005 */
    u8 unk_6[0x22];
    Node *nodes;                        /* +0x0028 */
    u8 unk_2C[0x7DE];
    u8 scale_row;                       /* +0x080A the node whose scale the attacks change */
    u8 unk_80B[0x25];
    s32 timer_830;                      /* +0x0830 */
    u8 unk_834[0xC60];
    s32 timer_1494, timer_1498;         /* +0x1494 */
    u8 unk_149C[0x1C];
    s32 root[3];                        /* +0x14B8 */
    u8 unk_14C4[0x20];
    VECTOR pos;                         /* +0x14E4 */
    VECTOR rot_a, rot_b;                /* +0x14F4, +0x1504 */
    VECTOR rest_pos;                    /* +0x1514 */
    s32 rest_root[3];                   /* +0x1524 */
    u8 unk_1530[0x14];
    s16 scale;                          /* +0x1544 */
    u8 unk_1546[4];
    u8 flag_154A, flag_154B;            /* +0x154A */
} Actor;

typedef void (*ActorFn)(Actor *actor);
typedef u8 *(*StageInitFn)(u32 cursor);

extern Actor *g_DancerObjects[2][2];    /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern VECTOR g_IdentityRotation;       /* 80052030 */
#define CHAR_ROWS 19
extern ActorFn CharOverlay_Setup[2][CHAR_ROWS];   /* 800549FC [side byte][character] */
extern StageInitFn g_StageInitTable[];  /* 80055F98 [stage kind] */
extern u8 *g_StageObject;               /* 8008A2C8 byte 0 = stage kind */
extern u32 g_ArenaCursor;               /* 8008A300 */
extern u32 g_UnknownE6CC;               /* 8005E6CC */
extern u8  g_MatchMusicStarted;         /* 8005F7C8 */

void Frame_ResetGraphics(void);         /* 8002CA20 */
void Actor_ClearEffect(Actor *actor);   /* 80019D18 */
void Stage_ResetObjects(void);          /* 80031C1C */
void Stage_ResetObjectMatrices(u8 *stage);      /* 8002F0E8 */

#define SET_VECTOR(d, s) ((d).vx = (s).vx, (d).vy = (s).vy, (d).vz = (s).vz, (d).pad = (s).pad)

#define RESET_POSE(a) \
    (a)->flag_1 = 1; \
    (a)->flag_2 = 1; \
    (a)->flag_3 = 0; \
    (a)->timer_830 = 0; \
    (a)->timer_1498 = 0; \
    (a)->timer_1494 = 0; \
    (a)->scale = 0x1000; \
    (a)->flag_154A = 0; \
    (a)->flag_154B = 0; \
    (a)->pos = (a)->rest_pos; \
    SET_VECTOR((a)->rot_a, g_IdentityRotation); \
    SET_VECTOR((a)->rot_b, g_IdentityRotation); \
    (a)->root[0] = (a)->rest_root[0]; \
    (a)->root[1] = (a)->rest_root[1]; \
    (a)->root[2] = (a)->rest_root[2]

void Match_ReplayReset(void)
{
    s32 s;
    Actor *a, *c;

    void Model_ResetRowScale(Node *node)                /* 80031E50 */
    {
        node->scale[0] = 0x1000;
        node->scale[1] = 0x1000;
        node->scale[2] = 0x1000;
    }

    Frame_ResetGraphics();
    for (s = 0; s < 2; s++) {
        Actor *(*pair)[2] = g_DancerObjects;

        a = pair[s][0];
        if (a->character != 0xFF) {
            a->flag_0 = 1;
            RESET_POSE(a);
            Actor_ClearEffect(a);
            switch (a->character) {                     /* 80031FAC */
            case 8:
                Model_ResetRowScale(&a->nodes[12]);
                Model_ResetRowScale(&a->nodes[25]);
                break;
            case 11:
                Model_ResetRowScale(&a->nodes[13]);
                Model_ResetRowScale(&a->nodes[24]);
                break;
            case 17:
                Model_ResetRowScale(&a->nodes[11]);
                break;
            case 13:
                Model_ResetRowScale(&a->nodes[4]);
                break;
            default:
                Model_ResetRowScale(&a->nodes[a->scale_row]);
                break;
            }
            if (g_DancerObjects[a->side][1] != 0)       /* 80032090: the companion of the side byte's side */
                Model_ResetRowScale(&g_DancerObjects[a->side][1]->nodes[g_DancerObjects[a->side][1]->scale_row]);
            c = g_DancerObjects[s][1];                  /* 800320D4: this side's companion */
            if (c != 0) {
                RESET_POSE(c);
                Actor_ClearEffect(g_DancerObjects[s][1]);
            }
            CharOverlay_Setup[a->side][a->character](a);        /* 800321AC */
        }
    }
    Stage_ResetObjects();
    Stage_ResetObjectMatrices(g_StageObject);
    g_StageInitTable[*g_StageObject](g_ArenaCursor);
    g_UnknownE6CC = 0;
    g_MatchMusicStarted = 0;
}
