/*
 * kelly_helicopter.c -- the helicopter of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8): it comes from far
 * away, turns behind the dancers, leaves, and flies one wide circle. Object 2; nodes 4 (body), 5 (rotor), 6 (searchlight),
 * 7 and 8 (lamps), 9 (where the beam ends). Retail reconstruction.
 *
 *   801E17A0  KellyHelicopter_Step
 *   801E17F4  KellyHelicopter_Start      801E6DD0, the steps
 *   801E198C  KellyHelicopter_Aim            three times: one picture each, towards the next goal
 *   801E1B48  KellyHelicopter_Fly
 *   801E1CCC  KellyHelicopter_Turn
 *   801E1E58  KellyHelicopter_Leave
 *   801E1FF4  KellyHelicopter_Place
 *   801E20F0  KellyHelicopter_Circle
 *   801E2484  KellyHelicopter_End
 *   801E2598  KellyHelicopter_DrawLamps
 *   801E27E0  KellyHelicopter_Bob
 *   801E283C  KellyHelicopter_Steer      the speed along its nose, smoothed over two pictures
 *   801E297C  KellyHelicopter_Tilt
 *   801E29A8  KellyHelicopter_Pose
 */
#include "kelly_stage.h"

typedef s32 (*HelicopterStep)(KellyHelicopter *h);

extern HelicopterStep g_KellyHelicopterSteps[8];    /* 801E6DD0 */
extern SVECTOR g_KellyHelicopterGoals[4];   /* 801E6DF0 */
extern s32 g_KellyHelicopterBob;            /* 801E6F60 */
extern SVECTOR g_KellyHelicopterNose;       /* 801E6F64 the speed of the picture before */
extern u32 g_FrameCounter;                  /* 8006EE78 */

s32 KellyHelicopter_DrawLamps(KellyHelicopter *h);                /* 801E2598 */
s32 KellyHelicopter_Bob(KellyHelicopter *h, s32 height);          /* 801E27E0 */
s32 KellyHelicopter_Steer(KellyHelicopter *h);                    /* 801E283C */
s32 KellyHelicopter_Tilt(KellyHelicopter *h, s32 x, s32 y, s32 z);        /* 801E297C */
s32 KellyHelicopter_Pose(KellyHelicopter *h, s32 x, s32 y, s32 z);        /* 801E29A8 */

#define BODY g_StageObject->object[2]

#define TURN_ROTOR(h) {                                                                              \
    MATRIX m;                                                                                        \
    (h)->spin += 0x100;                                                                              \
    m = (h)->rotor;                                                                                  \
    RotMatrixY((h)->spin, &m);                                                                       \
    *NODE(5)->local = m;                                                                             \
}

s32 KellyHelicopter_Step(void)                                          /* 801E17A0 */
{
    g_KellyHelicopterSteps[g_KellyHelicopter.state](&g_KellyHelicopter);
    KellyHelicopter_DrawLamps(&g_KellyHelicopter);
    return 1;
}

s32 KellyHelicopter_Start(KellyHelicopter *h)                           /* 801E17F4 */
{
    SVECTOR v;

    memset(h, 0, sizeof *h);
    h->rotor = *NODE(5)->local;
    h->body = *NODE(4)->local;
    h->local = NODE(4)->local;
    g_StageObject->draw[4] = 1;
    g_StageObject->draw[5] = 1;
    setVector(&v, 0, 0, -0x300);        /* never used */
    BODY.t[0] = 0;
    BODY.t[1] = 3000;
    BODY.t[2] = 15000;
    h->speed = 300;
    h->state++;
    return 1;
}

s32 KellyHelicopter_Aim(KellyHelicopter *h)                             /* 801E198C */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    SVECTOR aim, from, to;
    s32 z;

    g_KellyHelicopterGoals[2].vx = mesh->v[24].vx >> 2;
    z = mesh->v[24].vz >> 2;
    g_KellyHelicopterGoals[3].vx = g_KellyHelicopterGoals[2].vx;
    g_KellyHelicopterGoals[3].vy = g_KellyHelicopterGoals[2].vy;
    g_KellyHelicopterGoals[2].vz = z + 0x8AC;
    g_KellyHelicopterGoals[3].vz = z + 0xDC;
    g_KellyHelicopterGoals[h->leg].vx = g_KellyHelicopterGoals[2].vx;
    h->goal = g_KellyHelicopterGoals[h->leg];
    setVector(&from, BODY.t[0], BODY.t[1], BODY.t[2]);
    setVector(&to, g_KellyHelicopterGoals[h->leg].vx, g_KellyHelicopterGoals[h->leg].vy, g_KellyHelicopterGoals[h->leg].vz);
    aim = KellyStage_Aim(&to, &from);
    KellyHelicopter_Tilt(h, aim.vz - h->rot.vz, aim.vy - h->rot.vy, aim.vx - h->rot.vx);
    KellyHelicopter_Pose(h, 0, 0xC00, 0x100);
    h->leg++;
    h->state = h->state + 1 + ((u32)(3 - h->leg) >> 31);
    SetRotMatrix(&g_CameraView);
    SetTransMatrix(&g_CameraView);
    return 1;
}

s32 KellyHelicopter_Fly(KellyHelicopter *h)                             /* 801E1B48 */
{
    TURN_ROTOR(h)
    KellyHelicopter_Steer(h);
    BODY.t[0] += h->vel.vx;
    BODY.t[1] += h->vel.vy;
    BODY.t[2] += h->vel.vz;
    if (h->speed) h->speed -= 5;
    h->state -= (u32)(BODY.t[2] - h->goal.vz) >> 31;
    return 1;
}

s32 KellyHelicopter_Turn(KellyHelicopter *h)                            /* 801E1CCC */
{
    TURN_ROTOR(h)
    KellyHelicopter_Bob(h, 20);
    KellyHelicopter_Tilt(h, 0, 0x10, 0);
    h->rot.vz = 0x100;
    KellyHelicopter_Pose(h, 0, h->rot.vy, 0x100);
    BODY.t[2] += h->vel.vz;
    h->vel.vz >>= 1;
    if (abs(0x400 - h->rot.vy) <= 20) h->state++;
    return 1;
}

s32 KellyHelicopter_Leave(KellyHelicopter *h)                           /* 801E1E58 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;

    TURN_ROTOR(h)
    KellyHelicopter_Bob(h, 10);
    h->vel.vy = 0x100 - h->rot.vz;
    BODY.t[1] += h->vel.vy;
    KellyHelicopter_Tilt(h, 0, 0, -h->rot.vz >> 7);
    KellyHelicopter_Pose(h, 0, h->rot.vy, h->rot.vz);
    h->state += (u32)((mesh->v[24].vy >> 2) - BODY.t[1]) >> 31;
    return 1;
}

s32 KellyHelicopter_Place(KellyHelicopter *h)                           /* 801E1FF4 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;

    BODY.t[0] = mesh->v[20].vx >> 2;
    BODY.t[1] = mesh->v[20].vy >> 2;
    BODY.t[2] = (mesh->v[20].vz >> 2) - 0x1000;
    VEC_SET(SVECTOR, &h->rot, 0, 0, 0x80)
    g_StageObject->scale[2].vx = 0x200;
    g_StageObject->scale[2].vy = 0x200;
    g_StageObject->scale[2].vz = 0x200;
    g_StageObject->ot_bias[2] = 2000;
    h->speed = (rand() & 7) + 7;
    h->swing = rand() & 1;
    h->state++;
    return 1;
}

s32 KellyHelicopter_Circle(KellyHelicopter *h)                          /* 801E20F0 */
{
    StageMesh *mesh = NODE(LOCATORS)->mesh;
    MATRIX m;
    SVECTOR v;
    s32 size;

    m = g_IdentityMatrix;
    v.vx = BODY.t[0] - (mesh->v[20].vx >> 2);
    v.vy = BODY.t[1] - (mesh->v[20].vy >> 2);
    v.vz = BODY.t[2] - (mesh->v[20].vz >> 2);
    v.vx = (SIN(h->rot.vy) * -0x1000 >> 13) + (mesh->v[20].vx >> 2);
    v.vz = (COS(h->rot.vy) * -0x1000 >> 12) + (mesh->v[20].vz >> 2);
    BODY.t[0] = v.vx;
    BODY.t[1] = (COS(h->rot.vy) >> h->swing) + 6500;
    BODY.t[2] = v.vz;
    size = (0x1000 - (COS(h->rot.vy) >> h->swing)) >> 3;
    g_StageObject->scale[2].vx = size;
    g_StageObject->scale[2].vy = size;
    g_StageObject->scale[2].vz = size;
    h->rot.vy += h->speed;
    KellyHelicopter_Pose(h, 0, h->rot.vy, h->rot.vz);
    COPY_ROTATION(NODE(6)->local, &g_IdentityMatrix);
    RotMatrixZ(-0x100, NODE(6)->local);
    RotMatrixY(-COS(h->rot.vy * 4) >> 3, NODE(6)->local);
    h->spin += 0x100;
    m = h->rotor;
    RotMatrixY(h->spin, &m);
    *NODE(5)->local = m;
    KellyHelicopter_Bob(h, 100);
    size = h->rot.vy & 0x1000;
    h->state = (u16)h->state - (size != 0);
    return 1;
}

s32 KellyHelicopter_End(KellyHelicopter *h)                             /* 801E2484 */
{
    *NODE(5)->local = h->rotor;
    *NODE(4)->local = h->body;
    g_StageObject->draw[5] = 0;
    g_StageObject->draw[4] = 0;
    g_KellyFlags ^= KS_HELICOPTER;
    return 1;
}

s32 KellyHelicopter_DrawLamps(KellyHelicopter *h)                       /* 801E2598 */
{
    SVECTOR a, b, c;

    if (g_StageObject->visible[2]) {
        setVector(&a, NODE(6)->world.t[0], NODE(6)->world.t[1], NODE(6)->world.t[2]);
        setVector(&b, NODE(9)->world.t[0], NODE(9)->world.t[1], NODE(9)->world.t[2]);
        KellyBeam_Draw(&a, &b, 100, 0x140, 0x30, 1);
        c.vx = (COS(g_FrameCounter << 6) >> 6) + 0x80;
        c.vz = c.vy = (COS(g_FrameCounter << 6) >> 9) + 0x20;
        setVector(&a, NODE(8)->world.t[0], NODE(8)->world.t[1], NODE(8)->world.t[2]);
        KellySprite_Draw(c.vx, c.vy, c.vz, &a, 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage,
                         0x10, 0x10, 2, -100, g_OrderingTable);
        setVector(&a, NODE(7)->world.t[0], NODE(7)->world.t[1], NODE(7)->world.t[2]);
        KellySprite_Draw(c.vx, c.vy, c.vz, &a, 0x40, 0, g_KellySheets[0].clut, 0x40, 0x40, g_KellySheets[0].tpage,
                         0x10, 0x10, 2, -100, g_OrderingTable);
    }
    return 1;
}

s32 KellyHelicopter_Bob(KellyHelicopter *h, s32 height)                 /* 801E27E0 */
{
    g_KellyHelicopterBob = (g_KellyHelicopterBob + 0x40) & 0xFFF;
    BODY.t[1] += SIN(g_KellyHelicopterBob) * height >> 12;
    return 1;
}

s32 KellyHelicopter_Steer(KellyHelicopter *h)                           /* 801E283C */
{
    SVECTOR v;
    MATRIX m;
    s32 flag;

    m = g_IdentityMatrix;
    CLEAR(SVECTOR, &v)
    v.vx = -h->speed;
    RotMatrix(&h->rot, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v, &v, &flag);
    h->vel.vx = (v.vx + g_KellyHelicopterNose.vx * 3) >> 1;
    h->vel.vy = (v.vy + g_KellyHelicopterNose.vy * 3) >> 1;
    h->vel.vz = (v.vz + g_KellyHelicopterNose.vz * 3) >> 1;
    g_KellyHelicopterNose.vx = v.vx;
    g_KellyHelicopterNose.vy = v.vy;
    g_KellyHelicopterNose.vz = v.vz;
    return 1;
}

s32 KellyHelicopter_Tilt(KellyHelicopter *h, s32 x, s32 y, s32 z)       /* 801E297C */
{
    h->rot.vx += x;
    h->rot.vy += y;
    h->rot.vz += z;
    return 1;
}

s32 KellyHelicopter_Pose(KellyHelicopter *h, s32 x, s32 y, s32 z)       /* 801E29A8 */
{
    SVECTOR v;

    setVector(&v, x, y, z);
    COPY_ROTATION(h->local, &g_IdentityMatrix);
    RotMatrix(&v, h->local);
    return 1;
}
