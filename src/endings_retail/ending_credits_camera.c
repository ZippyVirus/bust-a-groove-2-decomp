/*
 * ending_credits_camera.c -- which camera shows the dancers during the staff roll (BUST2.BIN entry 3, 8008F6C0).
 * Retail reconstruction, 2026-12-29.
 *
 *   80094328  Ending_PlanCreditShots   choose the shots of the whole roll before it starts
 *   80094808  Ending_PickShot          the next shot of a pool that may follow the last one
 *   800948D4  Ending_ShufflePool       Fisher-Yates
 *
 * A shot is a camera path of the studio plus a length in bars (4 beats). The plan is a list of {shot, bar}. It is made
 * from a fixed row of bytes: below 0x20 a pool number (a pool holds shots of one length), from 0x20 one of five fixed
 * shots, from 0x40 a shot number + 0x40. Example: 0x55 = shot 21 at bar 2, one bar; 0x56 = shot 22 at bar 3, one bar;
 * 2 = pool 2, shot 2 or 6 at bar 4, four bars; 0 = pool 0 at bar 8, two bars.
 * Ending_Update plays it: at the first beat of a bar whose number has come it starts the path so that it lasts `play`
 * bars, and with `follow` the camera moves with the winner (80093968..80093AE8, inside that routine).
 */
#include "bag2_select_externals.h"

typedef struct {
    s32 path;                   /* number in the studio's camera set */
    s8 play;                    /* bars the path is stretched over */
    s8 bars;                    /* bars until the next shot */
    s8 follow;                  /* 1: eye and target move with the winner */
    s8 wide;                    /* 1: a still, wide view; never two of them in a row */
} CreditShot;

typedef struct { s16 shot, bar; } ShotCue;
typedef struct { s16 *shots; s16 count, last, bars; } ShotPool;

extern s32 g_SelChar[2];                /* 8005FB90 */
extern int rand(void);                  /* 8004B5DC */
extern CreditShot g_CreditShots[];      /* 8009980C: 29 shots */
extern ShotCue g_CreditShotPlan[];      /* 801C98A8 */
extern ShotCue *g_CreditShotCue;        /* 801C9E88: the next one to play */

void Ending_ShufflePool(s16 *shots, s16 count);
s32 Ending_PickShot(s32 lastPath, s16 lastWide, ShotPool *pool, s16 pander);

void Ending_PlanCreditShots(void)                                       /* 80094328 */
{
    s16 pander = 0;
    s16 bar = 2;
    CreditShot *last = &g_CreditShots[25];
    ShotCue *cue = g_CreditShotPlan;
    s16 a[3] = {10, 11, 12};
    s16 b[4] = {13, 14, 15, 16};
    s16 c[2] = {2, 6};
    s16 d[4] = {25, 26, 27, 28};
    s16 e[3] = {1, 5, 9};
    s16 f[2] = {3, 7};
    s16 g[3] = {0, 4, 8};
    s16 h[2] = {23, 24};
    s8 plan[23] = {0x55, 0x56, 2, 0, 1, 6, 0x20, 0x22, 0x24, 4, 0, 0, 1, 1, 5, 0x20, 0x23, 0x21, 1, 1, 6, 2, -1};
    s8 panderPlan[19] = {0x55, 0x56, 2, 0, 1, 7, 3, 4, 0, 0, 1, 1, 5, 0, 0, 3, 7, 2, -1};
    ShotPool pools[8] = {{a, 3, -1, 2}, {b, 4, -1, 2}, {c, 2, -1, 4}, {d, 4, -1, 4},
                         {e, 3, -1, 8}, {f, 2, -1, 8}, {g, 3, -1, 14}, {h, 2, -1, 16}};
    s8 *p;
    s16 i;

    for (i = 0; i < 8; i++) Ending_ShufflePool(pools[i].shots, pools[i].count);
    p = plan;
    if (g_SelChar[g_ActiveSide] == 6) {
        pander = 1;
        p = panderPlan;
    }
    for (; *p >= 0; p++) {
        s32 shot = 0;

        if (*p & 0x40) {
            shot = (s16)(*p - 0x40);
        } else if (*p & 0x20) {
            switch ((s8)(*p - 0x20)) {
            case 0: shot = 10; break;
            case 1: shot = 11; break;
            case 2: shot = 17; break;
            case 3: shot = 18; break;
            case 4: shot = 15; break;
            }
        } else {
            shot = Ending_PickShot(last->path, last->wide, &pools[*p], pander);
        }
        cue->shot = shot;
        cue->bar = bar;
        bar += g_CreditShots[shot].bars;
        last = &g_CreditShots[shot];
        cue++;
    }
    cue->shot = 19;
    cue->bar = 84;
    cue++;
    cue->shot = -1;
    cue->bar = -1;
    g_CreditShotCue = g_CreditShotPlan;
}

s32 Ending_PickShot(s32 lastPath, s16 lastWide, ShotPool *pool, s16 pander)     /* 80094808 */
{
    s32 found = 0;

    do {
        CreditShot *shot;

        pool->last++;
        if (pool->last >= pool->count) pool->last = 0;
        shot = &g_CreditShots[pool->shots[pool->last]];
        if ((!pander || shot->path != 19) && shot->path != lastPath && (!lastWide || shot->wide != lastWide)) found = 1;
    } while (!found);
    return pool->shots[pool->last];
}

void Ending_ShufflePool(s16 *shots, s16 count)                          /* 800948D4 */
{
    s16 i;

    for (i = count - 1; i > 0; i--) {
        s16 j = rand() % i;
        s16 t = shots[i];

        shots[i] = shots[j];
        shots[j] = t;
    }
}
