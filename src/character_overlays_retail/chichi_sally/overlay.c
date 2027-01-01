/*
 * overlay.c -- Chichi and Sally's overlay (character id 14), BAG2 USA: all 36 routines, in retail's order. The first 18
 * come from ../shared/, because Capoeira has the same ones.
 *
 * Retail: BUST2.BIN row 111 child 1 (P1, loaded at 801CC510) and row 112 child 0 (P2, 801D3B64); the second costume's
 * files (rows 183, 184) hold the same bytes. Code ovl+0x00A8..0x3558. What they do in plain words: README.md beside this
 * file. Which routines give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "chichi_sally.h"

/* ---- the attack: a flying saucer ---- */

#include "../shared/actors.c"
#include "../shared/ufo.c"

/* ---- their heads and the lights on them ---- */

#define HEAD_NODE(a, who) (&g_DancerObjects[(a)->side & 1][who]->nodes[4])

/* Both heads still and not drawn, both lights off. */
void ChichiSally_HeadReset(Actor *a)
{
    Node *n;

    n = HEAD_NODE(a, CHICHI);
    n->bind.scale.vy = 0;
    n->type = 0;
    n = HEAD_NODE(a, SALLY);
    n->bind.scale.vy = 0;
    n->type = 0;
    heads[CHICHI].state = HEAD_STILL;
    heads[SALLY].state = HEAD_STILL;
    heads[CHICHI].phase = 0;
    heads[SALLY].phase = 0;
    lights[CHICHI].was_on = 0;
    lights[CHICHI].on = 0;
    lights[SALLY].was_on = 0;
    lights[SALLY].on = 0;
}

/* Events 2400..2407 for Chichi, 2410..2417 for Sally: a motion starts, or (the last of each) comes to its end. */
void ChichiSally_HeadEvent(Actor *a, s16 code)
{
    int who = code >= 2410;
    Node *n = HEAD_NODE(a, who);
    Head *h = &heads[who];

    if (code == 2407 || code == 2417) {
        if (h->phase != 0)
            h->state = HEAD_STOPS;
        else
            h->state = HEAD_STILL;
    } else {
        h->speed = code & 1 ? 32 : 16;
        n->type = 1;
        h->state = HEAD_MOVES;
        h->code = code;
    }
}

void ChichiSally_HeadsUpdate(Actor *a)
{
    int i;

    for (i = 0; i < 2; i++)
        if (heads[i].state != HEAD_STILL)
            ChichiSally_HeadUpdate(a, i);
}

void ChichiSally_LightIfShown(Actor *a, s16 who)
{
    if (a->active == 1 && a->shown_a == 1 && a->shown_b == 1)
        ChichiSally_DrawLight(a, who);
}

#define SINE(angle) g_SinTable[(angle) & 0xFFF]

/* One frame of a head's motion: the node's height and depth follow half a turn of a sine. */
void ChichiSally_HeadUpdate(Actor *a, int who)
{
    Head *h = &heads[who];
    Node *n = HEAD_NODE(a, who);
    int tilt = 0;
    s16 size = 0;

    h->phase += h->speed * g_FrameStep;
    if (h->phase >= 2048) {
        if (h->state == HEAD_MOVES) {
            h->phase -= 2048;
        } else if (h->state == HEAD_STOPS) {
            h->phase = 0;
            h->state = HEAD_STILL;
            h->code = -1;
            n->type = 0;
        }
    }
    switch ((s16)(h->code - 2400)) {
    case 0:
    case 1:
    case 10:
    case 11:
        size = SINE(h->phase);
        break;
    case 2:
    case 3:
    case 12:
    case 13:
        size = SINE(h->phase) * 2;
        break;
    case 4:
    case 14:
        tilt = SINE(h->phase * 16) * 128 >> 12;
        switch (h->state) {
        case HEAD_MOVES:
            if (h->phase >= 1024)
                h->state = HEAD_HELD;
            size = SINE(h->phase);
            break;
        case HEAD_HELD:
            size = 0x1000;
            break;
        case HEAD_STOPS:
            size = SINE(h->phase);
            break;
        }
        break;
    case 5:
    case 6:
    case 15:
    case 16:
        tilt = SINE(h->phase * 16) * 128 >> 12;
        size = SINE(h->phase);
        break;
    }
    n->bind.scale.vy = size;
    n->bind.scale.vz = size;
    /* no event has these numbers */
    if ((h->code >= 2504 && h->code <= 2506) || (h->code >= 2514 && h->code <= 2516)) {
        RotMatrixZYX(n, n->local);
        RotMatrixX(tilt, n->local);
    }
}

/* copies palette row `from` of the character's texture over row `to` */
#define COPY_ROW(from, to) \
    r.x = tex->clut_x; \
    r.y = tex->clut_y + (from); \
    r.w = 16; \
    r.h = 1; \
    MoveImage(&r, tex->clut_x, tex->clut_y + (to))

/* The light on a head: on for 16 frames of 128. It changes the head's palette, and a sprite fades in and out there. */
void ChichiSally_DrawLight(Actor *a, int which)
{
    s16 who = which;
    Light *l = &lights[who];
    TexRecord *tex = CharTexSlots[a->side & 1][CHICHI_SALLY];
    RECT r;
    Actor *d;
    Node *n;
    SVECTOR at;
    MATRIX m;
    int size;
    s16 scale;

    l->was_on = l->on;
    if ((g_MatchTimer >> 4 & 7) == 0)
        l->on = 1;
    else
        l->on = 0;
    if (l->on != l->was_on) {
        if (l->on) {
            if (who == CHICHI) {
                COPY_ROW(6, 3);
            } else {
                COPY_ROW(7, 4);
            }
        } else {
            if (who == CHICHI) {
                COPY_ROW(8, 3);
            } else {
                COPY_ROW(9, 4);
            }
        }
    }
    if (l->on) {
        l->level += g_FrameStep * 8;
        if (l->level >= 128)
            l->level = 128;
    } else {
        if ((l->level -= g_FrameStep * 8) <= 0)
            l->level = 0;
    }
    if (l->level <= 0)
        return;
    d = g_DancerObjects[a->side & 1][who];
    n = d->nodes;
    ApplyMatrixSV(&n->world, &light_place[who], &at);
    at.vx += n->world.t[0];
    at.vy += n->world.t[1];
    at.vz += n->world.t[2];
    size = d->scale_a.vy;
    size *= d->scale_b.vy;
    size >>= 12;
    size *= d->scale_c.vy;
    size >>= 12;
    scale = size * 3 >> 2;
    CompMatrix(&g_CameraView, &g_DancerObjects[a->side & 1][who]->draw, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    Sprite3D_DrawFT4(l->level, l->level, l->level, &at, tex[1].u + 128, tex[1].v + 64, tex[1].clut + (who + 10) * 64, 32,
                     32, tex[1].tpage, scale, 2, g_OrderingTable);
}

/* ---- Chichi and Sally themselves ---- */

/* Which channel of a clip moves which node. The clips do not move node 4, the head's. */
void ChichiSally_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    channel[0] = 0;
    channel[1] = 1;
    channel[2] = 2;
    channel[3] = 3;
    channel[5] = 4;
    channel[6] = 5;
    channel[7] = 6;
    channel[8] = 7;
    channel[9] = 8;
    channel[10] = 9;
    channel[11] = 10;
    channel[12] = 13;
    channel[13] = 16;
    part[0] = 0;
    part[1] = 2;
    part[2] = 3;
    part[3] = 13;
    part[4] = 12;
    part[5] = 6;
    part[6] = 8;
    a->head = 0;
    a->chest = 0;
    a->hand_a = 8;
    a->hand_b = 6;
}

/* The events their clips send: 901..903 shake the pad of a player in a match, 2400..2417 move the heads. */
void ChichiSally_Event(Actor *a, unsigned code)
{
    RECT unused;                       /* the other characters copy an eye or a mouth here */

    switch (code) {
    case 0:
        break;
    case 901:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            Dancer_StartVibration(a);
        break;
    case 902:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76D4(a);
        break;
    case 903:
        if (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))
            GameFlow_Empty76DC(a);
        break;
    case 2400:
    case 2401:
    case 2402:
    case 2403:
    case 2404:
    case 2405:
    case 2406:
    case 2407:
    case 2410:
    case 2411:
    case 2412:
    case 2413:
    case 2414:
    case 2415:
    case 2416:
    case 2417:
        ChichiSally_HeadEvent(a, code);
        break;
    }
}

void ChichiSally_AttackEvent(Actor *a, int value, int frames)
{
    ChichiSally_AttackStart(a, frames, value);
}

/* One frame of a blink. Command -1: no blink. 1: one begins, if none runs. The events it sends would show the eyes' shapes
 * (101..103, 104..106), but the event handler above does not know them: nobody blinks. */
void ChichiSally_Blink(Actor *a, int command)
{
    switch (command) {
    case -1:
        chichi_sally_blinks = 0;
        chichi_sally_blink_time = 0;
        chichi_sally_eye = 0;
        break;
    case 1:
        if (chichi_sally_blinks == 0) {
            chichi_sally_blinks = 1;
            chichi_sally_blink_time = 0;
        }
        break;
    }
    if (chichi_sally_blinks == 1) {
        if (chichi_sally_blink_time < 6)
            chichi_sally_eye = 1;
        else if (chichi_sally_blink_time < 12)
            chichi_sally_eye = 2;
        else if (chichi_sally_blink_time < 18)
            chichi_sally_eye = 1;
        else
            chichi_sally_eye = 0;
        ChichiSally_Event(a, chichi_sally_eye + 101);
        ChichiSally_Event(a, chichi_sally_eye + 104);
        chichi_sally_blink_time += g_FrameStep;
        if (chichi_sally_eye == 0)
            chichi_sally_blinks = 0;
    }
}

void ChichiSally_PrePose(Actor *a)
{
    ChichiSally_HeadsUpdate(a);
}

void ChichiSally_PostPose(Actor *a)
{
    u32 i;

    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            ChichiSally_Blink(a, 1);
        else
            ChichiSally_Blink(a, 0);
    }
    ChichiSally_LightIfShown(a, CHICHI);
    ChichiSally_AttackUpdate(a);
}

void ChichiSally_CompanionPost(Actor *a)
{
    ChichiSally_LightIfShown(a, SALLY);
}

/* On every load, and when a match starts again. */
void ChichiSally_Setup(Actor *a)
{
    a->active = 1;
    a->shown_a = 1;
    a->shown_b = 1;
    ChichiSally_Event(a, 0);
    ChichiSally_Blink(a, -1);
    ChichiSally_HeadReset(a);
    ChichiSally_AttackReset();
}

/* ---- drawing the model ---- */

/* What Mesh_Draw works in, and the walk's own variables. A walk is a function inside the function (GNU C): it uses them
 * as they are, through a pointer that the compiler passes in v0. */
#define DRAW_WORK \
    u32 seam_xy[0x1E00]; \
    u16 seam_z[0x1E00]; \
    u32 lit[10000]; \
    int number; \
    u8 *packets; \
    u32 *ot;

/* The whole model, node by node. The fifth one the walk comes to is drawn 16 steps nearer than it is. */
void ChichiSally_DrawTreeA(Node *root)
{
    DRAW_WORK

    void ChichiSally_TreeWalkA(Node *n)
    {
        void *mesh;

        if (n == 0)
            return;
        number++;
        packets = n->packets[g_DisplayBuffer];
        if (n->type == 1) {
            mesh = n->mesh;
            SetLightMatrix(&n->light);
            SetRotMatrix(&n->screen);
            SetTransMatrix(&n->screen);
            ot = g_OrderingTable;
            if (number == 4)
                g_OrderingTable -= 16;
            packets = Mesh_Draw(mesh, packets, &n->world, seam_xy, seam_z, lit);
            g_OrderingTable = ot;
        }
        ChichiSally_TreeWalkA(n->sibling);
        ChichiSally_TreeWalkA(n->child);
    }

    number = -1;
    ChichiSally_TreeWalkA(root);
}

/* The same again: the executable calls the first in one place and this one in another. */
void ChichiSally_DrawTreeB(Node *root)
{
    DRAW_WORK

    void ChichiSally_TreeWalkB(Node *n)
    {
        void *mesh;

        if (n == 0)
            return;
        number++;
        packets = n->packets[g_DisplayBuffer];
        if (n->type == 1) {
            mesh = n->mesh;
            SetLightMatrix(&n->light);
            SetRotMatrix(&n->screen);
            SetTransMatrix(&n->screen);
            ot = g_OrderingTable;
            if (number == 4)
                g_OrderingTable -= 16;
            packets = Mesh_Draw(mesh, packets, &n->world, seam_xy, seam_z, lit);
            g_OrderingTable = ot;
        }
        ChichiSally_TreeWalkB(n->sibling);
        ChichiSally_TreeWalkB(n->child);
    }

    number = -1;
    ChichiSally_TreeWalkB(root);
}
