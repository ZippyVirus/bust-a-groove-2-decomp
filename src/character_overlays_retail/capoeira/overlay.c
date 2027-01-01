/*
 * overlay.c -- Capoeira's overlay (character id 10), BAG2 USA: all 27 routines, in retail's order. The first 18 come from
 * ../shared/, because Chichi and Sally have the same ones.
 *
 * Retail: BUST2.BIN row 89 child 1 (P1, loaded at 801CC510) and row 90 child 0 (P2, 801D3B64); the second costume's
 * files (rows 161, 162) hold the same bytes. Code ovl+0x0064..0x2D60. What he does in plain words: README.md beside this
 * file. Which routines give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "capoeira.h"

/* ---- the attack: a flying saucer ---- */

#include "../shared/actors.c"
#include "../shared/ufo.c"

/* ---- his palette ---- */

void Capoeira_FlashOff(Actor *a)
{
    capoeira_flashes = 0;
}

#define SET_COLOUR(r, g, b) (capoeira_rgb[0] = (r), capoeira_rgb[1] = (g), capoeira_rgb[2] = (b))

/* the whole palette in one colour, but for entry 0, which is transparent, and to VRAM with it */
#define LOAD_PALETTE() \
    for (i = 1; i < 16; i++) \
        capoeira_palette[i] = capoeira_rgb[0] | capoeira_rgb[1] << 5 | capoeira_rgb[2] << 10; \
    capoeira_palette[0] = 0; \
    tex = CharTexSlots[a->side][CAPOEIRA]; \
    r.x = tex->clut_x; \
    r.y = tex->clut_y; \
    r.w = 16; \
    r.h = 1; \
    LoadImage(&r, capoeira_palette)

/* Event 2000: the palette begins to flash. 2001: it stops, in its light colour. */
void Capoeira_PaletteEvent(Actor *a, int event)
{
    s16 code = event;
    TexRecord *tex;
    RECT r;
    int i;

    switch (code) {
    case 2000:
        capoeira_flashes = 1;
        SET_COLOUR(31, 30, 19);
        break;
    case 2001:
        capoeira_flashes = 0;
        SET_COLOUR(31, 30, 19);
        LOAD_PALETTE();
        break;
    }
}

/* While it flashes: dark for 4 frames of 16. */
void Capoeira_PaletteCycle(Actor *a)
{
    TexRecord *tex;
    RECT r;
    s8 old;
    int i;

    if (capoeira_flashes == 0)
        return;
    old = capoeira_rgb[0];
    if ((g_MatchTimer >> 2 & 3) == 0) {
        SET_COLOUR(16, 15, 4);
    } else {
        SET_COLOUR(31, 30, 19);
    }
    if (old == capoeira_rgb[0])
        return;
    LOAD_PALETTE();
}

/* ---- Capoeira himself ---- */

/* His clips move node n with channel n. */
void Capoeira_NodeMap(Actor *a)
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
    part[7] = 16;
    part[8] = 13;
    part[9] = 11;
    part[10] = 14;
    part[11] = 15;
    part[12] = 17;
    part[13] = 18;
    a->head = 12;
    a->hand_b = 5;
    a->hand_a = 7;
    a->chest = 8;
}

/* The events his clips send: 0 resets his hands, 1..3 and 4..6 show a shape of one hand and of the other, 901..903 shake
 * the pad of a player in a match, 2000 and 2001 flash his palette. */
void Capoeira_Event(Actor *a, unsigned code)
{
    Node *n = a->nodes;

    switch (code) {
    case 1:
        n[14].child = &n[15];
        capoeira_hand_a = a->part[11] = 15;
        break;
    case 2:
        n[14].child = &n[19];
        capoeira_hand_a = a->part[11] = 19;
        break;
    case 3:
        n[14].child = &n[21];
        capoeira_hand_a = a->part[11] = 21;
        break;
    case 4:
        n[17].child = &n[18];
        capoeira_hand_b = a->part[13] = 18;
        break;
    case 5:
        n[17].child = &n[20];
        capoeira_hand_b = a->part[13] = 20;
        break;
    case 6:
        n[17].child = &n[22];
        capoeira_hand_b = a->part[13] = 22;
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
    case 2000:
    case 2001:
        Capoeira_PaletteEvent(a, (s16)code);
        break;
    case 0:
        Capoeira_Event(a, 1);
        Capoeira_Event(a, 4);
        break;
    }
}

void Capoeira_AttackEvent(Actor *a, int value, int frames)
{
    Capoeira_AttackStart(a, frames, value);
}

void Capoeira_PrePose(Actor *a)
{
    Capoeira_PaletteCycle(a);
}

void Capoeira_PostPose(Actor *a)
{
    Capoeira_AttackUpdate(a);
}

#define PLACE_LIKE(to, from) (n[to].local = n[from].local, n[to].bind = n[from].bind)

/* On every load, and when a match starts again. The other shapes of his hands go where the first ones are. */
void Capoeira_Setup(Actor *a)
{
    Node *n = a->nodes;

    a->active = 1;
    a->shown_a = 1;
    a->shown_b = 1;
    PLACE_LIKE(19, 15);
    PLACE_LIKE(20, 18);
    PLACE_LIKE(21, 15);
    PLACE_LIKE(22, 18);
    Capoeira_Event(a, 0);
    Capoeira_AttackReset();
    Capoeira_FlashOff(a);
}
