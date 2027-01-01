/*
 * overlay.c -- Columbo's overlay (character id 12), BAG2 USA: all 19 routines, in retail's order. Seven of them come from
 * ../shared/, because other characters have the same ones.
 *
 * Retail: BUST2.BIN row 113 child 1 (P1, loaded at 801CC510) and row 114 child 0 (P2, 801D3B64); the second costume's
 * files (rows 185, 186) hold the same bytes. Code ovl+0x0004..0x1784. What he does in plain words: README.md beside this
 * file. Which routines give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "columbo.h"

/* ---- the attack ---- */

#include "../shared/actors.c"

void Columbo_AttackReset(void)
{
    attack.on = 0;
    prop.phase = 0;
    stage_hit = 0;
}

static __inline__ void SetVector(VECTOR *v, s32 x, s32 y, s32 z)
{
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* on stage 11: is the target on the side its event is about? (Likely) */
#define TARGET_ON_STAGE_SIDE() (ON_STAGE_11 && attack_actors[2]->side == g_Stage11Side)
#define TARGET_OFF_STAGE_SIDE() (ON_STAGE_11 && attack_actors[2]->side != g_Stage11Side)

/* Starts an attack of `frames` frames: the prop hangs high above the target, or between it and its companion, and will
 * land when they are over. */
void Columbo_AttackStart(Actor *a, u32 frames, int value)
{
    s16 size;

    Columbo_GetActors(a, attack_actors);
    attack.on = 1;
    attack.phase = 0;
    prop.on = 1;
    prop.phase = PROP_FALLS;
    prop.angle = 0x400;
    prop.step = 0x400 / frames;
    prop.wobble = 0;
    prop.wobbles = 0;
    if (TARGET_ON_STAGE_SIDE()) {
        size = 0x960;
        Stage11_Event3C1C(4);
    } else {
        size = g_StageObject->scale * 4;
    }
    SetVector(&prop.scale, size, size, size);
    prop.height = 0x1400;
    prop.rest_scale = prop.scale;
    if (TARGET_ON_STAGE_SIDE())
        prop.height = 0x2800;
    prop.pos.vx = attack_actors[2]->pos.vx;
    prop.pos.vz = attack_actors[2]->pos.vz;
    prop.pos.vy = prop.height;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        prop.pos.vx = (attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1;
    prop.wide = g_StageObject->scale * 5 >> 2;
    prop.high = g_StageObject->scale * 3 >> 1;
    if (TARGET_OFF_STAGE_SIDE()) {
        prop.wide = (g_StageObject->scale * 0x140 >> 8) / 14;
        prop.high = (g_StageObject->scale * 0x180 >> 8) / 14;
    }
    prop_whistled = 0;
}

/* After a counter: the prop flies from where it is to above the new target, Columbo, in half a bar, and falls again. */
void Columbo_PropRetarget(Actor *a)
{
    s16 size;
    s32 half;
    Prop *p = &prop;

    half = g_MatchSide[a->side].bar_timer >> 1;
    p->angle = 0;
    p->step = 0x400 / half;
    p->from.vx = p->pos.vx;
    p->from.vy = p->pos.vy;
    p->from.vz = p->pos.vz;
    p->height = 0x1400;
    if (TARGET_ON_STAGE_SIDE())
        p->height = 0x2800;
    p->way.vx = attack_actors[2]->pos.vx - p->from.vx;
    p->way.vy = prop.height - p->from.vy;
    p->way.vz = attack_actors[2]->pos.vz - p->from.vz;
    p->wide = g_StageObject->scale * 5 >> 2;
    p->high = g_StageObject->scale * 3 >> 1;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        p->way.vx = ((attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1) - p->from.vx;
    if (ON_STAGE_11) {
        if (attack_actors[2]->side != g_Stage11Side) {
            size = (g_StageObject->scale * 0x400 >> 8) / 14;
            SetVector(&prop.scale, size, size, size);
            p->wide = (g_StageObject->scale * 0x140 >> 8) / 14;
            p->high = (g_StageObject->scale * 0x180 >> 8) / 14;
        } else {
            size = 0x960;
            SetVector(&prop.scale, size, size, size);
        }
    }
    prop_whistled = 0;
    prop.rest_scale = prop.scale;
}

#include "../shared/columbo_attack.c"

/* ---- what falls on the target ---- */

void Columbo_PropUpdate(Actor *a)
{
    switch (prop.phase) {
    case PROP_FALLS:
        Columbo_PropFall();
        Columbo_PropDraw(a);
        break;
    case PROP_LANDS:
        Columbo_PropBounce();
        Columbo_PropDraw(a);
        break;
    case PROP_RETURNS:
        Columbo_PropFlyBack();
        Columbo_PropDraw(a);
        break;
    }
}

/* On the way back to Columbo, along a quarter of a sine. */
void Columbo_PropFlyBack(void)
{
    Prop *p = &prop;

    if (g_PauseFlag == 0) {
        p->angle += p->step * g_FrameStep;
        if (p->angle >= 0x400) {
            p->angle = 0x400;
            p->phase = PROP_FALLS;
        }
        p->pos.vy = (g_SinTable[p->angle & 0xFFF] * p->way.vy >> 12) + p->from.vy;
        p->pos.vx = (g_SinTable[p->angle & 0xFFF] * p->way.vx >> 12) + p->from.vx;
        p->pos.vz = (g_SinTable[p->angle & 0xFFF] * p->way.vz >> 12) + p->from.vz;
    }
}

/* The fall follows the second quarter of a sine, so it gets faster; half-way down it whistles. */
void Columbo_PropFall(void)
{
    if (g_PauseFlag)
        return;
    prop.angle += prop.step * g_FrameStep;
    if (prop.angle >= 0x800)
        prop.angle = 0x800;
    if (prop.angle >= 0x600 && prop_whistled == 0) {
        prop_whistled = 1;
        Sfx_Play(0x1C09, -1, -1, -1);
    }
    prop.pos.vx = attack_actors[2]->pos.vx;
    prop.pos.vy = g_SinTable[prop.angle & 0xFFF] * prop.height >> 12;
    prop.pos.vz = attack_actors[2]->pos.vz;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        prop.pos.vx = (attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1;
    if (prop.angle == 0x800) {
        prop.phase = PROP_LANDS;
        prop.angle = 0;
    }
}

/* Four prop.wobbles on the floor: wider and lower, and the other way round. Each is faster than the one before and half as
 * strong. The loop runs once for every wobble up to the present one and adds to the same angle each time. */
void Columbo_PropBounce(void)
{
    s32 k, step;

    if (g_PauseFlag)
        return;
    for (k = prop.wobbles, step = (k * 16 + 48) * g_FrameStep; k <= prop.wobbles; k++, step += g_FrameStep * 16) {
        prop.wobble += step;
        if (prop.wobble >= 0x800) {
            prop.wobble = 0;
            prop.wobbles++;
            if (prop.wobbles >= 4) {
                prop.wobbles = 3;
                prop.phase = PROP_DONE;
            }
        }
        prop.scale.vx = prop.scale.vz =
            ((prop.rest_scale.vx << 12) + g_SinTable[prop.wobble & 0xFFF] * (prop.wide >> k)) >> 12;
        prop.scale.vy = ((prop.rest_scale.vy << 12) - g_SinTable[prop.wobble & 0xFFF] * (prop.high >> k)) >> 12;
    }
}

/* The prop is the third model of his package. It is lit and placed as the target is, or as Columbo on the way back. */
void Columbo_PropDraw(Actor *a)
{
    MATRIX m, view;
    Actor *near;

    Copy32Bytes(&m, &g_IdentityMatrix);
    m.t[0] = prop.pos.vx;
    m.t[1] = prop.pos.vy;
    m.t[2] = prop.pos.vz;
    if (prop.phase != PROP_RETURNS)
        near = attack_actors[2];
    else
        near = attack_actors[0];
    Copy32Bytes(&view, &g_CameraView);
    CompMatrix(&g_CameraView, &near->draw, &g_CameraView);
    g_LightSource = &near->light;
    SetColorMatrix(&near->color);
    SetBackColor(near->back_r, near->back_g, near->back_b);
    Object_BuildMatrices(P2 ? g_PropNodesP2 : g_PropNodesP1, &m, &prop.scale.vx);
    ModelNode_DrawIfInFront(P2 ? g_PropNodesP2 : g_PropNodesP1);
    Copy32Bytes(&g_CameraView, &view);
}

/* ---- Columbo himself ---- */

#include "../shared/columbo_node_map.c"

/* his eye: one of three 4 x 28 pictures in VRAM, copied to where his model looks for it in this costume */
#define SHOW_EYE(n) \
    if (columbo_eye != (n)) { \
        tex = CharTexSlots[a->side][12]; \
        r.x = tex[1].x + (n) * 4; \
        r.y = tex[1].y + 0x58; \
        r.w = 4; \
        r.h = 0x1C; \
        if (a->costume == 0) \
            MoveImage(&r, tex[0].x + 0x24, tex[0].y + 0x68); \
        else \
            MoveImage(&r, tex[0].x + 2, tex[0].y + 0xC0); \
        columbo_eye = (n); \
    }

/* The events his clips send: 0 resets his eye, 101..103 show it, 901..903 shake the pad of a player in a match. */
void Columbo_Event(Actor *a, unsigned code)
{
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 101:
        SHOW_EYE(0)
        break;
    case 102:
        SHOW_EYE(1)
        break;
    case 103:
        SHOW_EYE(2)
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
        columbo_eye = 0xFF;
        Columbo_Event(a, 101);
        break;
    }
}

void Columbo_AttackEvent(Actor *a, int value, int frames)
{
    Columbo_AttackStart(a, frames, value);
}

#include "../shared/columbo_blink.c"

void Columbo_PrePose(Actor *a)
{
}

/* Every frame, after his pose: the blink (a new one starts in 1 of 256 frames) and the attack. */
void Columbo_PostPose(Actor *a)
{
    u32 i;

    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            Columbo_Blink(a, 1);
        else
            Columbo_Blink(a, 0);
    }
    Columbo_AttackUpdate(a);
}

/* On every load, and when a match starts again. */
void Columbo_Setup(Actor *a)
{
    Columbo_Event(a, 0);
    Columbo_Blink(a, -1);
    Columbo_AttackReset();
}
