/*
 * overlay.c -- Sushi Boy's overlay (character id 13), BAG2 USA: all 49 routines, in retail's order. 39 of them come from
 * ../shared/: his attack is Comet's, and his blink is Columbo's.
 *
 * Retail: BUST2.BIN row 121 child 1 (P1, loaded at 801CC510) and row 122 child 0 (P2, 801D3B64); the second costume's files
 * hold the same bytes. Code ovl+0x0004..0x4630. What they do in plain words: README.md beside this file. Which routines
 * give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "sushi_boy.h"

/* ---- the glow and its trail ---- */

/* The trail's sprites start at one place above node 0, each linked to the one before it and the one behind it. */
void SushiBoy_TrailInit(Actor *a)
{
    Node *n = a->nodes;
    Trail *p;
    s16 i;

    sushi_boy_pulse = 0;
    ApplyMatrixSV(&n->world, &sushi_boy_trail_start, &sushi_boy_glow);
    sushi_boy_glow.vx += n->world.t[0];
    sushi_boy_glow.vy += n->world.t[1];
    sushi_boy_glow.vz += n->world.t[2];
    p = sushi_boy_trail;
    for (i = 0; i < TRAIL; i++) {
        p->leader = i == 0 ? 0 : p - 1;
        p->next = i == TRAIL - 1 ? 0 : p + 1;
        p->at.vx = sushi_boy_glow.vx;
        p->at.vy = sushi_boy_glow.vy;
        p->at.vz = sushi_boy_glow.vz;
        p++;
    }
}

void SushiBoy_TrailUpdate(Actor *a)
{
    if (a->active == 1 && a->shown_a == 1 && a->shown_b == 1)
        SushiBoy_TrailDraw(a);
}

/* the glow's picture, red, half-transparent and as large as he is */
#define GLOW(at) \
    Sprite3D_DrawFT4(red, 0, 0, at, tex->u + 160, tex->v + 192, tex->clut + 640, 32, 32, tex->tpage, size, 2, \
                     g_OrderingTable)

/* The glow pulses, about 85 frames from dark to dark, and each sprite of the trail takes the place its leader had one frame
 * ago. */
void SushiBoy_TrailDraw(Actor *a)
{
    TexRecord *tex = CharTexSlots[a->side][SUSHI_BOY];
    Node *n = a->nodes;
    u8 red;
    s32 size, i;
    MATRIX m;
    Trail *p, *leader;

    sushi_boy_pulse += g_FrameStep * 24;
    if (sushi_boy_pulse >= 0x800)
        sushi_boy_pulse -= 0x800;
    red = (g_SinTable[sushi_boy_pulse & 0xFFF] * 0x80) >> 12;
    ApplyMatrixSV(&n->world, &sushi_boy_glow_place, &sushi_boy_glow);
    sushi_boy_glow.vx += n->world.t[0];
    sushi_boy_glow.vy += n->world.t[1];
    sushi_boy_glow.vz += n->world.t[2];
    size = (s16)((((((a->scale_a.vy * a->scale_b.vy) >> 12) * a->scale_c.vy) >> 12) * 5) >> 3);
    CompMatrix(&g_CameraView, &a->draw, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    GLOW(&sushi_boy_glow);
    p = sushi_boy_trail;
    p->old.vx = p->at.vx = sushi_boy_glow.vx;
    p->old.vy = p->at.vy = sushi_boy_glow.vy;
    p->old.vz = p->at.vz = sushi_boy_glow.vz;
    for (p = p->next; p != 0; p = p->next) {
        p->old.vx = p->at.vx;
        p->old.vy = p->at.vy;
        p->old.vz = p->at.vz;
        leader = p->leader;
        p->at.vx = leader->old.vx;
        p->at.vy = leader->old.vy;
        p->at.vz = leader->old.vz;
    }
    for (i = 0; i < TRAIL; i++)
        GLOW(&sushi_boy_trail[i].at);
}

/* ---- the attack: a cage ---- */

#include "../shared/actors.c"
#include "../shared/cage.c"
#include "../shared/sprite_turned.c"
#include "../shared/sprite_standing.c"

/* ---- Sushi Boy himself ---- */

/* Which channel of a clip moves which node, and which node each body part is (retail goes by the nodes here). */
void SushiBoy_NodeMap(Actor *a)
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
    channel[13] = 14;
    channel[14] = 15;
    channel[15] = 16;
    channel[16] = 17;
    channel[17] = 18;
    part[0] = 0;
    part[1] = 2;
    part[2] = 3;
    part[9] = 5;
    part[10] = 6;
    part[11] = 7;
    part[12] = 8;
    part[4] = 12;
    part[5] = 13;
    part[6] = 14;
    part[3] = 15;
    part[7] = 16;
    part[8] = 17;
    a->head = 9;
    a->chest = 9;
    a->hand_a = 8;
    a->hand_b = 6;
}

/* Copies a version of his first palette (16 colours, one row of VRAM) over the one in use, unless it is there already. */
void SushiBoy_PaletteSet(Actor *a, int version)
{
    TexRecord *tex;
    RECT r;

    if (sushi_boy_palette == version)
        return;
    tex = CharTexSlots[a->side][SUSHI_BOY];
    r.x = tex->clut_x;
    r.y = tex->clut_y + sushi_boy_palette_step[version];
    r.w = 16;
    r.h = 1;
    MoveImage(&r, tex->clut_x, tex->clut_y);
    sushi_boy_palette = version;
}

/* copies shape n of the eyes over the eyes, unless it is there already */
#define EYES(n) \
    if (sushi_boy_eyes != (n)) { \
        tex = CharTexSlots[a->side][SUSHI_BOY]; \
        r.x = tex->x + 48; \
        r.y = tex->y + (n) * 48; \
        r.w = 8; \
        r.h = 48; \
        MoveImage(&r, tex->x + 4, tex->y); \
        sushi_boy_eyes = (n); \
    }

/* the same for the mouth */
#define MOUTH(n) \
    if (sushi_boy_mouth != (n)) { \
        tex = CharTexSlots[a->side][SUSHI_BOY]; \
        r.x = tex->x + (n) * 20; \
        r.y = tex->y + 192; \
        r.w = 20; \
        r.h = 40; \
        MoveImage(&r, tex->x + 14, tex->y); \
        sushi_boy_mouth = (n); \
    }

/* The events his clips send: 0 everything as at the start; 1 and 2301 hand A's shape, 4 and 2300 hand B's; 101..103 the
 * eyes, 201 / 202 the mouth; 901..903 shake the pad of a player in a match. */
void SushiBoy_Event(Actor *a, unsigned code)
{
    Node *n = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 1:
        n[13].child = &n[14];
        sushi_boy_shown_a = a->part[6] = 14;
        break;
    case 4:
        n[16].child = &n[17];
        sushi_boy_shown_b = a->part[8] = 17;
        break;
    case 101:
        EYES(0)
        break;
    case 102:
        EYES(1)
        break;
    case 103:
        EYES(2)
        break;
    case 201:
        MOUTH(0)
        break;
    case 202:
        MOUTH(1)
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
    case 2300:
        n[16].child = &n[18];
        sushi_boy_shown_b = a->part[8] = 18;
        break;
    case 2301:
        n[13].child = &n[20];
        sushi_boy_shown_a = a->part[6] = 20;
        break;
    case 0:
        sushi_boy_eyes = 0xFF;
        sushi_boy_mouth = 0xFF;
        SushiBoy_Event(a, 1);
        SushiBoy_Event(a, 4);
        SushiBoy_Event(a, 101);
        SushiBoy_Event(a, 201);
        break;
    }
}

void SushiBoy_AttackEvent(Actor *a, int value, int frames)
{
    SushiBoy_AttackStart(a, frames, value);
}

#include "../shared/blink_plain.c"

void SushiBoy_PrePose(Actor *a)
{
}

/* His mouth changes every 120 frames and his first palette every 32; about every 256th frame he blinks. */
void SushiBoy_PostPose(Actor *a)
{
    u32 i;

    SushiBoy_Event(a, (g_MatchTimer / 120 & 1) + 201);
    SushiBoy_PaletteSet(a, (u8)g_MatchTimer >> 5);
    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            SushiBoy_Blink(a, 1);
        else
            SushiBoy_Blink(a, 0);
    }
    SushiBoy_AttackUpdate(a);
    SushiBoy_TrailUpdate(a);
}

/* node d starts as node s does */
#define COPY_POSE(n, d, s) ((n)[d].local = (n)[s].local, (n)[d].bind = (n)[s].bind)

/* On every load, and when a match starts again: the hands' other shapes get the place of the first ones. */
void SushiBoy_Setup(Actor *a)
{
    Node *n;

    n = a->nodes;
    COPY_POSE(n, 18, 17);
    n[18].child = &n[19];
    COPY_POSE(n, 20, 14);
    SushiBoy_Event(a, 0);
    SushiBoy_Blink(a, -1);
    sushi_boy_palette = 0xFF;
    SushiBoy_AttackReset(a);
    SushiBoy_TrailInit(a);
}
