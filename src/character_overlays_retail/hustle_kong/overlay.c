/*
 * overlay.c -- Hustle Kong's overlay (character id 17), BAG2 USA: all 35 routines, in retail's order. 29 of them come from
 * ../shared/: his attack is Hiro's, and his blink is Columbo's.
 *
 * Retail: BUST2.BIN row 115 child 1 (P1, loaded at 801CC510) and row 116 child 0 (P2, 801D3B64); the second costume's files
 * hold the same bytes. Code ovl+0x0004..0x2D20. What they do in plain words: README.md beside this file. Which routines
 * give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "hustle_kong.h"

/* ---- the attack: a card ---- */

#include "../shared/actors.c"
#include "../shared/card.c"

/* ---- Hustle Kong himself ---- */

/* Which channel of a clip moves which node (each its own), and which node each body part is. */
void HustleKong_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    channel[0] = 0;
    channel[1] = 1;
    channel[2] = 2;
    channel[3] = 3;
    channel[4] = 4;
    channel[5] = 5;
    channel[6] = 6;
    channel[7] = 7;
    channel[8] = 8;
    channel[9] = 9;
    channel[10] = 10;
    channel[11] = 11;
    channel[12] = 12;
    channel[13] = 13;
    channel[14] = 14;
    channel[15] = 15;
    channel[16] = 16;
    channel[17] = 17;
    channel[18] = 18;
    part[0] = 0;
    part[1] = 1;
    part[2] = 2;
    part[3] = 3;
    part[4] = 4;
    part[5] = 6;
    part[6] = 8;
    part[9] = 16;
    part[8] = 13;
    part[7] = 11;
    part[12] = 14;
    part[13] = 15;
    part[10] = 17;
    part[11] = 18;
    a->head = 12;
    a->hand_b = 5;
    a->hand_a = 7;
    a->chest = 8;
}

/* copies shape n of the eyes, which is at x, over the eyes, unless it is there already */
#define EYES(n, at_x) \
    if (hustle_kong_eyes != (n)) { \
        tex = CharTexSlots[a->side][HUSTLE_KONG]; \
        r.x = tex->x + (at_x); \
        r.y = tex->y; \
        r.w = 8; \
        r.h = 51; \
        MoveImage(&r, tex->x + 4, tex->y + 16); \
        hustle_kong_eyes = (n); \
    }

/* The events his clips send: 0 the eyes as at the start; 1..3 hand A's shape, 4..6 hand B's; 101..103 the eyes; 901..903
 * shake the pad of a player in a match. */
void HustleKong_Event(Actor *a, unsigned code)
{
    Node *n = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 1:
        n[14].child = &n[15];
        hustle_kong_shown_a = a->part[13] = 15;
        break;
    case 2:
        n[14].child = &n[19];
        hustle_kong_shown_a = a->part[13] = 19;
        break;
    case 3:
        n[14].child = &n[21];
        hustle_kong_shown_a = a->part[13] = 21;
        break;
    case 4:
        n[17].child = &n[18];
        hustle_kong_shown_b = a->part[11] = 18;
        break;
    case 5:
        n[17].child = &n[20];
        hustle_kong_shown_b = a->part[11] = 20;
        break;
    case 6:
        n[17].child = &n[22];
        hustle_kong_shown_b = a->part[11] = 22;
        break;
    case 101:
        EYES(0, 30)
        break;
    case 102:
        EYES(1, 14)
        break;
    case 103:
        EYES(2, 22)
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
        hustle_kong_eyes = 0xFF;
        HustleKong_Event(a, 101);
        break;
    }
}

void HustleKong_AttackEvent(Actor *a, int value, int frames)
{
    HustleKong_AttackStart(a, frames, value);
}

#include "../shared/blink_plain.c"

void HustleKong_PrePose(Actor *a)
{
}

/* About every 256th frame he blinks. */
void HustleKong_PostPose(Actor *a)
{
    u32 i;

    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            HustleKong_Blink(a, 1);
        else
            HustleKong_Blink(a, 0);
    }
    HustleKong_AttackUpdate(a);
}

/* node d starts as node s does */
#define COPY_POSE(n, d, s) ((n)[d].local = (n)[s].local, (n)[d].bind = (n)[s].bind)

/* On every load, and when a match starts again: the hands' other shapes get the place of the first ones. */
void HustleKong_Setup(Actor *a)
{
    Node *n;

    n = a->nodes;
    COPY_POSE(n, 19, 15);
    COPY_POSE(n, 20, 18);
    COPY_POSE(n, 21, 15);
    COPY_POSE(n, 22, 18);
    HustleKong_Event(a, 0);
    HustleKong_Blink(a, -1);
    HustleKong_AttackReset(a);
}
