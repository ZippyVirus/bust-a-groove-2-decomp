/*
 * replay_reset.c -- Match_ReplayReset (Main Executable 80031E70, 1036 B). RETRY calls it, and it is the second path
 * into every character overlay's Setup routine (CharOverlay_Setup[side][id], 800549FC).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/replay_reset.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Per side whose dancer exists (character byte != 0xFF): the dancer's pose state goes back to its loaded rest pose
 * (flags 1,1,1,0; timers 0; scale 0x1000; the rest translation and the identity rotation twice; the root position),
 * then Actor_ResetPoseB (80019D18); the character's per-model scale rows go back to 0x1000 (three characters keep two
 * fixed rows, two one fixed row, the rest the row their +0x80A byte selects); the companion of the side named by the
 * dancer's +5 byte gets its row reset too; the side's own companion gets the same pose reset (without byte 0); then
 * the character overlay's Setup runs again. Finally the stage objects reset (80031C1C, 8002F0E8) and the stage's
 * INIT (g_StageInitTable[stage kind]) runs again at the current arena cursor.
 */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

typedef void (*ActorFn)(u8 *actor);
typedef void (*StageInitFn)(u32 cursor);

extern u8 *g_DancerObjects[4];          /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern u32 g_IdentityRotation[4];       /* 80052030 copied twice into each actor (rest rotation) */
#define CHAR_ROWS 19
extern ActorFn CharOverlay_Setup[2][CHAR_ROWS];   /* 800549FC [side byte][character] */
extern StageInitFn g_StageInitTable[];  /* 80055F98 [stage kind] */
extern u8 *g_StageObject;               /* 8008A2C8 byte 0 = stage kind */
extern u32 g_ArenaCursor;               /* 8008A300 */
extern u32 g_UnknownE6CC;               /* 8005E6CC */
extern u8  g_MatchMusicStarted;         /* 8005F7C8 */

void Frame_ResetGraphics(void);         /* 8002CA20 */
void Actor_ResetPoseB(u8 *actor);       /* 80019D18 */
void Model_ResetRowScale(u8 *row);      /* 80031E50: row +8, +0xC, +0x10 = 0x1000 */
void Stage_ResetObjects(void);          /* 80031C1C */
void Stage_ResetObject(u8 *stage);      /* 8002F0E8 */

#define W(a, o) (*(u32 *)((a) + (o)))

static void reset_pose(u8 *a, int with_flag0)
{
    u32 r0 = W(a, 0x1514), r1 = W(a, 0x1518), r2 = W(a, 0x151C), r3 = W(a, 0x1520);
    if (with_flag0)
        a[0] = 1;
    a[1] = 1;
    a[2] = 1;
    a[3] = 0;
    W(a, 0x830) = 0;
    W(a, 0x1498) = 0;
    W(a, 0x1494) = 0;
    *(u16 *)(a + 0x1544) = 0x1000;
    a[0x154A] = 0;
    a[0x154B] = 0;
    W(a, 0x14E4) = r0; W(a, 0x14E8) = r1; W(a, 0x14EC) = r2; W(a, 0x14F0) = r3;
    W(a, 0x14F4) = g_IdentityRotation[0]; W(a, 0x14F8) = g_IdentityRotation[1];
    W(a, 0x14FC) = g_IdentityRotation[2]; W(a, 0x1500) = g_IdentityRotation[3];
    W(a, 0x1504) = g_IdentityRotation[0]; W(a, 0x1508) = g_IdentityRotation[1];
    W(a, 0x150C) = g_IdentityRotation[2]; W(a, 0x1510) = g_IdentityRotation[3];
    W(a, 0x14B8) = W(a, 0x1524);
    W(a, 0x14BC) = W(a, 0x1528);
    W(a, 0x14C0) = W(a, 0x152C);
}

static void reset_row(u8 *a)
{
    Model_ResetRowScale((u8 *)W(a, 0x28) + a[0x80A] * 0xB0);
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 4 of 259 words, 460 bytes shorter;
 * open: no exact form found yet. */
void Match_ReplayReset(void)
{
    int s;
    Frame_ResetGraphics();
    for (s = 0; s < 2; s++) {
        u8 *a = g_DancerObjects[s * 2], *c;
        if (a[4] == 0xFF)
            continue;
        reset_pose(a, 1);
        Actor_ResetPoseB(a);
        switch (a[4]) {                                 /* 80031FAC */
        case 8:
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x840);
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x1130);
            break;
        case 11:
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x8F0);
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x1080);
            break;
        case 17:
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x790);
            break;
        case 13:
            Model_ResetRowScale((u8 *)W(a, 0x28) + 0x2C0);
            break;
        default:
            reset_row(a);
            break;
        }
        c = g_DancerObjects[a[5] * 2 + 1];              /* 80032090: the companion of the side byte's side */
        if (c != 0)
            reset_row(c);
        c = g_DancerObjects[s * 2 + 1];                 /* 800320D4: this side's companion */
        if (c != 0) {
            reset_pose(c, 0);
            Actor_ResetPoseB(g_DancerObjects[s * 2 + 1]);
        }
        CharOverlay_Setup[a[5]][a[4]](a);               /* 800321AC */
    }
    Stage_ResetObjects();
    Stage_ResetObject(g_StageObject);
    g_StageInitTable[*g_StageObject](g_ArenaCursor);
    g_UnknownE6CC = 0;
    g_MatchMusicStarted = 0;
}
