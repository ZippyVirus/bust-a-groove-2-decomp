/*
 * story_kelly.c -- the effects of Kelly's story ending (801DCAA0..801DCDC8): a thing falls on the host's head and bounces
 * off to the right, and the host gets one of two things in the hand. Retail reconstruction, 2027-01-01.
 */
#include "story_effects.h"

void StoryKelly_Event(u32 event)                                        /* 801DCAA0 */
{
    StoryEffects *s = &g_StoryEffects;

    switch (event) {
    case 0:
        Ending_ObjectInit(s);
        s->f06 = 1;
        break;
    case 1:
        s->fall = 1;
        break;
    case 2:
        g_EndingActors[HOST][0]->nodes[g_EndingHostHand].child = &g_EndingModels[1];
        break;
    case 3:
        g_EndingActors[HOST][0]->nodes[g_EndingHostHand].child = &g_EndingModels[2];
        break;
    }
}

void StoryKelly_Unused(void)                                            /* 801DCB80 */
{
}

void StoryKelly_Update(void)                                            /* 801DCB88 */
{
    StoryEffects *s = &g_StoryEffects;

    if (s->fall)
        StoryKelly_DrawFall(&s->prop[0]);
}

void StoryKelly_DrawFall(StoryProp *p)                                  /* 801DCBC0 */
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
        p->f02 = 0;
        p->direction = 1;
        p->f03 = 0;
        p->shown = 1;
        p->step++;
        break;
    case 1:
        Ending_PropMove(p);
        if (p->pos.vy <= p->node->world.t[1] + 0x1BA) {
            p->pos.vy = p->node->world.t[1] + 0x1BA;
            p->f03 = 4;
            p->direction = -1;
            p->step++;
            Sfx_Play(0x220B, -1, -1, -1);
        }
        break;
    case 2:
        if (p->time < 10) {
            p->time++;
            RotMatrixZ(g_SinTable[0xFFA], &p->matrix);
        }
        Ending_PropMove(p);
        p->pos.vx += 0x18;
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
