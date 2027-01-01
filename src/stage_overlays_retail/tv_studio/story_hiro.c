/*
 * story_hiro.c -- the effect of Hiro's story ending (801DC7EC..801DCAA0): a thing falls on the host's head, bounces off to
 * the left and turns while it flies. Retail reconstruction, 2027-01-01.
 */
#include "story_effects.h"

void StoryHiro_Event(u32 event)                                         /* 801DC7EC */
{
    StoryEffects *s = &g_StoryEffects;

    switch (event) {
    case 0:
        Ending_ObjectInit(s);
        s->f06 = 1;
        break;
    case 1:
        s->flags = 0;
        s->fall = 1;
        break;
    }
}

void StoryHiro_Unused(void)                                             /* 801DC844 */
{
}

void StoryHiro_Update(void)                                             /* 801DC84C */
{
    StoryEffects *s = &g_StoryEffects;

    if (s->fall)
        StoryHiro_DrawFall(&s->prop[0]);
}

void StoryHiro_DrawFall(StoryProp *p)                                   /* 801DC884 */
{
    StoryEffects *s = &g_StoryEffects;

    switch (p->step) {
    case 0:
        p->scale.vx = 0x400;
        p->scale.vy = 0x400;
        p->scale.vz = 0x400;
        p->offset.vx = 0;
        p->offset.vy = 0x1A90;
        p->offset.vz = 0;
        p->node = &g_EndingActors[HOST][0]->nodes[HEAD];
        ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
        p->pos.vx = p->node->world.t[0];
        p->pos.vy = p->node->world.t[1] + 0x400;
        p->pos.vz = p->node->world.t[2] - 0x40;
        RotMatrixZYX(&p->reach, &p->matrix);
        p->f02 = 1;
        p->direction = 1;
        p->shown = 1;
        p->f03 = 0;
        p->step++;
        break;
    case 1:
        Ending_PropMove(p);
        if (p->pos.vy <= p->node->world.t[1] + 0xD0) {
            p->pos.vy = p->node->world.t[1] + 0xD0;
            p->f03 = 3;
            p->direction = -1;
            p->step++;
            Sfx_Play(0x5C00, -1, -1, -1);
            Sfx_Play(0x5C01, -1, -1, -1);
        }
        break;
    case 2:
        if (p->time < 30) {
            p->time++;
            RotMatrixZ(g_SinTable[6], &p->matrix);
        }
        Ending_PropMove(p);
        p->pos.vx -= 0x14;
        if (p->pos.vy <= 0) {
            Ending_PropEnd(p);
            s->fall = 0;
        }
        break;
    }
    if (p->shown) {
        p->matrix.t[0] = p->pos.vx;
        p->matrix.t[1] = p->pos.vy;
        p->matrix.t[2] = p->pos.vz;
        Object_BuildMatrices(g_EndingModels, &p->matrix, &p->scale);
        ModelNode_DrawIfInFront(g_EndingModels);
    }
}
