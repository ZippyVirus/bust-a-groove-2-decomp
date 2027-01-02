/*
 * tsutomu_jump.c -- cue 0 of BAG2 Tsutomu's stage: an arm throws a figure (object 4) up to the platform. The arm is node
 * 3 and its base node 0. From the release on, a script moves the figure (tsutomu_mover.c). Retail reconstruction.
 *
 *   801DCA10  TsutomuJump_Step
 *   801DCCB0  TsutomuJump_Crouch         801E1F7C, the steps
 *   801DCDB4  TsutomuJump_Swing
 *   801DCE74  TsutomuJump_Release
 *   801DD070  TsutomuJump_Fly
 */
#include "tsutomu_stage.h"

typedef s32 (*JumpStep)(StageRecordHead *stage);
extern JumpStep g_TsutomuJumpSteps[4];      /* 801E1F7C */
extern VECTOR g_TsutomuJumpLanded;          /* 801E1F8C scales of the base */
extern VECTOR g_TsutomuJumpCrouch;          /* 801E1F9C */
extern VECTOR g_TsutomuJumpSwing;           /* 801E1FAC */

s32 TsutomuJump_Step(StageRecordHead *stage)                            /* 801DCA10 */
{
    g_TsutomuJumpSteps[g_TsutomuJump.state](stage);
    if (g_TsutomuJump.state >= 2) {
        s32 busy = 0;
        s32 i;

        for (i = 0; i < (s32)g_FrameStep; i++) {
            busy |= TsutomuMover_Run(&g_TsutomuJumper, &g_TsutomuJumpScript[g_TsutomuJumper.next]);
            if (!busy) {
                g_TsutomuFlags ^= TS_JUMP;
                return 0;
            }
            if (g_TsutomuJumper.m.t[1] < 0 && g_TsutomuJumper.vel.vy < 0) {
                SVECTOR pos;
                s32 k;

                Sfx_Play(22, -1, -1, -1);
                g_TsutomuJumper.m.t[1] = 0;
                ScaleMatrix(stage->node[0].local, &g_TsutomuJumpLanded);
                pos.vx = stage->object[4].t[0];
                pos.vy = stage->object[4].t[1];
                pos.vz = stage->object[4].t[2];
                pos.vy = g_TsutomuJumper.m.t[1] + NODE(3)->world.t[1];
                for (k = 0; k < 64; k++)
                    TsutomuSpark_Add(&pos, (rand() & 0xFF) - 0x7F, rand() & 3, (rand() & 0x7F) - 0x3F, 2);
                if (g_TsutomuJumpScript[g_TsutomuJumper.next].time == 1000) g_TsutomuJumper.time = 1000;
            }
        }
    }
    {
        MATRIX *m = NODE(18)->local;

        COPY_ROTATION(m, &g_TsutomuJumper.m);
    }
    g_StageObject->object[4].t[0] = g_TsutomuJumper.m.t[0];
    g_StageObject->object[4].t[1] = g_TsutomuJumper.m.t[1] + NODE(3)->world.t[1];
    g_StageObject->object[4].t[2] = g_TsutomuJumper.m.t[2];
    return 1;
}

s32 TsutomuJump_Crouch(StageRecordHead *stage)                          /* 801DCCB0 */
{
    ScaleMatrix(stage->node[0].local, &g_TsutomuJumpCrouch);
    g_TsutomuJump.time += g_FrameStep;
    if (g_TsutomuJump.time > 32) {
        *stage->node[0].local = g_IdentityMatrix;
        RotMatrixX(-0x400, stage->node[3].local);
        g_TsutomuJump.time = 0;
        g_TsutomuJump.state++;
    }
    return 1;
}

s32 TsutomuJump_Swing(StageRecordHead *stage)                           /* 801DCDB4 */
{
    RotMatrixX(-5 - g_TsutomuJump.time, stage->node[3].local);
    ScaleMatrix(stage->node[0].local, &g_TsutomuJumpSwing);
    TsutomuStage_DrawRope(6, 9, 5, 7);
    g_TsutomuJump.time += g_FrameStep;
    if (g_TsutomuJump.time > 5) {
        Sfx_Play(0x5300, -1, -1, -1);
        g_TsutomuJump.time = 0;
        g_TsutomuJump.state++;
    }
    return 1;
}

s32 TsutomuJump_Release(StageRecordHead *stage)                         /* 801DCE74 */
{
    s32 i;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        RotMatrixX(g_TsutomuJump.time * 2, stage->node[3].local);
        if (g_TsutomuJump.time > 32) {
            MATRIX *m = stage->node[3].local;

            COPY_ROTATION(m, &g_IdentityMatrix);
        }
        g_TsutomuJump.time++;
    }
    stage->node[0].local->m[0][0] += (0x1000 - stage->node[0].local->m[0][0]) >> 2;
    stage->node[0].local->m[1][1] += (0x1000 - stage->node[0].local->m[1][1]) >> 2;
    stage->node[0].local->m[2][2] += (0x1000 - stage->node[0].local->m[2][2]) >> 2;
    TsutomuStage_DrawRope(6, 9, 5, 7);
    if (g_TsutomuJump.time > 127) {
        *stage->node[0].local = g_IdentityMatrix;
        g_TsutomuJump.time = 0;
        g_TsutomuJump.state++;
    }
    return 1;
}

s32 TsutomuJump_Fly(StageRecordHead *stage)                             /* 801DD070 */
{
    MATRIX *m;

    g_TsutomuFlags |= TS_LANDED;
    m = stage->node[3].local;
    COPY_ROTATION(m, &g_IdentityMatrix);
    return 1;
}
