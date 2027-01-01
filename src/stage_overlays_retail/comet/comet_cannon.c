/*
 * comet_cannon.c -- the two smoke cannons of BAG2 Comet's stage (model nodes 13 and 17; BUST2.BIN entry 233 item 0).
 * Retail reconstruction.
 *
 *   801DCFE8  CometCannon_InitPuff     a puff at the muzzle, aimed at a dancer
 *   801DD280  CometCannon_Step         swing, turn to the middle, fire
 *   801DD65C  CometCannon_StepPuff
 *   801DD790  CometCannon_DrawPuff
 *
 * The barrels sway by shearing: only one number of the node's 3x3 matrix changes, with the cosine of an angle that runs
 * through 0..0x1000. On the cue both angles run on until they are near 0x800, and then each cannon fires 25 puffs. A puff
 * flies towards the dancer of its side: direction = (dancer - muzzle), turned by a small random angle on each axis, times
 * a random 60 to 179. That is a speed in 20.12 fixed point; each frame takes 1/128 of it off.
 */
#include "comet_stage.h"

extern s16 g_CometCannonAngle[2];           /* 801E3E7C */
extern s8 g_CometCannonAimed[2];            /* 801E3E84 */
extern s32 g_CometCannonSpeed;              /* 801E3E88: 100 */

typedef struct {                /* a dancer, as far as this file reads it */
    u8 pad00[0x28];
    StageNode *node;            /* +0x28 its bones */
    u8 pad2c[0x7DF];
    u8 nodeB;                   /* +0x80B the bone the cannons aim at */
} DancerActor;
extern DancerActor *g_DancerObjects[2][2];  /* 80060E30 [side][0 dancer, 1 companion] */

#define NEAR_MIDDLE(a) ((u16)((a) - 0x801) < 0xFB)

void CometCannon_InitPuff(CometPuff *p, s32 side)                       /* 801DCFE8 */
{
    MATRIX turn;
    SVECTOR aim;
    VECTOR way;
    VECTOR muzzle = { 0, 0x910, 0xAF0, 0 };
    VECTOR start, goal;
    StageNode *n;
    DancerActor *dancer;
    u8 bone;
    s32 speed;

    p->unused08 = 0;
    p->shade = 0x5A;
    p->unused20 = 0;
    p->frame = 0;
    p->age = 0;
    p->done = 0;
    p->shots = 0;
    if (side == 0) {
        n = NODE(13);
        muzzle.vx -= 0x578;
    } else {
        n = NODE(17);
        muzzle.vx += 0x578;
    }
    ApplyMatrixLV(&n->world, &muzzle, &start);
    start.vx += n->world.t[0];
    start.vy += n->world.t[1];
    start.vz += n->world.t[2];
    p->pos.vx = start.vx;
    p->pos.vy = start.vy;
    p->pos.vz = start.vz;
    dancer = g_DancerObjects[0][0];
    bone = dancer->nodeB;
    goal.vx = dancer->node[bone].world.t[0];
    goal.vy = dancer->node[bone].world.t[1];
    goal.vz = dancer->node[bone].world.t[2];
    way.vx = goal.vx - p->pos.vx;
    way.vy = goal.vy - p->pos.vy;
    way.vz = goal.vz - p->pos.vz;
    speed = rand() % 120 + 60;
    aim.vx = (0x4000 - rand()) >> 6;
    aim.vy = (0x4000 - rand()) >> 6;
    aim.vz = (0x4000 - rand()) >> 6;
    RotMatrix(&aim, &turn);
    ApplyMatrixLV(&turn, &way, &p->vel);
    p->vel.vx *= speed;
    p->vel.vy *= speed;
    p->vel.vz *= speed;
    p->delay = rand() % 60 + 1;
}

void CometCannon_Step(void)                                             /* 801DD280 */
{
    s32 i, k;

    g_StageObject->local[13].m[0][2] = g_SinTable[0x1000 - g_CometCannonAngle[0]] * 425 >> 10;
    g_StageObject->local[17].m[0][2] = g_SinTable[g_CometCannonAngle[0]] * 375 >> 10;
    g_StageObject->local[13].m[1][2] = g_SinTable[0x1400 - g_CometCannonAngle[1]] * 425 >> 10;
    g_StageObject->local[17].m[1][2] = g_SinTable[g_CometCannonAngle[1] + 0x400] * 375 >> 10;
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    switch (g_CometCannonState) {
    case 0:
    case 3:
        g_CometCannonAimed[0] = 0;
        g_CometCannonAimed[1] = 0;
        g_CometCannonAngle[0] += g_FrameStep * 100;
        g_CometCannonAngle[1] += g_CometCannonSpeed * g_FrameStep;
        break;
    case 1:
        if (!NEAR_MIDDLE(g_CometCannonAngle[0])) g_CometCannonAngle[0] += g_FrameStep * 100;
        else g_CometCannonAimed[0] = 1;
        if (!NEAR_MIDDLE(g_CometCannonAngle[1])) g_CometCannonAngle[1] += g_CometCannonSpeed * g_FrameStep;
        else g_CometCannonAimed[1] = 1;
        if (g_CometCannonAimed[0] == 1 && g_CometCannonAimed[1] == 1) {
            for (i = 0; i < 2; i++)
                for (k = 0; k < 25; k++) CometCannon_InitPuff(&g_CometPuffs[i][k], i);
            g_CometCannonState = 2;
        }
        break;
    case 2:
        for (i = 0; i < 2; i++)
            for (k = 0; k < 25; k++) {
                if (!g_PauseFlag) CometCannon_StepPuff(&g_CometPuffs[i][k], i);
                else CometCannon_DrawPuff(&g_CometPuffs[i][k]);
            }
        break;
    }
    if (g_CometCannonAngle[0] > 0x1000) g_CometCannonAngle[0] = 0;
    if (g_CometCannonAngle[1] > 0x1000) g_CometCannonAngle[1] = 0;
}

void CometCannon_StepPuff(CometPuff *p, s32 side)                       /* 801DD65C */
{
    p->delay -= g_FrameStep;
    if (p->delay > 0) return;
    p->pos.vx += p->vel.vx >> 12;
    p->pos.vy += p->vel.vy >> 12;
    p->pos.vz += p->vel.vz >> 12;
    p->pos.vz += 50;
    p->vel.vx = p->vel.vx * 32 >> 5;
    p->vel.vy = p->vel.vy * 32 >> 5;
    p->vel.vz = p->vel.vz * 32 >> 5;
    p->shade -= g_FrameStep * 2;
    if (p->shade < 0) {
        p->shade = 0;
        p->done = 1;
        p->shots++;
        if (p->shots > 24) g_CometCannonState = 3;
    }
    p->age += g_FrameStep;
    p->frame = p->age >> 2;
    if (p->frame > 15) p->frame = 15;
    CometCannon_DrawPuff(p);
}

void CometCannon_DrawPuff(CometPuff *p)                                 /* 801DD790 */
{
    if (p->delay <= 0 && p->done == 0)
        Sprite3D_DrawFT4(p->shade, p->shade, p->shade, &p->pos, g_EffectSheets[0].u + g_CometSmokeRects[p->frame].u,
                         g_EffectSheets[0].v + g_CometSmokeRects[p->frame].v, g_EffectSheets[3].clut + 0x2C0,
                         (s16)(g_EffectSheets[0].u + g_CometSmokeRects[p->frame].w),
                         (s16)(g_EffectSheets[0].v + g_CometSmokeRects[p->frame].h), g_EffectSheets[0].tpage, 0x100, 2,
                         g_OrderingTable);
}
