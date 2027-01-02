/*
 * McLoad (character id 16): all routines of his overlay.
 *
 * His attack is the seven props of ../shared/props.c: they come from his head and fly at the opponent's. Otherwise his overlay
 * has his eyes, which blink now and then, and a shake of the head that some of his clips ask for.
 *
 * Checked against retail by tools/test_character_overlays.py and, for the bytes, by tools/overlay_copies_diff.py.
 */
#include "mcload.h"

/* ---- the attack ---- */

#include "../shared/actors.c"

/* An attack starts: the props wait over his head, the rings and the sparkles begin to circle. */
void McLoad_AttackStart(Actor *a, u32 frames, int value)
{
    SVECTOR to, way, from;
    Prop *p = props;
    Actor *target;
    int head, target_head, vx, ax, wait, flight, circle;
    s16 i;

    if (value != 0)
        return;
    McLoad_GetActors(a, props_actor);
    LAUNCH_ALOFT(500)
    wait = (frames >> 2) * 4 - (frames >> 5);
    flight = frames - wait;
    circle = wait - 2;
    if (flight == 0)
        flight = 1;
    LAUNCH_FLIGHT(wait, flight)
    props_missed = 0;
    props_power = 0;
    props_on = 1;
    props_phase_step = 0x800 / circle;
    props_phase = 0;
    McLoad_SparklesInit();
    McLoad_RingsInit();
    props_show = SHOW_CIRCLES;
    McLoad_SparksClear();
    McLoad_SoundsInit();
    if (ON_STAGE_11) {
        Stage11_Event3C1C(1);
        props_stage_told = 0;
    }
}

/* Moves and draws the props, then the rings and the sparkles. */
void McLoad_PropsUpdate(Actor *a)
{
    Prop *p = props;
    Actor *target;
    int head, there;
    s16 i;

    for (i = 0; i < PROPS; i++) {
        switch (p->state) {
        case PROP_WAITS:
            p->delay -= g_FrameStep;
            if (p->delay <= 0) {
                if (props_show == SHOW_CIRCLES)
                    props_show = SHOW_BURSTS;
                p->shown = 1;
                p->state = PROP_FLIES;
            }
            break;
        case PROP_FLIES:
            if (props_missed == 1)
                p->state = PROP_MISSES;
            target = g_DancerObjects[a->side ^ 1][0];
            head = target->head;
            props_target.vx = target->nodes[head].world.t[0];
            props_target.vy = target->nodes[head].world.t[1];
            props_target.vz = target->nodes[head].world.t[2];
            Effect_DancerPoint(&props_target, &props_target, a->side ^ 1);
            there = McLoad_LineStep(p->pos.vx, p->pos.vy, props_target.vx, props_target.vy, &p->pos, p->vx);
            p->vx += p->ax;
            p->size += 100;
            if (there == 1) {
                McLoad_SparkAt(i, &p->pos);
                p->vx = rand() % 128 - 64;
                p->state = PROP_TUMBLES;
            }
            break;
        case PROP_MISSES:
            p->size -= 200;
            if (p->size <= 0)
                p->size = 0;
            McLoad_LineStep(p->pos.vx, p->pos.vy, props_target.vx, props_target.vy, &p->pos, p->vx);
            break;
        case PROP_TUMBLES:
            p->pos.vy -= p->vy;
            p->pos.vx += p->vx;
            p->pos.vz += p->vx >> 1;
            p->vy += 25;
            p->turn.vz += p->vy * 2;
            p->turn.vx += 50;
            if (p->turn.vx > 0x400)
                p->turn.vx = 0x400;
            if (p->pos.vy <= 50)
                p->state = PROP_LIES;
            break;
        case PROP_LIES:
            p->life -= g_FrameStep;
            p->size -= 50;
            if (p->size <= 0)
                p->size = 0;
            p->turn.vx += 50;
            if (p->turn.vx > 0x400)
                p->turn.vx = 0x400;
            if (p->life <= 0) {
                p->shown = 0;
                p->state = PROP_GONE;
            }
            break;
        case PROP_GONE:
            break;
        }
        p++;
    }
    McLoad_SoundsUpdate();
    {
        VECTOR unused = {0x1000, 0x1000, 0x1000, 0};
        SVECTOR at = {0, 0, 0, 0};
        MATRIX view;

        if (ON_STAGE_11 && (a->side ^ 1) != g_Stage11Side && props[0].state >= PROP_TUMBLES && props_stage_told == 0)
            props_stage_told = Stage11_Event3C78(1, &at, &unused, 0);
        if (props[PROPS - 1].state == PROP_GONE || props[PROPS - 1].size <= 0)
            props_on = 0;
        Copy32Bytes(&view, &g_CameraView);
        CompMatrix(&g_CameraView, &g_StageObject->matrix, &g_CameraView);
        p = props;
        for (i = 0; i < PROPS; i++) {
            if (p->shown == 1)
                McLoad_PropDraw(a, i);
            p++;
        }
        Copy32Bytes(&g_CameraView, &view);
    }
    props_view = g_CameraView;
    CompMatrix(&props_view, &props_actor[0]->draw, &props_view);
    switch (props_show) {
    case SHOW_CIRCLES:
        props_phase += props_phase_step * g_FrameStep;
        if (props_phase > 0x800)
            props_phase = 0x800;
        McLoad_SparklesUpdate(a);
        McLoad_RingsUpdate(a);
        break;
    case SHOW_BURSTS:
        McLoad_SparkleScatter(a);
        props_show = SHOW_FALLS;
        break;
    case SHOW_FALLS:
        McLoad_SparkleFall(a);
        break;
    }
}

#include "../shared/chain_follow.c"
#include "../shared/props.c"

/* the picture a sparkle shows now */
#define SPARKLE_DRAW(s) \
    Sprite3D_DrawFT4(128, 128, 128, &s->pos, tex->u + sparkle_cell[s->frame].u, tex->v + sparkle_cell[s->frame].v, \
                     tex->clut + 64, sparkle_cell[s->frame].w, sparkle_cell[s->frame].h, tex->tpage, s->size, 2, \
                     g_OrderingTable - 0x20)

/* the trails of all sparkles, smaller and darker */
#define TRAILS_DRAW() \
    for (i = 0; i < SPARKLES; i++) { \
        for (j = 0; j < TRAIL; j++) { \
            Sprite3D_DrawFT4(100, 100, 100, &trails[i][j].pos, tex->u + sparkle_cell[0].u, tex->v + sparkle_cell[0].v, \
                             tex->clut + 64, sparkle_cell[0].w, sparkle_cell[0].h, tex->tpage, 32, 2, g_OrderingTable - 0x20); \
        } \
    }

void McLoad_SparklesInit(void)
{
    Sparkle *s = sparkles;
    s16 i;

    for (i = 0; i < SPARKLES; i++) {
        s->pos.vx = 0;
        s->pos.vy = 0;
        s->pos.vz = 0;
        s->angle = i * 585;
        s->height = rand() % 0x1000;
        s->size = 32;
        s->frame = 0;
        s->unk1A = 0;
        s++;
    }
    {
        SVECTOR zero = {0, 0, 0, 0};
        s16 k;

        for (k = 0; k < SPARKLES; k++)
            McLoad_ChainInit(trails[k], &zero, TRAIL);
    }
}

/* The sparkles circle on a sphere round a place 300 behind his head. */
void McLoad_SparklesUpdate(Actor *a)
{
    SVECTOR centre;
    Sparkle *s = sparkles;
    TexRecord *tex = RING_TEX;
    int head = a->head;
    u16 angle, height;
    s16 i, j;

    centre.vx = a->nodes[head].world.t[0];
    centre.vy = a->nodes[head].world.t[1];
    centre.vz = a->nodes[head].world.t[2] + 300;
    sparkle_radius = (g_SinTable[(props_phase & 0xFFF) + 0x400] * 25 >> 8) + 400;
    SetRotMatrix(&props_view);
    SetTransMatrix(&props_view);
    for (i = 0; i < SPARKLES; i++) {
        height = s->height & 0xFFF;
        angle = s->angle & 0xFFF;
        s->height = (s->height + g_FrameStep * 50) & 0xFFF;
        s->angle = (s->angle + g_FrameStep * 40) & 0xFFF;
        s->pos.vx = centre.vx + (g_SinTable[angle] * sparkle_radius >> 12);
        s->pos.vy = centre.vy + (g_SinTable[height + 0x400] * sparkle_radius >> 12);
        s->pos.vz = centre.vz + (g_SinTable[angle + 0x400] * sparkle_radius >> 12);
        SPARKLE_DRAW(s);
        s->size += 6;
        if (s->size >= 80)
            s->size = 80;
        s->frame = (s->frame + 1) & 3;
        McLoad_ChainFollow(&s->pos, trails[i]);
        s++;
    }
    TRAILS_DRAW()
}

/* The sparkles fly apart, each one from its own frame on. */
void McLoad_SparkleFall(Actor *a)
{
    Sparkle *s = sparkles;
    TexRecord *tex = RING_TEX;
    s16 i, j;

    SetRotMatrix(&props_view);
    SetTransMatrix(&props_view);
    for (i = 0; i < SPARKLES; i++) {
        s->delay -= g_FrameStep;
        if (s->delay <= 0) {
            s->pos.vx += s->dx;
            s->pos.vy += s->dy;
            s->dx -= 2;
            SPARKLE_DRAW(s);
            s->frame = (s->frame + 1) & 3;
            McLoad_ChainFollow(&s->pos, trails[i]);
        }
        s++;
    }
    TRAILS_DRAW()
}

/* ---- the attack's sounds ---- */

void McLoad_SoundsInit(void)
{
    Sound *s = mcload_sounds;
    s16 delay[3] = {0, 35, 55};
    s16 i;

    for (i = 0; i < 3; i++) {
        s->played = 0;
        s->delay = delay[i];
        s++;
    }
}

/* Once the first prop is off, each sound plays when its time has come. */
void McLoad_SoundsUpdate(void)
{
    Sound *s = mcload_sounds;
    s16 i;

    if (props[0].state > PROP_WAITS) {
        for (i = 0; i < 3; i++) {
            s->delay -= g_FrameStep;
            if (s->delay <= 0 && s->played == 0) {
                Sfx_Play((u16)mcload_sfx[i], -1, -1, -1);
                s->played = 1;
            }
            s++;
        }
    }
}

/* ---- the head shake ---- */

void McLoad_ShakeOff(Actor *a)
{
    mcload_shake.state = SHAKE_OFF;
}

/* 2600 starts the shake; 2601 ends it, when the head is in the middle again. */
void McLoad_ShakeEvent(Actor *a, s16 code)
{
    switch (code) {
    case 2600:
        mcload_shake.state = SHAKE_ON;
        mcload_shake.phase = 0;
        mcload_shake.speed = 32;
        break;
    case 2601:
        if (mcload_shake.phase != 0)
            mcload_shake.state = SHAKE_ENDS;
        else
            mcload_shake.state = SHAKE_OFF;
        break;
    }
}

void McLoad_ShakeIfOn(Actor *a)
{
    if (mcload_shake.state != SHAKE_OFF)
        McLoad_Shake(a);
}

/* Node 18 turns about x, and nothing else of its pose is left. */
void McLoad_Shake(Actor *a)
{
    Node *node = &a->nodes[18];
    int angle;

    mcload_shake.phase += mcload_shake.speed * g_FrameStep;
    if (mcload_shake.phase >= 0x800) {
        if (mcload_shake.state == SHAKE_ON) {
            mcload_shake.phase &= 0x7FF;
        } else {
            mcload_shake.phase = 0;
            mcload_shake.state = SHAKE_OFF;
        }
    }
    angle = g_SinTable[mcload_shake.phase & 0xFFF] * 3 >> 6;
    COPY_ROTATION(node->local, &g_IdentityMatrix);
    RotMatrixX(angle, node->local);
}

/* ---- McLoad himself ---- */

/* Which channel of a clip moves which node (each its own), and which node each body part is. */
void McLoad_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    channel[0] = 0;
    channel[1] = 1;
    channel[2] = 2;
    channel[3] = 3;
    channel[9] = 4;
    channel[10] = 5;
    channel[11] = 6;
    channel[12] = 7;
    channel[13] = 8;
    channel[14] = 9;
    channel[15] = 10;
    channel[16] = 11;
    channel[17] = 12;
    channel[21] = 13;
    channel[22] = 14;
    channel[23] = 15;
    channel[24] = 16;
    channel[25] = 17;
    channel[26] = 18;
    part[0] = 0;
    part[1] = 1;
    part[2] = 4;
    part[3] = 6;
    part[4] = 2;
    part[5] = 3;
    part[14] = 9;
    part[15] = 11;
    part[6] = 13;
    part[7] = 24;
    part[8] = 21;
    part[9] = 16;
    part[10] = 22;
    part[11] = 23;
    part[12] = 25;
    part[13] = 26;
    a->hand_b = 10;
    a->head = 17;
    a->hand_a = 12;
    a->chest = 13;
}

/* copies picture n of his eyes over the one he shows, unless it is there already */
#define FACE(n) \
    if (mcload_face != (n)) { \
        tex = CharTexSlots[a->side][MCLOAD]; \
        r.x = tex[1].x + 18 + (n) * 16; \
        r.y = tex[1].y + 4; \
        r.w = 12; \
        r.h = 84; \
        MoveImage(&r, tex[1].x + 2, tex[1].y + 4); \
        mcload_face = (n); \
    }

/* a player's own dancer in a match: only then does the pad shake */
#define PAD_SHAKES (a->no_vibration == 0 && (g_GameType == 1 || g_GameType == 2))

/* The events his clips send: 0 the eyes as at the start; 101..103 the eyes; 901..903 shake the pad of a player in a match;
 * 2600 and 2601 the head shake. */
void McLoad_Event(Actor *a, unsigned code)
{
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 101:
        FACE(0)
        break;
    case 102:
        FACE(1)
        break;
    case 103:
        FACE(2)
        break;
    case 901:
        if (PAD_SHAKES)
            Dancer_StartVibration(a);
        break;
    case 902:
        if (PAD_SHAKES)
            GameFlow_Empty76D4(a);
        break;
    case 903:
        if (PAD_SHAKES)
            GameFlow_Empty76DC(a);
        break;
    case 2600:
    case 2601:
        McLoad_ShakeEvent(a, code);
        break;
    case 0:
        mcload_face = 0xFF;
        McLoad_Event(a, 101);
        break;
    }
}

/* An attack clip starts the attack. */
void McLoad_AttackEvent(Actor *a, int value, int frames)
{
    McLoad_AttackStart(a, frames, value);
}

#include "../shared/blink_plain.c"

void McLoad_PrePose(Actor *a)
{
    McLoad_ShakeIfOn(a);
}

#include "../shared/post_pose.c"

/* When the overlay is loaded, and when the match starts again. */
void McLoad_Setup(Actor *a)
{
    McLoad_Event(a, 0);
    McLoad_Blink(a, -1);
    McLoad_AttackReset();
    McLoad_ShakeOff(a);
}
