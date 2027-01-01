/*
 * overlay.c -- Comet's overlay (character id 2), BAG2 USA: all 49 routines, in retail's order. The first 38 come from
 * ../shared/, because Sushi Boy has the same ones.
 *
 * Retail: BUST2.BIN row 91 child 1 (P1, loaded at 801CC510) and row 92 child 0 (P2, 801D3B64); the second costume's files
 * hold the same bytes. Code ovl+0x0004..0x5314. What they do in plain words: README.md beside this file. Which routines
 * give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "comet.h"

/* ---- the attack: a cage ---- */

#include "../shared/actors.c"
#include "../shared/cage.c"
#include "../shared/sprite_turned.c"
#include "../shared/sprite_standing.c"

/* ---- Comet herself ---- */

/* Which channel of a clip moves which node, for each costume's model. */
void Comet_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    if (a->costume == 0) {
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
        channel[12] = 11;
        channel[14] = 12;
        channel[15] = 13;
        channel[16] = 14;
        channel[17] = 15;
        channel[18] = 16;
        channel[19] = 17;
        channel[20] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 5;
        part[5] = 7;
        part[6] = 9;
        part[7] = 18;
        part[8] = 15;
        part[9] = 12;
        part[10] = 16;
        part[11] = 17;
        part[12] = 19;
        part[13] = 20;
        a->head = 14;
        a->chest = 9;
        a->hand_a = 8;
        a->hand_b = 6;
    } else {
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
        channel[12] = 11;
        channel[14] = 12;
        channel[15] = 13;
        channel[16] = 14;
        channel[18] = 15;
        channel[20] = 16;
        channel[21] = 17;
        channel[23] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 5;
        part[5] = 7;
        part[6] = 9;
        part[7] = 20;
        part[8] = 15;
        part[9] = 12;
        part[10] = 16;
        part[11] = 18;
        part[12] = 21;
        part[13] = 23;
        a->head = 14;
        a->chest = 9;
        a->hand_a = 8;
        a->hand_b = 6;
    }
}

/* What Mesh_Draw works in, and the walk's own variables. A walk is a function inside the function (GNU C): it uses them
 * as they are, through a pointer that the compiler passes in v0. */
#define DRAW_WORK \
    u32 seam_xy[0x1E00]; \
    u16 seam_z[0x1E00]; \
    u32 lit[10000]; \
    int number; \
    u8 *packets; \
    u32 *ot;

/* The whole model in costume 1, node by node. The fifth one the walk comes to is drawn 16 steps nearer than it is. */
void Comet_DrawTreeA(Node *root)
{
    DRAW_WORK

    void Comet_TreeWalkA(Node *n)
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
        Comet_TreeWalkA(n->sibling);
        Comet_TreeWalkA(n->child);
    }

    number = -1;
    Comet_TreeWalkA(root);
}

/* The same for costume 2, where four other nodes are drawn 8 steps nearer. */
void Comet_DrawTreeB(Node *root)
{
    DRAW_WORK

    void Comet_TreeWalkB(Node *n)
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
            switch (number) {
            case 17:
            case 19:
            case 22:
            case 24:
                g_OrderingTable -= 8;
                break;
            }
            packets = Mesh_Draw(mesh, packets, &n->world, seam_xy, seam_z, lit);
            g_OrderingTable = ot;
        }
        Comet_TreeWalkB(n->sibling);
        Comet_TreeWalkB(n->child);
    }

    number = -1;
    Comet_TreeWalkB(root);
}

/* hand `s` shows the shape of node `d`, and the clip's body part r moves that node */
#define SHOW(shown, s, d, r) \
    nodes[comet_joint_##s].child = &nodes[comet_joint_##d]; \
    a->part[comet_joint_##r - comet_joint_ten] = comet_joint_##d; \
    shown = comet_joint_##d;

/* copies shape n of an eye over the eye at x, unless it is there already */
#define EYE(shown, n, at_x) \
    if (shown != (n)) { \
        tex = CharTexSlots[a->side][COMET]; \
        r.x = tex[1].x + 4 + (n) * 18; \
        r.y = tex[1].y + 204; \
        r.w = 10; \
        r.h = 49; \
        MoveImage(&r, tex->x + (at_x), tex->y + 36); \
        shown = (n); \
    }

/* the same for the mouth; its place depends on the costume */
#define MOUTH(n) \
    if (comet_mouth != (n)) { \
        tex = CharTexSlots[a->side][COMET]; \
        if (a->costume == 0) { \
            r.x = tex[1].x + 25; \
        } else { \
            r.x = tex[1].x + 46; \
        } \
        r.y = tex[1].y + 40 + (n) * 40; \
        r.w = 18; \
        r.h = 52; \
        if (a->costume == 0) \
            MoveImage(&r, tex[1].x + 25, tex[1].y); \
        else \
            MoveImage(&r, tex[1].x + 46, tex[1].y); \
        comet_mouth = (n); \
    }

/* The events her clips send: 0 everything as at the start; 1..3 and 1200 hand A's shape, 4..6 and 1201 hand B's; 101..103
 * and 104..106 the eyes, 201 / 202 the mouth; 301 / 302 she blinks by herself or not; 303 / 304 a wink; 901..903 shake the
 * pad of a player in a match. */
void Comet_Event(Actor *a, unsigned code)
{
    Node *nodes = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 1:
        SHOW(comet_shown_a, zero, one, eleven)
        break;
    case 2:
        SHOW(comet_shown_a, zero, two, eleven)
        break;
    case 3:
        SHOW(comet_shown_a, zero, three, eleven)
        break;
    case 4:
        SHOW(comet_shown_b, four, five, twelve)
        break;
    case 5:
        SHOW(comet_shown_b, four, six, twelve)
        break;
    case 6:
        SHOW(comet_shown_b, four, seven, twelve)
        break;
    case 1200:
        SHOW(comet_shown_a, zero, eight, eleven)
        break;
    case 1201:
        SHOW(comet_shown_b, four, nine, twelve)
        break;
    case 101:
        EYE(comet_eye_a, 0, 50)
        break;
    case 102:
        EYE(comet_eye_a, 1, 50)
        break;
    case 103:
        EYE(comet_eye_a, 2, 50)
        break;
    case 104:
        EYE(comet_eye_b, 0, 32)
        break;
    case 105:
        EYE(comet_eye_b, 1, 32)
        break;
    case 106:
        EYE(comet_eye_b, 2, 32)
        break;
    case 201:
        MOUTH(0)
        break;
    case 202:
        MOUTH(1)
        break;
    case 301:
        comet_stares = 0;
        break;
    case 302:
        comet_stares = 1;
        break;
    case 303:
        Comet_Blink(a, 2);
        break;
    case 304:
        Comet_Blink(a, 3);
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
    case 0:
        comet_eye_a = 0xFF;
        comet_eye_b = 0xFF;
        comet_mouth = 0xFF;
        Comet_Event(a, 1);
        Comet_Event(a, 4);
        Comet_Event(a, 101);
        Comet_Event(a, 104);
        Comet_Event(a, 201);
        Comet_Event(a, 301);
        break;
    }
}

void Comet_AttackEvent(Actor *a, int value, int frames)
{
    Comet_AttackStart(a, frames, value);
}

/* One frame of a blink. Command -1: no blink. 1: both eyes blink, if none does. 2, 3: a wink with one eye, which takes
 * longer. 0: go on. */
void Comet_Blink(Actor *a, int command)
{
    switch (command) {
    case -1:
        comet_blinks = 0;
        comet_blink_time = 0;
        comet_eye = 0;
        break;
    case 1:
        if (comet_blinks == 0) {
            comet_blinks = 1;
            comet_blink_time = 0;
        }
        break;
    case 2:
        if (comet_blinks == 0) {
            comet_blinks = 2;
            comet_blink_time = 0;
        }
        return;
    case 3:
        if (comet_blinks == 0) {
            comet_blinks = 3;
            comet_blink_time = 0;
        }
        return;
    }
    switch (comet_blinks) {
    case 1:
        if (comet_blink_time < 6)
            comet_eye = 1;
        else if (comet_blink_time < 12)
            comet_eye = 2;
        else if (comet_blink_time < 18)
            comet_eye = 1;
        else
            comet_eye = 0;
        Comet_Event(a, comet_eye + 101);
        Comet_Event(a, comet_eye + 104);
        comet_blink_time += g_FrameStep;
        if (comet_eye == 0)
            comet_blinks = 0;
        break;
    case 2:
        if (comet_blink_time < 6)
            comet_eye = 1;
        else if (comet_blink_time < 30)
            comet_eye = 2;
        else if (comet_blink_time < 36)
            comet_eye = 1;
        else
            comet_eye = 0;
        Comet_Event(a, comet_eye + 101);
        comet_blink_time += g_FrameStep;
        if (comet_eye == 0)
            comet_blinks = 0;
        break;
    case 3:
        if (comet_blink_time < 6)
            comet_eye = 1;
        else if (comet_blink_time < 30)
            comet_eye = 2;
        else if (comet_blink_time < 36)
            comet_eye = 1;
        else
            comet_eye = 0;
        Comet_Event(a, comet_eye + 104);
        comet_blink_time += g_FrameStep;
        if (comet_eye == 0)
            comet_blinks = 0;
        break;
    }
}

void Comet_PrePose(Actor *a)
{
}

/* Her mouth changes every 120 frames, and about every 256th frame she blinks. */
void Comet_PostPose(Actor *a)
{
    u32 i;

    Comet_Event(a, (g_MatchTimer / 120 & 1) + 201);
    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0 && comet_stares == 0)
            Comet_Blink(a, 1);
        else
            Comet_Blink(a, 0);
    }
    Comet_AttackUpdate(a);
}

/* node d starts as node s does */
#define COPY_POSE(n, d, s) ((n)[d].local = (n)[s].local, (n)[d].bind = (n)[s].bind)

/* On every load, and when a match starts again: the hands' other shapes get the place of the first one.
 *
 * The names of the node numbers matter: the compiler orders the addresses by a hash of them, and with others $t8 and $t9
 * have each other's. These fit; whether they are the original's is Unknown. */
void Comet_Setup(Actor *a)
{
    Node *n;

    if (a->costume == 0) {
        comet_joint_zero = 16;
        comet_joint_one = 17;
        comet_joint_two = 21;
        comet_joint_three = 22;
        comet_joint_four = 19;
        comet_joint_five = 20;
        comet_joint_six = 23;
        comet_joint_seven = 24;
        comet_joint_eight = 26;
        comet_joint_nine = 25;
        comet_joint_ten = 27;
        comet_joint_eleven = 38;
        comet_joint_twelve = 40;
    } else {
        comet_joint_zero = 16;
        comet_joint_one = 18;
        comet_joint_two = 25;
        comet_joint_three = 26;
        comet_joint_four = 21;
        comet_joint_five = 23;
        comet_joint_six = 27;
        comet_joint_seven = 28;
        comet_joint_eight = 30;
        comet_joint_nine = 29;
        comet_joint_ten = 31;
        comet_joint_eleven = 42;
        comet_joint_twelve = 44;
    }
    n = a->nodes;
    COPY_POSE(n, comet_joint_two, comet_joint_one);
    COPY_POSE(n, comet_joint_six, comet_joint_five);
    COPY_POSE(n, comet_joint_three, comet_joint_one);
    COPY_POSE(n, comet_joint_seven, comet_joint_five);
    COPY_POSE(n, comet_joint_eight, comet_joint_one);
    COPY_POSE(n, comet_joint_nine, comet_joint_five);
    n[comet_joint_two].sibling = n[comet_joint_one].sibling;
    n[comet_joint_three].sibling = n[comet_joint_one].sibling;
    n[comet_joint_eight].sibling = n[comet_joint_one].sibling;
    n[comet_joint_six].sibling = n[comet_joint_five].sibling;
    n[comet_joint_seven].sibling = n[comet_joint_five].sibling;
    n[comet_joint_nine].sibling = n[comet_joint_five].sibling;
    Comet_Event(a, 0);
    Comet_Blink(a, -1);
    Comet_AttackReset(a);
}
