/*
 * bio_walkers.c -- two figures (objects 2 and 3) that stroll about down below. Retail reconstruction.
 */
#include "bio_stage.h"

/* 801DBA18 */
void BioWalkers_Init(void)
{
    BioWalker *w = g_BioWalkers;
    s16 i;

    for (i = 0; i < 2; i++, w++) {
        w->pos.vx = g_StageObject->origin[i].vx;
        w->pos.vy = 0;
        w->pos.vz = g_StageObject->origin[i].vz;
        w->angle = 0;
        w->vel.vx = SIN(w->angle) * 15 >> 11;
        w->vel.vy = 0;
        w->vel.vz = COS(w->angle) * 15 >> 11;
        w->timer = rand() % 30;
        w->turns = 0;
        w->state = 0;
        w->push.vx = SIN(w->angle) * 15 >> 11;
        w->push.vy = 0;
        w->push.vz = COS(w->angle) * 15 >> 11;
    }
}

/* 801DBB6C */
void BioWalkers_Step(StageRecordHead *stage)
{
    BioWalker *w = g_BioWalkers;
    s16 object[2] = { 2, 3 };
    s16 node[2] = { 2, 3 };
    s32 wide = 2500;
    s32 deep = 3500;
    StageNode *n;
    s16 i;

    for (i = 0; i < 2; i++, w++) {
        w->timer -= g_FrameStep;
        switch (w->state) {
        case 0:
            if (w->pos.vx > wide) {
                w->pos.vx = 2498;
                w->vel.vx *= -1;
                w->timer = 5;
            }
            if (w->pos.vx < -2500) {
                w->pos.vx = -2498;
                w->vel.vx *= -1;
                w->timer = 5;
            }
            if (w->pos.vz > deep) {
                w->timer = 5;
                w->pos.vz = 3498;
                w->vel.vz *= -1;
            }
            if (w->pos.vz < -3500) {
                w->timer = 5;
                w->pos.vz = -3498;
                w->vel.vz *= -1;
            }
            w->pos.vx += w->vel.vx;
            w->pos.vz += w->vel.vz;
            w->vel.vx += w->push.vx;
            w->vel.vz += w->push.vz;
            w->push.vx -= 10;
            w->push.vz -= 10;
            if (w->push.vx < 1)
                w->push.vx = 0;
            if (w->push.vz < 1)
                w->push.vz = 0;
            if (w->timer < 1) {
                w->timer = rand() % 50 + 50;
                w->state = 1;
            }
            break;
        case 1:
            if (w->timer < 1) {
                w->timer = rand() % 40;
                w->state = 2;
            }
            break;
        case 2:
            if (w->timer < 1) {
                w->angle += rand() % 1024 - 512;
                w->timer = rand() % 40;
                w->turns++;
                if (w->turns == 4) {
                    w->turns = 0;
                    w->vel.vx = SIN(w->angle) * 15 >> 11;
                    w->vel.vz = COS(w->angle) * 15 >> 11;
                    w->timer = rand() % 40;
                    w->state = 0;
                    w->push.vx = SIN(w->angle) * 15 >> 11;
                    w->push.vz = COS(w->angle) * 15 >> 11;
                }
            }
            break;
        }
        stage->object[object[i]].t[0] = w->pos.vx;
        stage->object[object[i]].t[1] = w->pos.vy;
        stage->object[object[i]].t[2] = w->pos.vz;
        n = &stage->node[node[i]];
        Node_RotMatrix(&n->rot, n->local);
        RotMatrixY(w->angle, n->local);
    }
}
