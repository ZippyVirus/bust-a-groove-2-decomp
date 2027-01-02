/*
 * kelly_mover.c -- the script that moves an object of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8). The same
 * routines move the jumping object of Tsutomu's stage. Retail reconstruction.
 *
 *   801DB708  KellyMover_Init
 *   801DB784  KellyMover_Run    one picture: the commands that are due, then the motion
 *   801E5D90  KellyStage_Aim    the angles that turn the z axis from one point to another
 *
 * A script is a list of 0x14-byte commands in the order of their start times. A command sets or adds a value, or stays at
 * work for some pictures (a force, a drag, a spin, a glide). Places are world units, angles 4096 to the turn.
 */
#include "kelly_stage.h"

s32 KellyMover_Init(KellyMover *a)                                  /* 801DB708 */
{
    MATRIX *m;

    memset(a, 0, sizeof *a);
    m = &a->m;
    COPY_ROTATION(m, &g_IdentityMatrix);
    a->glideBy = a->spinBy = a->dragBy = a->forceBy = &g_KellyNoCommand;
    return 1;
}

s32 KellyMover_Run(KellyMover *a, KellyCommand *c)                /* 801DB784 */
{
    s32 result = 1;
    SVECTOR step;

    while (c->time <= a->time) {
        switch (c->op) {
        case 0:
            MAT_PLACE(&a->m, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 1: {
            StageMesh *mesh = NODE(LOCATORS)->mesh;
            s32 i = c->v.vx;

            a->m.t[0] = mesh->v[i].vx >> 2;
            a->m.t[1] = mesh->v[i].vy >> 2;
            a->m.t[2] = mesh->v[i].vz >> 2;
            break;
        }
        case 2:
            VEC_SET(SVECTOR, &a->vel, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 3:
            VEC_ADD(SVECTOR, a->vel, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 4:
            VEC_SET(SVECTOR, &a->rot, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 5:
            VEC_ADD(SVECTOR, a->rot, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 6:
            VEC_SET(SVECTOR, &a->force, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 7:
            a->forceBy = c;
            break;
        case 8:
            VEC_SET(SVECTOR, &a->drag, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 9:
            a->dragBy = c;
            break;
        case 10:
            a->way.vx = (c->v.vx - a->m.t[0]) >> c->v.pad;
            a->way.vy = (c->v.vy - a->m.t[1]) >> c->v.pad;
            a->way.vz = (c->v.vz - a->m.t[2]) >> c->v.pad;
            c->length = c->time + (1 << c->v.pad);
            a->glideBy = c;
            break;
        case 11: {
            StageMesh *mesh = NODE(LOCATORS)->mesh;
            s32 i = c->v.vx;

            a->way.vx = (mesh->v[i].vx >> 2) - a->m.t[0];
            a->way.vy = (mesh->v[i].vy >> 2) - a->m.t[1];
            a->way.vz = (mesh->v[i].vz >> 2) - a->m.t[2];
            a->glideBy = c;
            c->length = c->time + (1 << c->v.pad);
            break;
        }
        case 12:
            VEC_SET(SVECTOR, &a->spin, c->v.vx, c->v.vy, c->v.vz)
            break;
        case 13:
            a->spinBy = c;
            break;
        case 14:
            result = c->v.vx;
            break;
        case 15:
            return 0;
        }
        c++;
        a->next++;
    }
    VEC_ADD(SVECTOR, a->force, a->forceBy->v.vx, a->forceBy->v.vy, a->forceBy->v.vz)
    VEC_ADD(SVECTOR, a->drag, a->dragBy->v.vx, a->dragBy->v.vy, a->dragBy->v.vz)
    VEC_ADD(SVECTOR, a->spin, a->spinBy->v.vx, a->spinBy->v.vy, a->spinBy->v.vz)
    VEC_ADD(SVECTOR, a->vel, a->force.vx, a->force.vy, a->force.vz)
    if (a->glideBy != &g_KellyNoCommand) {
        if ((1 << a->glideBy->v.pad) - (a->time - a->glideBy->time)) {
            step.vx = a->way.vx / ((1 << a->glideBy->v.pad) - (a->time - a->glideBy->time));
            step.vy = a->way.vy / ((1 << a->glideBy->v.pad) - (a->time - a->glideBy->time));
            step.vz = a->way.vz / ((1 << a->glideBy->v.pad) - (a->time - a->glideBy->time));
            MAT_MOVE(a->m, step.vx, step.vy, step.vz)
            VEC_SUB(SVECTOR, a->way, step.vx, step.vy, step.vz)
        }
    }
    VEC_ADD(SVECTOR, a->rot, a->spin.vx, a->spin.vy, a->spin.vz)
    if (a->drag.vx + a->drag.vy + a->drag.vz) {
        a->vel.vx -= a->drag.vx;
        a->vel.vy -= a->drag.vy;
        a->vel.vz -= a->drag.vz;
        a->vel.vx -= a->vel.vx * ((a->vel.vx >> 15) & 1);
        a->vel.vy -= a->vel.vy * ((a->vel.vy >> 15) & 1);
        a->vel.vz -= a->vel.vz * ((a->vel.vz >> 15) & 1);
    }
    MAT_MOVE(a->m, a->vel.vx, a->vel.vy, a->vel.vz)
    RotMatrix(&a->rot, &a->m);
    if (a->time >= a->forceBy->time + a->forceBy->length) a->forceBy = &g_KellyNoCommand;
    if (a->time >= a->dragBy->time + a->dragBy->length) a->dragBy = &g_KellyNoCommand;
    if (a->time >= a->spinBy->time + a->spinBy->length) a->spinBy = &g_KellyNoCommand;
    if (a->time >= a->glideBy->length) {
        VEC_SET(SVECTOR, &a->way, 0, 0, 0)
        a->glideBy = &g_KellyNoCommand;
    }
    a->time++;
    return result;
}

SVECTOR *KellyStage_Aim(SVECTOR *out, SVECTOR *from, SVECTOR *to)     /* 801E5D90 */
{
    SVECTOR r;
    s32 y = to->vy - from->vy;
    s32 z = to->vz - from->vz;
    s32 x = to->vx - from->vx;

    r.vx = ratan2(y, z);
    r.vy = ratan2(-z, x);
    r.vz = 0x1000;
    *out = r;
    return out;
}
