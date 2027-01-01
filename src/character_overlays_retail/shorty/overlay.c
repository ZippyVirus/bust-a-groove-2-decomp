/*
 * overlay.c -- Shorty's overlay (character id 5), BAG2 USA: all 32 routines, in retail's order. Eleven of them come from
 * ../shared/, because other characters have the same ones.
 *
 * Retail: BUST2.BIN row 105 child 1 (P1, loaded at 801CC510) and row 106 child 0 (P2, 801D3B64); the second costume's
 * files (rows 177, 178) hold the same bytes. Code ovl+0x0184..0x4658. What she does in plain words: README.md beside this
 * file. Which routines give retail's exact bytes: decomp/character_overlays/byte_match.csv.
 */
#include "shorty.h"

#define SHORTY 5

/* On stage 11 the prop is this big, where another stage gives its own scale (256 = 1.0). */
#define BIG 600

/* on stage 11: is the target on the side its event is about? (Likely) */
#define TARGET_ON_STAGE_SIDE() (ON_STAGE_11 && attack_actors[2]->side == g_Stage11Side)

/* a random size, 0.5 to 1.5 of 256 */
#define RANDOM_SIZE() (((0x4000 - rand()) << 9 >> 16) + 0x100)

/* Copies a matrix without its place. Retail does it with these very instructions, in a macro: the last store comes too
 * early for the load before it, which no compiler writes. So it stores the word before it, which is the same one in the
 * identity matrix. */
#define COPY_ROTATION(to, from) \
    __asm__ volatile(".set push; .set noreorder; " \
        "lw $8, 0(%0); lw $9, 4(%0); lw $10, 8(%0); lw $11, 12(%0); " \
        "sw $8, 0(%1); sw $9, 4(%1); sw $10, 8(%1); sw $11, 12(%1); " \
        "lw $8, 16(%0); sw $8, 16(%1); .set pop" \
        : : "r"(from), "r"(to) : "$8", "$9", "$10", "$11", "memory")

static __inline__ void SetVector(VECTOR *v, s32 x, s32 y, s32 z)
{
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

/* turns a node by an angle round its y axis and not at all round the others */
static __inline__ void FaceAngle(int angle, Node *node)
{
    COPY_ROTATION(node->local, &g_IdentityMatrix);
    RotMatrixY(angle, node->local);
}

/* ---- the attack ---- */

#include "../shared/actors.c"

void Shorty_AttackReset(void)
{
    attack.on = 0;
    prop.on = 0;
    stage_hit = 0;
}

/* Starts an attack of `frames` frames: the prop hangs high above the target, or between it and its companion, and will
 * land when they are over. Eight drops stand in a circle round it. */
void Shorty_AttackStart(Actor *a, u32 frames, int value)
{
    s32 i, scale;
    s32 angle;
    s16 ring;

    Shorty_GetActors(a, attack_actors);
    attack.on = 1;
    attack.phase = 0;
    prop.on = 1;
    prop.phase = PROP_FALLS;
    prop.angle = 0x400;
    prop.step = 0x400 / frames;
    prop.height = 0x1400;
    if (TARGET_ON_STAGE_SIDE())
        prop.height = 0x2800;
    prop.pos.vx = attack_actors[2]->pos.vx;
    prop.pos.vy = prop.height;
    prop.pos.vz = attack_actors[2]->pos.vz;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        prop.pos.vx = (attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1;
    if (ON_STAGE_11) {
        Stage11_Event3C1C(4);
        scale = BIG * 0x400 >> 8;
        ring = BIG * 400 >> 8;
        prop.hop = BIG * 0x100 >> 8;
        SetVector(&prop.scale, scale, scale, scale);
        drop_scale = BIG * 40 >> 8;
        drop_height = BIG * 160 >> 8;
        for (i = 0; i < DROPS; i++) {
            Drop *d = &drop[i];
            s32 size, x, z, bob;

            if ((rand() & 1) == 0)
                d->left = 0;
            else
                d->left = 1;
            size = RANDOM_SIZE();
            angle = i * 0x200;
            x = g_SinTable[angle & 0xFFF] * ring >> 12;
            z = g_SinTable[(angle & 0xFFF) + 0x400] * ring >> 12;
            bob = size * BIG >> 8;
            d->bob = bob;
            d->swing = size;
            d->angle = 0;
            d->x = x;
            d->z = z;
        }
    } else {
        prop.hop = g_StageObject->scale * 0x100 >> 8;
        scale = g_StageObject->scale * 0x400 >> 8;
        SetVector(&prop.scale, scale, scale, scale);
        ring = g_StageObject->scale * 400 >> 8;
        drop_scale = g_StageObject->scale * 40 >> 8;
        drop_height = g_StageObject->scale * 160 >> 8;
        for (i = 0; i < DROPS; i++) {
            Drop *d = &drop[i];
            s32 size, x, z, bob;

            if ((rand() & 1) == 0)
                d->left = 0;
            else
                d->left = 1;
            size = RANDOM_SIZE();
            angle = i * 0x200;
            x = g_SinTable[angle & 0xFFF] * ring >> 12;
            z = g_SinTable[(angle & 0xFFF) + 0x400] * ring >> 12;
            bob = size * g_StageObject->scale >> 8;
            d->swing = size;
            d->angle = 0;
            d->x = x;
            d->z = z;
            d->bob = bob;
        }
    }
    for (i = 0; i < PARTS; i++) {
        SetVector(&prop_part[i].scale, 0x1000, 0x1000, 0x1000);
        prop_part[i].angle = 0;
        prop_part[i].state = 0;
    }
    drop_angle = 0;
    prop_whistled = 0;
    drop_phase = 1;
}

/* After a counter: the prop flies from where it is to above the new target, Shorty, in half a bar, and falls again. */
void Shorty_PropRetarget(Actor *a)
{
    Prop *p = &prop;
    s32 i, scale;
    s32 angle;
    s16 ring;
    s16 half;

    half = g_MatchSide[a->side].bar_timer >> 1;
    p->half_bar = half;
    p->angle = 0;
    p->step = 0x400 / p->half_bar;
    p->height = 0x1400;
    p->from.vx = p->pos.vx;
    p->from.vy = p->pos.vy;
    p->from.vz = p->pos.vz;
    if (TARGET_ON_STAGE_SIDE())
        p->height = 0x2800;
    p->way.vx = attack_actors[2]->pos.vx - p->from.vx;
    p->way.vy = prop.height - p->from.vy;
    p->way.vz = attack_actors[2]->pos.vz - p->from.vz;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        p->way.vx = ((attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1) - p->from.vx;
    prop_whistled = 0;
    if (ON_STAGE_11) {
        if (attack_actors[2]->side != g_Stage11Side) {
            prop.hop = (g_StageObject->scale * 0x100 >> 8) / 14;
            scale = (g_StageObject->scale * 0x400 >> 8) / 14;
            SetVector(&prop.scale, scale, scale, scale);
            ring = (g_StageObject->scale * 400 >> 8) / 14;
            drop_scale = (g_StageObject->scale * 40 >> 8) / 14;
            drop_height = (g_StageObject->scale * 160 >> 8) / 14;
            for (i = 0; i < DROPS; i++) {
                Drop *d = &drop[i];
                s32 size, x, z, bob;

                size = RANDOM_SIZE();
                bob = (size * g_StageObject->scale >> 8) / 14;
                angle = i * 0x200;
                x = g_SinTable[angle & 0xFFF] * ring >> 12;
                z = g_SinTable[(angle & 0xFFF) + 0x400] * ring >> 12;
                d->swing = size;
                d->x = x;
                d->z = z;
                d->bob = bob;
            }
        } else {
            scale = BIG * 0x400 >> 8;
            ring = BIG * 400 >> 8;
            prop.hop = BIG * 0x100 >> 8;
            SetVector(&prop.scale, scale, scale, scale);
            drop_scale = BIG * 40 >> 8;
            drop_height = BIG * 160 >> 8;
            for (i = 0; i < DROPS; i++) {
                Drop *d = &drop[i];
                s32 size, x, z, bob;

                size = RANDOM_SIZE();
                angle = i * 0x200;
                x = g_SinTable[angle & 0xFFF] * ring >> 12;
                z = g_SinTable[(angle & 0xFFF) + 0x400] * ring >> 12;
                bob = size * BIG >> 8;
                d->bob = bob;
                d->swing = size;
                d->x = x;
                d->z = z;
            }
        }
    }
}

#include "../shared/columbo_attack.c"

/* ---- what falls on the target ---- */

void Shorty_PropUpdate(Actor *a)
{
    switch (prop.phase) {
    case PROP_FALLS:
        Shorty_PropFall();
        Shorty_PropDraw(a);
        break;
    case PROP_LANDS:
        Shorty_PropBounce();
        Shorty_PropDraw(a);
        break;
    case PROP_RETURNS:
        Shorty_PropFlyBack();
        Shorty_PropDraw(a);
        break;
    case 99:
        Shorty_PropDraw(a);
        break;
    }
}

/* On the way back to Shorty, along a quarter of a sine. */
void Shorty_PropFlyBack(void)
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
void Shorty_PropFall(void)
{
    if (g_PauseFlag)
        return;
    prop.angle += prop.step * g_FrameStep;
    if (prop.angle >= 0x800)
        prop.angle = 0x800;
    if (prop.angle >= 0x600 && prop_whistled == 0) {
        prop_whistled = 1;
        Sfx_Play(0x150A, -1, -1, -1);
    }
    prop.pos.vy = g_SinTable[prop.angle & 0xFFF] * prop.height >> 12;
    prop.pos.vx = attack_actors[2]->pos.vx;
    prop.pos.vz = attack_actors[2]->pos.vz;
    if (attack_actors[3] != 0 && attack_actors[3]->active == 1)
        prop.pos.vx = (attack_actors[2]->pos.vx + attack_actors[3]->pos.vx) >> 1;
    if (prop.angle == 0x800) {
        prop.phase = PROP_LANDS;
        prop.angle = 0;
    }
}

/* The landing, a step at a time: 0 the prop goes flat and wide once, 1 it hops, 2 it wobbles twice, less each time. The
 * parts of it swell by numbers of their own. */
void Shorty_PropBounce(void)
{
    s32 i, s;

    if (g_PauseFlag)
        return;
    switch (prop_part[0].state) {
    case 0:
        prop_part[0].angle += g_FrameStep * 64;
        if (prop_part[0].angle > 0x800) {
            prop_part[0].angle = 0x800;
            drop_phase = 2;
            shorty_wobble = 1;
            prop_part[0].state++;
        }
        s = g_SinTable[prop_part[0].angle & 0xFFF];
        prop_part[0].scale.vx = prop_part[0].scale.vz = (s * 0x400 + 0x1000000) >> 12;
        prop_part[0].scale.vy = (0x1000000 - s * 0x500) >> 12;
        for (i = 1; i < PARTS; i++)
            prop_part[i].scale.vx = prop_part[i].scale.vz =
                (g_SinTable[prop_part[0].angle & 0xFFF] * shorty_part_width[i] + 0x1000000) >> 12;
        break;
    case 1:
        prop.angle += g_FrameStep * 64;
        if (prop.angle > 0x800) {
            prop.angle = 0x800;
            prop_part[0].state++;
        }
        prop.pos.vy = g_SinTable[prop.angle & 0xFFF] * prop.hop >> 12;
        break;
    case 2:
        prop_part[shorty_wobble].angle += g_FrameStep * 64;
        if (prop_part[shorty_wobble].angle > 0x800) {
            prop_part[shorty_wobble].angle = 0x800;
            shorty_wobble++;
            if (shorty_wobble > 2) {
                shorty_wobble = 2;
                prop.phase = PROP_DONE;
                prop_part[0].state++;
            }
        }
        prop_part[0].scale.vx = prop_part[0].scale.vz =
            (g_SinTable[prop_part[shorty_wobble].angle & 0xFFF] * (0x300 - shorty_wobble * 0x100) + 0x1000000) >> 12;
        prop_part[0].scale.vy =
            (0x1000000 - g_SinTable[prop_part[shorty_wobble].angle & 0xFFF] * (0x400 - shorty_wobble * 0x100)) >> 12;
        for (i = 1; i < PARTS; i++)
            prop_part[i].scale.vx = prop_part[i].scale.vz =
                (g_SinTable[prop_part[shorty_wobble].angle & 0xFFF] * (shorty_part_width[i] >> shorty_wobble) +
                 0x1000000) >> 12;
        break;
    }
}

/* every drop follows the node, drop_height above it */
#define FOLLOW() \
    for (i = 0; i < 8; i++) { \
        d = &drop[i]; \
        d->pos.vx = (u16)at->world.t[0] + d->x; \
        d->pos.vz = (u16)at->world.t[2] + d->z; \
        d->pos.vy = (u16)at->world.t[1] + drop_height; \
    }

/* Eight pictures, two kinds in turn, in a circle round the node `at`. While the prop wobbles (phase 2) they go up and down
 * once and swing to one side and back to the other. */
void Shorty_DrawDrops(Actor *a, Node *at)
{
    TexRecord *tex = CharTexSlots[a->side][SHORTY];
    MATRIX m;
    int i;
    Drop *d;
    s16 angle;

    if (g_PauseFlag == 0) {
        switch (drop_phase) {
        case 1:
            FOLLOW()
            break;
        case 2:
            drop_angle += g_FrameStep * 42;
            if ((s16)drop_angle > 0x800) {
                drop_angle = 0x800;
                drop_phase++;
            }
            for (i = 0; i < 8; i++) {
                d = &drop[i];
                d->pos.vx = (u16)at->world.t[0] + d->x;
                d->pos.vz = (u16)at->world.t[2] + d->z;
                d->pos.vy = (u16)at->world.t[1] + drop_height + ((g_SinTable[drop_angle & 0xFFF] * d->bob) >> 12);
                angle = d->left == 0 ? drop_angle << 1 : 0x1000 - (drop_angle << 1);
                d->angle = (g_SinTable[angle & 0xFFF] * d->swing) >> 12;
            }
            break;
        case 3:
            FOLLOW()
            break;
        }
    }
    if (prop.phase != PROP_RETURNS)
        CompMatrix(&g_CameraView, &attack_actors[2]->draw, &m);
    else
        CompMatrix(&g_CameraView, &attack_actors[0]->draw, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 8; i++) {
        d = &drop[i];
        if (i & 1)
            Shorty_SpriteTurned(g_StageObject->back_r, g_StageObject->back_g, g_StageObject->back_b, &d->pos,
                           (u8)(tex[1].u + 0xB4), (u8)(tex[1].v + 0x70), (u16)(tex[1].clut + 0xC0), 0x30, 0x40,
                           tex[1].tpage, drop_scale, (u16)d->angle, 0, g_OrderingTable - 60);
        else                                     /* QUIRK: tex[i] reads past the slot's three records from i = 4 */
            Shorty_SpriteTurned(g_StageObject->back_r, g_StageObject->back_g, g_StageObject->back_b, &d->pos,
                           (u8)(tex[i].u + 0x80), (u8)(tex[1].v + 0x70), (u16)(tex[1].clut + 0x100), 0x34, 0x40,
                           tex[1].tpage, drop_scale, (u16)d->angle, 0, g_OrderingTable - 30);
    }
}

#define PROP_NODES (P2 ? g_PropNodesP2 : g_PropNodesP1)

/* The prop is the third model of her package, seven nodes, each with a scale of its own. It is lit and placed as the
 * target is, or as Shorty on the way back; on stage 11 two numbers of the light's directions change their sign for it. */
void Shorty_PropDraw(Actor *a)
{
    Node *node[PARTS];
    MATRIX m, view;
    Actor *near;
    s32 i;

    node[0] = &PROP_NODES[0];
    node[1] = &PROP_NODES[1];
    node[2] = &PROP_NODES[2];
    node[3] = &PROP_NODES[3];
    node[4] = &PROP_NODES[4];
    node[5] = &PROP_NODES[5];
    node[6] = &PROP_NODES[6];
    Copy32Bytes(&m, &g_IdentityMatrix);
    m.t[0] = prop.pos.vx;
    m.t[1] = prop.pos.vy;
    m.t[2] = prop.pos.vz;
    for (i = 0; i < PARTS; i++) {
        RotMatrixZYX(node[i], node[i]->local);
        Matrix_ScaleColumns(node[i]->local, &prop_part[i].scale);
    }
    if (prop.phase != PROP_RETURNS)
        near = attack_actors[2];
    else
        near = attack_actors[0];
    Copy32Bytes(&view, &g_CameraView);
    CompMatrix(&g_CameraView, &near->draw, &g_CameraView);
    g_LightSource = &near->light;
    if (ON_STAGE_11) {
        g_LightSource->m[0][1] *= -1;
        g_LightSource->m[2][1] *= -1;
    }
    SetColorMatrix(&near->color);
    SetBackColor(near->back_r, near->back_g, near->back_b);
    Object_BuildMatrices(PROP_NODES, &m, &prop.scale.vx);
    ModelNode_DrawIfInFront(PROP_NODES);
    Copy32Bytes(&g_CameraView, &view);
    if (ON_STAGE_11) {
        g_LightSource->m[0][1] *= -1;
        g_LightSource->m[2][1] *= -1;
    }
    Shorty_DrawDrops(a, node[6]);
}

#include "../shared/sprite_turned.c"

/* ---- Columbo, who starts on her hand ---- */

void Shorty_ColumboInit(Actor *a)
{
    Shorty_Event(a, 1501);
    columbo = g_DancerObjects[a->side][1];
    columbo->active = 0;
    jump.state = -1;
}

/* One frame of his jump, 64 frames long: outwards along a quarter of a sine, up and down along half of one. In the second
 * costume he turns as well. */
void Shorty_ColumboJump(Actor *a)
{
    if (jump.state <= 0)
        return;
    jump.angle += g_FrameStep * 32;
    if ((s16)jump.angle >= 0x800) {
        jump.angle = 0x800;
        jump.state = 0;
    }
    if ((columbo->side & 1) == 0)
        columbo->root.t[0] = jump.x - (g_SinTable[jump.angle >> 1 & 0xFFF] * jump.wide >> 12);
    else
        columbo->root.t[0] = jump.x + (g_SinTable[jump.angle >> 1 & 0xFFF] * jump.wide >> 12);
    if ((s16)jump.angle <= 0x400)
        columbo->root.t[1] = (g_SinTable[jump.angle & 0xFFF] * jump.high >> 12) + jump.y;
    else
        columbo->root.t[1] = (g_SinTable[jump.angle & 0xFFF] * (jump.y + jump.high) >> 12) + columbo->spawn.vy;
    if (a->costume == 1) {
        FaceAngle((g_SinTable[jump.angle >> 1 & 0xFFF] * 0x800 >> 12) + 0x800, columbo->nodes);
    }
}

/* He lets go of her hand: from now on he is a dancer of his own, and his picture on her hand is gone. */
void Shorty_ColumboRelease(Actor *a)
{
    if (g_GameType == 4 || jump.state >= 0)
        return;
    columbo->active = 1;
    Shorty_Event(a, 1502);
    if (a->costume == 0) {
        columbo->root.t[0] = a->nodes[15].world.t[0];
        columbo->root.t[1] = a->nodes[15].world.t[1];
        columbo->root.t[2] = a->nodes[15].world.t[2];
    } else {
        columbo->root.t[0] = a->nodes[13].world.t[0];
        columbo->root.t[1] = a->nodes[13].world.t[1];
        columbo->root.t[2] = a->nodes[13].world.t[2];
        FaceAngle(0x800, columbo->nodes);
    }
    jump.state = 1;
    jump.angle = 0;
    jump.x = columbo->root.t[0];
    jump.y = columbo->root.t[1];
    jump.wide = g_StageObject->scale * 0x180 >> 8;
    if (ON_STAGE_11 && a->side != g_Stage11Side)
        jump.wide = (g_StageObject->scale * 0x180 >> 8) / 14;
    jump.high = g_StageObject->scale * 0x80 >> 8;
    if (ON_STAGE_11 && a->side != g_Stage11Side)
        jump.high = (g_StageObject->scale * 0x80 >> 8) / 14;
    Sfx_Play(0x1509, -1, -1, -1);
}

/* ---- the model ---- */

/* Which clip channel moves each node, and which node is each part of the body. */
void Shorty_NodeMap(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    if (a->costume == 0) {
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
        channel[16] = 13;
        channel[17] = 14;
        channel[18] = 15;
        channel[19] = 16;
        channel[20] = 17;
        channel[21] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 19;
        part[8] = 16;
        part[9] = 11;
        part[12] = 15;
        part[13] = 17;
        part[14] = 20;
        part[11] = 14;
        part[10] = 13;
        a->head = 12;
        a->chest = 8;
        a->hand_a = 7;
        a->hand_b = 5;
    } else {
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
        channel[14] = 12;
        channel[17] = 13;
        channel[18] = 14;
        channel[19] = 15;
        channel[20] = 16;
        channel[21] = 17;
        channel[22] = 18;
        part[0] = 0;
        part[1] = 1;
        part[2] = 2;
        part[3] = 3;
        part[4] = 4;
        part[5] = 6;
        part[6] = 8;
        part[7] = 20;
        part[8] = 17;
        part[9] = 11;
        part[10] = 13;
        part[13] = 18;
        part[14] = 21;
        part[11] = 15;
        part[12] = 16;
        a->head = 14;
        a->chest = 8;
        a->hand_a = 7;
        a->hand_b = 5;
    }
}

#include "../shared/columbo_node_map.c"

/* ---- pictures and blinks ---- */

/* cell A: copy frame n onto the displayed place, unless it is there already */
#define CELL_A(n) \
    if (shorty_eye_a != (n)) { \
        tex = CharTexSlots[a->side][SHORTY]; \
        r.x = tex[1].x + (n) * 10; \
        r.y = tex[1].y; \
        r.w = 10; \
        r.h = 0x38; \
        MoveImage(&r, tex[0].x + 2, tex[0].y + 0x10); \
        shorty_eye_a = (n); \
    }

/* cell B: copy frame n onto the displayed place, unless it is there already */
#define CELL_B(n) \
    if (shorty_eye_b != (n)) { \
        tex = CharTexSlots[a->side][SHORTY]; \
        r.x = tex[1].x + (n) * 10; \
        r.y = tex[1].y; \
        r.w = 10; \
        r.h = 0x38; \
        MoveImage(&r, tex[0].x + 2, tex[0].y + 0x58); \
        shorty_eye_b = (n); \
    }

/* cell C: its place depends on the costume */
#define CELL_C(n) \
    if (columbo_eye != (n)) { \
        tex = CharTexSlots[a->side][SHORTY]; \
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

/* cell D */
#define CELL_D(n) \
    if (shorty_face != (n)) { \
        tex = CharTexSlots[a->side][SHORTY]; \
        r.x = tex[1].x + (n) * 12; \
        r.y = tex[1].y + 0x38; \
        r.w = 12; \
        r.h = 0x20; \
        MoveImage(&r, tex[0].x + 2, tex[0].y + 0x98); \
        shorty_face = (n); \
    }

void Shorty_Event(Actor *a, unsigned code)
{
    Node *n = a->nodes;
    TexRecord *tex;
    RECT r;

    switch (code) {
    case 101:
        CELL_A(0)
        break;
    case 102:
        CELL_A(1)
        break;
    case 103:
        CELL_A(2)
        break;
    case 104:
        CELL_B(0)
        break;
    case 105:
        CELL_B(1)
        break;
    case 106:
        CELL_B(2)
        break;
    case 107:
        CELL_C(0)
        break;
    case 108:
        CELL_C(1)
        break;
    case 109:
        CELL_C(2)
        break;
    case 201:
        CELL_D(0)
        break;
    case 202:
        CELL_D(1)
        break;
    case 301:
        shorty_no_blink = 0;
        break;
    case 302:
        shorty_no_blink = 1;
        break;
    case 303:
        Shorty_Blink(a, 2);
        break;
    case 304:
        Shorty_Blink(a, 3);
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
    case 1500:
        Shorty_ColumboRelease(a);
        break;
    case 1501:
        if (a->costume == 0) {
            n[14].sibling = &n[15];
            n[35].type = 4;
        } else {
            n[12].child = &n[13];
            n[34].type = 4;
        }
        break;
    case 1502:
        if (a->costume == 0) {
            n[14].sibling = 0;
            n[35].type = 0;
        } else {
            n[12].child = 0;
            n[34].type = 0;
        }
        break;
    case 0:
        shorty_eye_a = 0xFF;
        shorty_eye_b = 0xFF;
        columbo_eye = 0xFF;
        shorty_face = 0xFF;
        Shorty_Event(a, 101);
        Shorty_Event(a, 104);
        Shorty_Event(a, 107);
        Shorty_Event(a, 201);
        Shorty_Event(a, 301);
        Shorty_Event(a, 1501);
        break;
    }
}

void Shorty_AttackEvent(Actor *a, int value, int frames)
{
    Shorty_AttackStart(a, frames, value);
}

/* One frame of her blink. command: -1 reset; 1 both eyes, half shut for 6 frames, shut for 6, half shut for 6, open;
 * 2 and 3 one of them, shut for 24 frames; 0 go on. */
void Shorty_Blink(Actor *a, int command)
{
    switch (command) {
    case -1:
        shorty_blink = 0;
        shorty_blink_time = 0;
        shorty_blink_frame = 0;
        break;
    case 1:
        if (shorty_blink == 0) {
            shorty_blink = 1;
            shorty_blink_time = 0;
        }
        break;
    case 2:
        if (shorty_blink == 0) {
            shorty_blink = 2;
            shorty_blink_time = 0;
        }
        return;
    case 3:
        if (shorty_blink == 0) {
            shorty_blink = 3;
            shorty_blink_time = 0;
        }
        return;
    }
    switch (shorty_blink) {
    case 1:
        if (shorty_blink_time < 6)
            shorty_blink_frame = 1;
        else if (shorty_blink_time < 12)
            shorty_blink_frame = 2;
        else if (shorty_blink_time < 18)
            shorty_blink_frame = 1;
        else
            shorty_blink_frame = 0;
        Shorty_Event(a, shorty_blink_frame + 101);
        Shorty_Event(a, shorty_blink_frame + 104);
        shorty_blink_time += g_FrameStep;
        if (shorty_blink_frame == 0)
            shorty_blink = 0;
        break;
    case 2:
        if (shorty_blink_time < 6)
            shorty_blink_frame = 1;
        else if (shorty_blink_time < 30)
            shorty_blink_frame = 2;
        else if (shorty_blink_time < 36)
            shorty_blink_frame = 1;
        else
            shorty_blink_frame = 0;
        Shorty_Event(a, shorty_blink_frame + 101);
        shorty_blink_time += g_FrameStep;
        if (shorty_blink_frame == 0)
            shorty_blink = 0;
        break;
    case 3:
        if (shorty_blink_time < 6)
            shorty_blink_frame = 1;
        else if (shorty_blink_time < 30)
            shorty_blink_frame = 2;
        else if (shorty_blink_time < 36)
            shorty_blink_frame = 1;
        else
            shorty_blink_frame = 0;
        Shorty_Event(a, shorty_blink_frame + 104);
        shorty_blink_time += g_FrameStep;
        if (shorty_blink_frame == 0)
            shorty_blink = 0;
        break;
    }
}

#include "../shared/columbo_blink.c"

/* ---- the hair ---- */

#include "../shared/matrix_normal.c"

#include "../shared/hair_tip.c"

/* A tip follows the place where it would hang: 1/32 of the way is added to its speed each frame. Its speed is at most 32
 * units a frame, and it stays above the floor. */
#define TIP_PULL(speed, tip, now) \
    (speed).vx += ((now).vx - (tip).vx) >> 5; \
    (speed).vy += ((now).vy - (tip).vy) >> 5; \
    (speed).vz += ((now).vz - (tip).vz) >> 5

#define TIP_LIMIT(speed) \
    if ((speed).vx * (speed).vx + (speed).vy * (speed).vy + (speed).vz * (speed).vz > 0x400) { \
        VectorNormal(&(speed), &(speed)); \
        (speed).vx >>= 7; \
        (speed).vy >>= 7; \
        (speed).vz >>= 7; \
    }

#define TIP_MOVE(tip, speed) \
    (tip).vx += (speed).vx; \
    (tip).vy += (speed).vy; \
    if ((tip).vy < 0) \
        (tip).vy = 0; \
    (tip).vz += (speed).vz

/* A node's matrix with a new y axis, made orthonormal again: from its x axis, or from its z axis if x is nearly the same as
 * the new y (their product is over 0.73). */
#define FIX(node, normal) \
    { \
        MATRIX rows; \
        TransposeMatrix(node, &rows); \
        normal(&rows, &rows); \
        TransposeMatrix(&rows, node); \
    }

#define TURN_HAIR(node) \
    { \
        VECTOR y, x; \
        s32 dot; \
        y.vx = (node)->m[0][1]; \
        y.vy = (node)->m[1][1]; \
        y.vz = (node)->m[2][1]; \
        VectorNormal(&y, &y); \
        x.vx = (node)->m[0][0]; \
        x.vy = (node)->m[1][0]; \
        x.vz = (node)->m[2][0]; \
        dot = Gte_Dot(&y, &x); \
        if (dot > 3500 * 3500 || dot < -3500 * 3500) \
            FIX(node, MatrixNormal_1) \
        else \
            FIX(node, Shorty_MatrixNormal) \
    }

/* Her two strands of hair, after the executable has posed her: each node is turned so that it points at its tip. The wind of
 * the stage moves them, and when her head turns fast they fly out. */
void Shorty_HairSpring(Actor *a)
{
    MATRIX *ma, *mb, *head;
    VECTOR now_a, now_b, to_a, to_b;
    s32 wind, turn, turned, lean;

    ma = &a->nodes[shorty_hair_a].world;
    mb = &a->nodes[shorty_hair_b].world;
    head = &a->nodes[shorty_head].world;
    if (a->posed == 0) {
        hair_last_a = *ma;
        hair_last_b = *mb;
        hair_last_head = *head;
        Shorty_HairTipA(ma, &hair_tip_a);
        Shorty_HairTipB(mb, &hair_tip_b);
        hair_fling = 0;
        hair_speed_a.vx = hair_speed_a.vy = hair_speed_a.vz = 0;
        hair_speed_b.vx = hair_speed_b.vy = hair_speed_b.vz = 0;
    }
    Shorty_HairTipA(ma, &now_a);
    Shorty_HairTipB(mb, &now_b);
    if (g_PauseFlag == 0) {
        TIP_PULL(hair_speed_a, hair_tip_a, now_a);
        TIP_PULL(hair_speed_b, hair_tip_b, now_b);
        TIP_LIMIT(hair_speed_a)
        TIP_LIMIT(hair_speed_b)
        TIP_MOVE(hair_tip_a, hair_speed_a);
        TIP_MOVE(hair_tip_b, hair_speed_b);
    }
    to_a.vx = hair_tip_a.vx - ma->t[0];
    to_a.vy = hair_tip_a.vy - ma->t[1];
    to_a.vz = hair_tip_a.vz - ma->t[2];
    to_b.vx = hair_tip_b.vx - mb->t[0];
    to_b.vy = hair_tip_b.vy - mb->t[1];
    to_b.vz = hair_tip_b.vz - mb->t[2];
    if (g_StageObject->wind.xy != 0 || g_StageObject->wind.v[2] != 0) {
        wind = ((g_SinTable[(g_MatchTimer << 7) & 0xFFF] + 0x1000) >> 2) + 0x800;
        to_a.vx += g_StageObject->wind.v[0] * wind >> 10;
        to_b.vx += g_StageObject->wind.v[0] * wind >> 10;
        to_a.vy += g_StageObject->wind.v[1] * wind >> 10;
        to_b.vy += g_StageObject->wind.v[1] * wind >> 10;
        to_a.vz += g_StageObject->wind.v[2] * wind >> 10;
        to_b.vz += g_StageObject->wind.v[2] * wind >> 10;
    }
    if (g_PauseFlag == 0) {
        turn = ratan2(hair_last_head.m[2][2], hair_last_head.m[0][2]);
        turned = (ratan2(head->m[2][2], head->m[0][2]) - turn) << 20 >> 20;
        if (turned >= 100 || turned <= -100) {
            if (hair_fling < 10)
                hair_fling++;
        } else {
            if (hair_fling > 0)
                hair_fling--;
        }
    }
    if (hair_fling >= 5) {
        lean = (hair_fling - 4) * (hair_fling - 4);
        ma->m[0][1] = -to_a.vx + head->m[0][2] * lean / 128;
        ma->m[1][1] = -to_a.vy;
        ma->m[2][1] = -to_a.vz + head->m[2][2] * lean / 128;
        mb->m[0][1] = -to_b.vx + head->m[0][2] * lean / 128;
        mb->m[1][1] = -to_b.vy;
        mb->m[2][1] = -to_b.vz + head->m[2][2] * lean / 128;
    } else {
        ma->m[0][1] = -to_a.vx;
        ma->m[1][1] = -to_a.vy;
        ma->m[2][1] = -to_a.vz;
        mb->m[0][1] = -to_b.vx;
        mb->m[1][1] = -to_b.vy;
        mb->m[2][1] = -to_b.vz;
    }
    TURN_HAIR(ma)
    TURN_HAIR(mb)
    if (g_PauseFlag == 0) {
        hair_last_a = *ma;
        hair_last_b = *mb;
        hair_last_head = *head;
    }
}

/* ---- every frame ---- */

void Shorty_PrePose(Actor *a)
{
}

void Shorty_ColumboPrePose(Actor *a)
{
    Shorty_ColumboJump(a);
}

/* After her pose: the picture that changes every two seconds, the blinks (a new one starts in 1 of 256 frames) and the
 * attack. */
void Shorty_PostPose(Actor *a)
{
    u32 i;

    Shorty_Event(a, (g_MatchTimer / 120 & 1) + 201);
    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0 && shorty_no_blink == 0)
            Shorty_Blink(a, 1);
        else
            Shorty_Blink(a, 0);
    }
    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            Shorty_ColumboBlink(a, 1);
        else
            Shorty_ColumboBlink(a, 0);
    }
    Shorty_AttackUpdate(a);
}

/* On every load, and when a match starts again. */
void Shorty_Setup(Actor *a)
{
    if (a->costume == 0) {
        shorty_node_0 = 18;
        shorty_node_1 = 21;
        shorty_hair_a = 14;
        shorty_hair_b = 13;
        shorty_head = 12;
    } else {
        shorty_node_0 = 19;
        shorty_node_1 = 22;
        shorty_hair_a = 15;
        shorty_hair_b = 16;
        shorty_head = 14;
    }
    Shorty_Event(a, 0);
    Shorty_Blink(a, -1);
    Shorty_ColumboBlink(a, -1);
    Shorty_AttackReset();
    Shorty_ColumboInit(a);
}
