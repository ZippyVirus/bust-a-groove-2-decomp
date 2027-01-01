/*
 * story_comet.c -- the effects of Comet's story ending (801DC018..801DC7EC; the jump table of the events is at 801DB1C4).
 * Retail reconstruction, 2027-01-01.
 *
 * Three things fall on the host's head, each 8 frames after the one before and a little larger, and bounce off. Then a
 * picture hops up and down where the host stood; the events change how high and how fast.
 */
#include "story_effects.h"

extern StorySheet g_StoryCometSheet;            /* 801E0FD4 */
extern u8 g_StoryCometPicture[];                /* 801E2674 */

void StoryComet_Event(u32 event)                                        /* 801DC018 */
{
    StoryEffects *s = &g_StoryEffects;
    StoryProp *p;
    u8 i;

    if (event >= 2 && event <= 8) {
        s->own = 1;
        g_EndingActors[HOST][0]->active = 0;
        s->time = 0;
    }
    switch (event) {
    case 0:
        Ending_ObjectInit(s);
        s->f06 = 1;
        break;
    case 1:
        s->fall = 1;
        for (i = 0; i < 3; i++) {
            p = &s->prop[i];
            p->delay = i * 8;
        }
        break;
    case 2:
        s->flags &= 1;
        break;
    case 3:
        s->flags |= 8;
        break;
    case 4:
        s->flags |= 0x10;
        break;
    case 5:
        s->flags |= 2;
        break;
    case 6:
        s->flags |= 4;
        break;
    case 9:
        s->own = 0;
        s->flags = 0;
        break;
    }
}

void StoryComet_Unused(void)                                            /* 801DC150 */
{
}

void StoryComet_Update(void)                                            /* 801DC158 */
{
    StoryEffects *s = &g_StoryEffects;
    StoryProp *p;
    s8 i;

    s->frames++;
    s->sheet = &g_StoryCometSheet;
    if (s->fall) {
        for (i = 0; i < 3; i++) {
            p = &s->prop[i];
            if (p->delay == 0) {
                p->index = i;
                StoryComet_DrawFall(p);
            } else {
                p->delay--;
            }
        }
    }
    if (s->own)
        StoryComet_DrawSprite(&s->prop[3]);
}

void StoryComet_DrawFall(StoryProp *p)                                  /* 801DC21C */
{
    StoryEffects *s = &g_StoryEffects;
    StoryNode *model[4];
    s8 i;

    model[p->index] = &g_EndingModels[p->index];
    switch (p->step) {
    case 0:
        p->offset.vx = 0;
        p->offset.vy = 0x1A90;
        p->offset.vz = 0;
        p->scale.vx = p->index * 0x50 + 0x400;
        p->scale.vy = p->index * 0x50 + 0x400;
        p->scale.vz = p->index * 0x50 + 0x400;
        p->node = &g_EndingActors[HOST][0]->nodes[HEAD];
        ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
        p->pos.vx = p->node->world.t[0];
        p->pos.vy = p->node->world.t[1] + 0x400;
        p->pos.vz = p->node->world.t[2] - 0x40;
        RotMatrixZYX(&p->reach, &p->matrix);
        p->f02 = 0;
        p->f03 = 0;
        p->direction = 1;
        p->shown = 1;
        p->step++;
        break;
    case 1:
        Ending_PropMove(p);
        if (p->pos.vy <= p->node->world.t[1] + 0xD0) {
            p->pos.vy = p->node->world.t[1] + 0xD0;
            p->f03 = 6;
            p->direction = -1;
            p->step++;
            Sfx_Play(0x220B, -1, -1, -1);
        }
        break;
    case 2:
        Ending_PropMove(p);
        if (p->index != 1)
            p->pos.vx += 0x14;
        else
            p->pos.vx -= 0x14;
        if (p->pos.vy <= 0) {
            if (p->index != 2) {
                p->shown = 0;
                p->step++;
            } else {
                for (i = 0; i < 3; i++)
                    Ending_PropEnd(&s->prop[i]);
                s->fall = 0;
            }
        }
        break;
    }
    if (p->shown) {
        p->matrix.t[0] = p->pos.vx;
        p->matrix.t[1] = p->pos.vy;
        p->matrix.t[2] = p->pos.vz;
        Object_BuildMatrices(model[p->index], &p->matrix, &p->scale);
        ModelNode_DrawIfInFront(model[p->index]);
    }
}

void StoryComet_DrawSprite(StoryProp *p)                                /* 801DC508 */
{
    StoryEffects *s = &g_StoryEffects;
    s16 height, speed;

    g_EndingActors[HOST][0]->active = 0;
    p->offset.vx = 0;
    p->offset.vy = 0x1A90;
    p->offset.vz = 0;
    p->node = &g_EndingActors[HOST][0]->nodes[HEAD];
    ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
    p->pos.vx = p->node->world.t[0];
    p->pos.vz = p->node->world.t[2] - 0x40;
    switch (p->step) {
    case 0:
        p->f6C = p->f70 = g_StoryCometPicture;
        p->pos.vy = 0;
        p->wave.turn = 0;
        p->wave.angle = 0;
        p->wave.speed = 0x38;
        p->wave.height = 0x258;
        p->picture = 0;
        p->back = 0;
        p->step++;
        break;
    case 1:
        p->pos.vy = Ending_Wave(&p->wave, 0x800);
        if (p->picture) {
            switch (p->picture) {
            case 1:
                if (p->back)
                    p->picture = 0;
                else
                    p->picture = 2;
                break;
            case 2:
                p->picture = 1;
                p->back = 1;
                break;
            case 3:
                p->picture = 0;
                break;
            case 4:
                p->picture = 3;
                break;
            }
        }
        switch (p->wave.turn) {
        case -1:
            p->pos.vy = 0;
            p->wave.angle = 0;
            if (s->flags & 8)
                height = 0x384;
            else if (s->flags & 0x10)
                height = 0x96;
            else
                height = 0x258;
            p->wave.height = height;
            if (s->flags & 2)
                speed = 0x70;
            else if (s->flags & 4)
                speed = 0x2A;
            else
                speed = 0x38;
            p->wave.speed = speed;
            if (s->flags & 0x10)
                p->wave.speed *= 2;
            if (g_XaTrackPlaying != -1)
                Sfx_Play(0x220C, -1, -1, -1);
            p->picture = 4;
            p->back = 0;
            break;
        case 1:
            p->picture = 1;
            p->back = 0;
            break;
        }
        break;
    case 2:
        break;
    }
    p->pos.vy -= 0x38;
    Sprite3D_DrawFT4Base(0x80, 0x80, 0x80, &p->pos, s->sheet->u + (p->picture & 1) * 0x80,
        s->sheet->v + (p->picture >> 1) * 0x38, s->sheet->clut, 0x80, 0x38, s->sheet->tpage, 0x30, 0, g_OrderingTable);
}
