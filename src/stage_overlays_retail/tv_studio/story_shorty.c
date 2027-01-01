/*
 * story_shorty.c -- the effects of Shorty's story ending (801DCE80..801DD8E0; the jump table of the events is at 801DB20C).
 * Retail reconstruction, 2027-01-01.
 *
 * A thing falls on the host's head. Shorty's companion, at three quarters of its size, sits on the host's head or in the
 * host's hand, and a picture with up to 11 frames is drawn at the companion.
 */
#include "story_effects.h"
#include "../../character_overlays_retail/shared/copy_rotation.h"

extern StorySheet g_StoryShortySheet;           /* 801E5C48 */
extern StoryRect g_StoryShortyRects[];          /* 801E7820 */
extern StoryPoint g_StoryShortySeats[];         /* 801E7868: where the companion is, seen from the host's part */

void StoryShorty_Event(u32 event)                                       /* 801DCE80 */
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
    case 2:
        s->own = 1;
        s->second = 1;
        s->time = 0;
        break;
    case 3:
        s->own = 4;
        s->second = 1;
        s->time = 0;
        break;
    case 4:
        s->own = 5;
        s->second = 1;
        s->time = 0;
        break;
    case 5:
        s->second = 1;
        s->time = 0;
        break;
    case 6:
        s->second = 0;
        s->time = 0;
        break;
    }
}

void StoryShorty_Unused(void)                                           /* 801DCF3C */
{
}

void StoryShorty_Update(void)                                           /* 801DCF44 */
{
    StoryEffects *s = &g_StoryEffects;

    s->sheet = &g_StoryShortySheet;
    if (s->fall)
        StoryShorty_DrawFall(&s->prop[0]);
    if (g_EndingActors[WINNER][1]->active && g_EndingActors[HOST][0]->active) {
        if (s->own)
            StoryShorty_HoldCompanion(&s->prop[1]);
        if (s->second && (s->own >= 1 && s->own <= 4))
            StoryShorty_DrawSprite(&s->prop[2]);
    }
}

void StoryShorty_DrawFall(StoryProp *p)                                 /* 801DD004 */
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
        p->f03 = 0;
        p->direction = 1;
        p->shown = 1;
        p->step++;
        break;
    case 1:
        Ending_PropMove(p);
        if (p->pos.vy <= p->node->world.t[1] + 0xE0) {
            p->pos.vy = p->node->world.t[1] + 0xE0;
            p->f03 = 9;
            p->direction = -1;
            p->time = 0;
            p->step++;
            Sfx_Play(0x220B, -1, -1, -1);
        }
        break;
    case 2:
        if (p->time < 40) {
            p->time++;
            RotMatrixZ(g_SinTable[12], &p->matrix);
        }
        Ending_PropMove(p);
        p->pos.vx -= 0x18;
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

void StoryShorty_HoldCompanion(StoryProp *p)                            /* 801DD210 */
{
    StoryEffects *s = &g_StoryEffects;
    SVECTOR at;
    MATRIX unused[2];
    VECTOR scale;
    SVECTOR v;
    MATRIX *root;

    g_ActorControllers[WINNER][1].origin[0] = g_EndingActors[HOST][0]->pos.vx;
    g_ActorControllers[WINNER][1].origin[1] = g_EndingActors[HOST][0]->pos.vy;
    g_ActorControllers[WINNER][1].origin[2] = g_EndingActors[HOST][0]->pos.vz;
    g_ActorControllers[WINNER][1].value38 = 3000;

    if (s->own < 4) {
        if (s->time++ >= 0x20) {
            s->time = 0;
            s->own = 1;
        }
        p->offset.vx = 0;
        p->offset.vy = 0;
        p->offset.vz = 0;
        p->node = &g_EndingActors[HOST][0]->nodes[HEAD];
        at.vx = g_StoryShortySeats[0].x;
        at.vy = g_StoryShortySeats[0].y;
        at.vz = g_StoryShortySeats[0].z;
    } else if (s->own == 4) {
        s->time = (s->time + 1) & 0x1F;
        p->offset.vx = 0;
        p->offset.vy = 0;
        p->offset.vz = 0;
        p->node = &g_EndingActors[HOST][0]->nodes[HEAD];
        at.vx = g_StoryShortySeats[1].x;
        at.vy = g_StoryShortySeats[1].y;
        at.vz = g_StoryShortySeats[1].z;
    } else {
        p->offset.vx = 0;
        p->offset.vy = 0;
        p->offset.vz = 0;
        p->node = &g_EndingActors[HOST][0]->nodes[g_EndingHostHand];
        at.vx = g_StoryShortySeats[2].x;
        at.vy = g_StoryShortySeats[2].y;
        at.vz = g_StoryShortySeats[2].z;
        ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
        g_EndingActors[WINNER][1]->root.t[0] = p->node->world.t[0] + at.vx;
        g_EndingActors[WINNER][1]->root.t[1] = p->node->world.t[1] + at.vy;
        g_EndingActors[WINNER][1]->root.t[2] = p->node->world.t[2] + at.vz;
        g_EndingActors[WINNER][1]->scale.vx = (g_EndingActors[WINNER][1]->scaleBase.vx >> 3) * 6;
        g_EndingActors[WINNER][1]->scale.vy = (g_EndingActors[WINNER][1]->scaleBase.vy >> 3) * 6;
        g_EndingActors[WINNER][1]->scale.vz = (g_EndingActors[WINNER][1]->scaleBase.vz >> 3) * 6;
        RotMatrixZYX(&p->reach, &g_EndingActors[WINNER][1]->root);
        return;
    }

    ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
    g_EndingActors[WINNER][1]->scale.vx = (g_EndingActors[WINNER][1]->scaleBase.vx >> 3) * 6;
    g_EndingActors[WINNER][1]->scale.vy = (g_EndingActors[WINNER][1]->scaleBase.vy >> 3) * 6;
    g_EndingActors[WINNER][1]->scale.vz = (g_EndingActors[WINNER][1]->scaleBase.vz >> 3) * 6;
    root = &g_EndingActors[WINNER][1]->root;
    COPY_ROTATION(root, &p->node->world);
    scale.vx = g_EndingActors[HOST][0]->scale.vx << 11;
    scale.vy = g_EndingActors[HOST][0]->scale.vy << 11;
    scale.vz = g_EndingActors[HOST][0]->scale.vz << 11;
    ScaleMatrix(&g_EndingActors[WINNER][1]->root, &scale);
    v.vx = at.vx << 6;
    v.vy = at.vy << 6;
    v.vz = at.vz << 6;
    ApplyMatrixSV(&p->node->world, &v, &at);
    v.vx = at.vx * scale.vx >> 18;
    v.vy = at.vy * scale.vy >> 18;
    v.vz = at.vz * scale.vz >> 18;
    g_EndingActors[WINNER][1]->root.t[0] = p->node->world.t[0] + v.vx;
    g_EndingActors[WINNER][1]->root.t[1] = p->node->world.t[1] + v.vy;
    g_EndingActors[WINNER][1]->root.t[2] = p->node->world.t[2] + v.vz;
    if (s->own == 4) {
        RotMatrixX(-0x800, &g_EndingActors[WINNER][1]->root);
        RotMatrixZ(0x800, &g_EndingActors[WINNER][1]->root);
    }
    if (s->own == 2)
        RotMatrixZ(0x300, &g_EndingActors[WINNER][1]->root);
    if (s->own == 3)
        RotMatrixZ(0xD00, &g_EndingActors[WINNER][1]->root);
    if (s->own < 4)
        RotMatrixX(0x100, &g_EndingActors[WINNER][1]->root);
}

void StoryShorty_DrawSprite(StoryProp *p)                               /* 801DD6F0 */
{
    StoryEffects *s = &g_StoryEffects;

    switch (p->step) {
    case 0:
        p->step = 1;
    case 1:
        p->offset.vx = 0;
        p->offset.vy = 0;
        p->offset.vz = 0;
        p->node = &g_EndingActors[WINNER][1]->nodes[HEAD];
        ApplyMatrixSV(&p->node->world, &p->offset, &p->reach);
        p->reach.vx += p->node->world.t[0];
        p->reach.vy += p->node->world.t[1] - 0xD8;
        p->reach.vz += p->node->world.t[2] + 0x80;
        if (s->own == 4)
            p->reach.vz -= 0x80;
        if (s->time < 2)
            p->picture = s->time;
        else if (s->time >= 0x1C)
            p->picture = s->time - 0x1C + 7;
        else
            p->picture = (s->time - 2) % 5 + 2;
        s->rect = &g_StoryShortyRects[p->picture];
        Sprite3D_DrawFT4Base(0x80, 0x80, 0x80, &p->reach, s->sheet->u + s->rect->u, s->sheet->v + s->rect->v,
            s->sheet->clut, s->rect->w, s->rect->h, s->sheet->tpage, 0x20, 0, g_OrderingTable);
        break;
    }
}
